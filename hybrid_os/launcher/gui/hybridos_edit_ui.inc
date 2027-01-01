static void draw_card_cfg_badge(int rx, const Item *cur) {
    GameCfg cc; int corig = 0;
    int hc = resolve_item_cfg(cur, &cc, &corig);
    int is_f = g_use_full_emu && have_full();
    if (hc && cc.emu_ver == 1) is_f = 0;
    else if (hc && cc.emu_ver == 2) is_f = have_full();
    const char *src_lbl = (corig == 2) ? "Twoje ustawienia" : (corig == 1) ? "Domyslne formatu" : "Ustawienia z bazy";
    uint32_t src_col = (corig == 2) ? COL_BTN_A : (corig == 1) ? COL_AMBER : COL_PICK_HI;
    /* jedna czytelna linia: czyje ustawienia i ktory emulator */
    (void)corig;
    int is060 = item_runs_060(cur, &cc, hc);
    int kind = is060 ? 2 : is_f ? 1 : 0;
    draw_badge(rx + 14, LIST_Y + 450, src_lbl, src_col, COL_WHITE, 2);
    draw_emu_badge(rx + 394 - draw_emu_badge(0, 0, kind, 0), LIST_Y + 447, kind, 1);
}

/* Tryb prosty pokazuje tylko: rodzaj Amigi, emulator, pamiec, podkrecanie, zapis */
static const int ED_SIMPLE[] = { 1, 4, 2, 3, 7 };
static int ed_count(void) { return g_ed.adv ? 17 : 5; }
static int ed_row(int pos) { return g_ed.adv ? pos : ED_SIMPLE[pos]; }

static void draw_edit_overlay(void) {
    if (g_nview <= 0) return;
    Item *cur = g_view[g_sel];
    int x = 140, y = 46, w = 1000, h = 628;
    fill_rrect(x, y, w, h, 16, COL_PANEL);
    char hdr[160];
    snprintf(hdr, sizeof hdr, "USTAWIENIA GRY: %s", cur->name);
    draw_text(x + 28, y + 18, hdr, 2, COL_CYAN_HI, 720);
    draw_badge(x + w - 245, y + 14, g_ed.adv ? "TRYB ZAAWANSOWANY" : "TRYB PROSTY", g_ed.adv ? COL_AMBER : COL_BTN_A, COL_WHITE, 2);
    fill_rect(x + 28, y + 48, w - 56, 2, COL_CYAN);
    int n = ed_count();
    if (g_ed_at >= n) g_ed_at = n - 1;
    const char *labels[17] = {
        "Czyje ustawienia", "Rodzaj Amigi", "Pamiec",
        "Podkrecanie konsoli", "Emulator", "Baza: sprzet gry",
        "Baza: kategoria", "ZAPISZ (jak zapisac)",
        "Procesor (CPU)", "Predkosc procesora", "JIT (przyspieszanie)",
        "Pamiec Chip", "Pamiec Fast", "Pamiec Zorro III",
        "Dokladnosc grafiki", "Typ obrazu dysku", "Sterowanie w porcie 1"
    };
    int row_h = g_ed.adv ? 29 : 66;
    for (int pos = 0; pos < n; pos++) {
        int i = ed_row(pos);
        int ry = y + 60 + pos * row_h, on = (pos == g_ed_at);
        if (on) { fill_rrect(x + 20, ry, w - 40, row_h - 4, 8, COL_PICK); fill_rect(x + 22, ry + 5, 4, row_h - 14, COL_CYAN_HI); }
        const char *val = "";
        switch (i) {
            case 0: val = g_ed.src_mode ? "KONFIG UZYTKOWNIKA" : "AUTO (Baza THEA1200)"; break;
            case 1: val = ED_PROFS[g_ed.profile]; break; case 2: val = ED_MEMS[g_ed.mem_preset]; break;
            case 3: val = ED_OCS[g_ed.oc_mode]; break; case 4: val = ED_EMUS[g_ed.emu_ver]; break;
            case 5: val = ED_ARCHS[g_ed_arch]; break; case 6: val = ED_CATS[g_ed_cat]; break;
            case 7: val = ED_SAVES[g_ed.save_act]; break; case 8: val = ED_CPUS[g_ed.cpu]; break;
            case 9: val = ED_SPDS[g_ed.speed]; break; case 10: val = ED_JITS[g_ed.jit]; break;
            case 11: val = ED_CHIPS[g_ed.chip]; break; case 12: val = ED_FASTS[g_ed.fast]; break;
            case 13: val = ED_Z3S[g_ed.z3]; break; case 14: val = ED_BLITS[g_ed.blit]; break;
            case 15: val = ED_GEOMS[g_ed.geom]; break; case 16: val = ED_JOYS[g_ed.joy]; break;
        }
        int sc = 2;
        draw_text(x + 36, ry + (g_ed.adv ? 6 : 16), labels[i], sc, on ? COL_WHITE : COL_TEXT, 440);
        int ed060 = g_ed.cpu == 5 || g_ed.profile == 6; /* 060 ma wlasny emulator */
        if (i == 4 && ed060 && g_ed.emu_ver != 2) draw_emu_badge(x + 485, ry + (g_ed.adv ? 0 : 10), 2, 1);
        else if (i == 15 && cur->type != T_HDF) draw_badge(x + 485, ry + (g_ed.adv ? 0 : 10), "tylko HDF", COL_PANEL2, COL_WHITE, sc);
        else if (i == 4 && g_ed.emu_ver) draw_emu_badge(x + 485, ry + (g_ed.adv ? 0 : 10), g_ed.emu_ver == 2, 1);
        else draw_badge(x + 485, ry + (g_ed.adv ? 0 : 10), val, (i == 7) ? COL_BTN_A : (on ? COL_PICK_HI : COL_PANEL2), COL_WHITE, sc);
    }
    static const char *const help[17] = {
        "AUTO bierze ustawienia z bazy. UZYTKOWNIKA to Twoje wlasne.", "Jaka Amige udawac. Gry AGA wymagaja A1200.",
        "Ile pamieci dostaje gra.", "Szybszy zegar konsoli: plynniej, ale cieplej.",
        "STOCK = emulator z konsoli, FULL = nowszy z pendrive.", "Poprawia oznaczenie sprzetu gry w bazie.",
        "Poprawia kategorie gry w bazie.", "Zapisz dla gry, dla calego formatu albo przywroc baze.",
        "Procesor emulowanej Amigi.", "Predkosc emulowanego procesora.", "Przyspiesza emulacje, czasem psuje gre.",
        "Pamiec Chip (grafika i dzwiek).", "Pamiec Fast.", "Duza pamiec Zorro III (od 68020).",
        "Dokladniejsza emulacja grafiki: wolniej, mniej bledow.", "Jak czytac obraz dysku HDF.", "Czym steruje port 1." };
    draw_text(x + 28, y + h - 62, help[ed_row(g_ed_at)], 2, COL_WARN, 940);
    int on_save = ed_row(g_ed_at) == 7;
    int hx = draw_pad_hint(x + 28, y + h - 34, "A", COL_BTN_A, on_save ? "ZAPISZ" : "Zmien");
    if (!on_save) hx = draw_pad_hint(hx, y + h - 34, "Y", COL_BTN_Y, "ZAPISZ");
    hx = draw_pad_hint(hx, y + h - 34, "B", COL_RED, "Wstecz");
    hx = draw_pad_hint(hx, y + h - 34, "L/R", COL_PANEL2, "Prosty / Zaawansowany");
    draw_pad_hint(hx, y + h - 34, "+", COL_PANEL2, "Zmiana");
}

static void editor_save(void) {
    if (g_nview <= 0) return;
        Item *cur = g_view[g_sel];
        if (g_ed.save_act == 2) drop_db_override(cur);
        else if (!cur->arch || strcasecmp(cur->arch, ED_ARCHS[g_ed_arch]) || cur->cat != g_ed_cat) {
            free(cur->arch); cur->arch = strdup(ED_ARCHS[g_ed_arch]);
            cur->cat = g_ed_cat;
            save_db_override(cur);
        }
        if (g_ed.save_act == 2) {
            int idx = find_game_cfg_idx(g_ed.key);
            if (idx >= 0) { memmove(&g_gcfgs[idx], &g_gcfgs[idx + 1], (size_t)(g_ngcfgs - idx - 1) * sizeof(GameCfg)); g_ngcfgs--; }
            save_game_profiles();
            show_toast("Przywrocono. Arch/kategoria po Odswiez USB");
        } else if (g_ed.save_act == 1 && cur->type >= 0 && cur->type < 3) {
            g_ed.src_mode = 1; g_fmt_def[cur->type] = g_ed; g_fmt_has[cur->type] = 1;
            save_game_profiles();
            show_toast("Zapisano domyslne dla formatu");
        } else {
            int idx = find_game_cfg_idx(g_ed.key);
            if (idx >= 0) g_gcfgs[idx] = g_ed;
            else {
                if (g_ngcfgs >= g_capgcfgs) { g_capgcfgs = g_capgcfgs ? g_capgcfgs * 2 : 64; g_gcfgs = (GameCfg *)realloc(g_gcfgs, (size_t)g_capgcfgs * sizeof(GameCfg)); }
                g_gcfgs[g_ngcfgs++] = g_ed;
            }
            save_game_profiles();
            if (g_ed.src_mode && cur->type != T_HDF && (g_ed.cpu == 5 || g_ed.profile == 6))
                show_toast("68060 tylko dla HDF - ten tytul ruszy na 68040");
            else show_toast(!g_ed.src_mode ? "Zapisano: AUTO" : g_ed.adv ? "Zapisano ustawienia ZAAWANSOWANE" : "Zapisano ustawienia PROSTE");
        }
        rebuild_view();
}

static void handle_edit_action(char act) {
    int n = ed_count();
    /* A na wierszu z wartoscia zmienia ja (jak w prawo); zapis: A na wierszu ZAPISZ albo Y */
    if (act == 'A' && ed_row(g_ed_at) != 7) act = 'R';
    else if (act == 'Y') act = 'A';
    /* bez zawijania: z pierwszego wiersza nie skacze na ZAPISZ */
    if (act == 'U') { if (g_ed_at > 0) g_ed_at--; }
    else if (act == 'D') { if (g_ed_at < n - 1) g_ed_at++; }
    else if (act == 'B') {
        GameCfg a = g_ed; a.adv = g_ed_orig.adv; a.save_act = g_ed_orig.save_act;
        if (memcmp(&a, &g_ed_orig, sizeof a) || g_ed_arch != g_ed_orig_arch || g_ed_cat != g_ed_orig_cat) ask(CFM_SAVE);
        else g_page = PAGE_LIST;
    }
    else if (act == '[' || act == ']') { g_ed.adv = !g_ed.adv; if (g_ed_at >= ed_count()) g_ed_at = ed_count() - 1; }
    else if (act == 'L' || act == 'R') {
        int d = (act == 'R') ? 1 : -1;
        int tries = 8;
        do {
            switch (ed_row(g_ed_at)) {
                case 0: g_ed.src_mode = (g_ed.src_mode + 2 + d) % 2; break;
                case 1: g_ed.profile = (g_ed.profile + 7 + d) % 7; g_ed.src_mode = 1; break;
                case 2: g_ed.mem_preset = (g_ed.mem_preset + 6 + d) % 6; g_ed.src_mode = 1; break;
                case 3: g_ed.oc_mode = (g_ed.oc_mode + 3 + d) % 3; g_ed.src_mode = 1; break;
                case 4: g_ed.emu_ver = (g_ed.emu_ver + 3 + d) % 3; g_ed.src_mode = 1; break;
                case 5: g_ed_arch = (g_ed_arch + 5 + d) % 5; break;
                case 6: g_ed_cat = (g_ed_cat + 3 + d) % 3; break;
                case 7: g_ed.save_act = (g_ed.save_act + 3 + d) % 3; break;
                case 8: g_ed.cpu = (g_ed.cpu + 6 + d) % 6; g_ed.src_mode = 1; break;
                case 9: g_ed.speed = (g_ed.speed + 3 + d) % 3; g_ed.src_mode = 1; break;
                case 10: g_ed.jit = (g_ed.jit + 4 + d) % 4; g_ed.src_mode = 1; break;
                case 11: g_ed.chip = (g_ed.chip + 6 + d) % 6; g_ed.src_mode = 1; break;
                case 12: g_ed.fast = (g_ed.fast + 5 + d) % 5; g_ed.src_mode = 1; break;
                case 13: g_ed.z3 = (g_ed.z3 + 6 + d) % 6; g_ed.src_mode = 1; break;
                case 14: g_ed.blit = (g_ed.blit + 3 + d) % 3; g_ed.src_mode = 1; break;
                case 15: g_ed.geom = (g_ed.geom + 3 + d) % 3; g_ed.src_mode = 1; break;
                case 16: g_ed.joy = (g_ed.joy + 4 + d) % 4; g_ed.src_mode = 1; break;
            }
        } while (g_nview > 0 && !ed_ok(&g_ed, ed_row(g_ed_at), g_view[g_sel]) && --tries);
        const char *why = fix_cfg(&g_ed, ed_row(g_ed_at));
        if (why) show_toast("%s", why);
    } else if (act == 'A' && g_nview > 0) {
        if (g_ed.save_act == 2) ask(CFM_RESTORE);
        else { editor_save(); g_page = PAGE_LIST; }
    }
}
