static void draw_card_cfg_badge(int rx, const Item *cur);
typedef struct {
    char key[256];
    int adv, src_mode, profile, mem_preset, oc_mode, emu_ver;
    int cpu, speed, jit, chip, fast, z3, blit, geom, joy, save_act;
} GameCfg;

static GameCfg *g_gcfgs = NULL;
static int g_ngcfgs = 0, g_capgcfgs = 0;
static GameCfg g_fmt_def[3], g_ed;
static int g_fmt_has[3] = {0, 0, 0}, g_ed_at = 0, g_ed_arch = 2, g_ed_cat = 0;
static GameCfg g_ed_orig; /* stan przy otwarciu edytora */
static int g_ed_orig_arch, g_ed_orig_cat;

static const char *const ED_ARCHS[] = { "A500", "A600", "A1200", "A4000", "CD32" };
static const char *const ED_CATS[]  = { "Gra (Game)", "Demo", "Program (App)" };
static const char *const ED_PROFS[] = { "AUTO (Baza THEA1200)", "A500 Legacy (68000 OCS)", "A500+/A600 (68000 ECS)", "A1200 Bazowa (68020 AGA)", "A1200 + JIT (68040 Turbo)", "CD32 Konsola (AGA)", "A1200 + 68060 (demo HDF)" };
static const char *const ED_MEMS[]  = { "AUTO (z Bazy)", "512K Chip", "1M Chip", "2M Chip + 8M Fast", "4M Chip + 8M Fast + 32M Z3", "4M Chip + 8M Fast + 64M Z3" };
static const char *const ED_OCS[]   = { "AUTO (1488 MHz)", "Bazowy 1488 MHz (bez OC)", "Podkrecony 1800 MHz (Turbo)" };
static const char *const ED_EMUS[]  = { "Globalna", "STOCK (THEA1200)", "FULL (5.9.7)" };
static const char *const ED_CPUS[]  = { "AUTO", "68000", "68020", "68030", "68040", "68060" };
static const char *const ED_SPDS[]  = { "AUTO", "real (oryginalna)", "max (pelna moc)" };
static const char *const ED_JITS[]  = { "AUTO", "OFF (0 KB)", "8 MB (8192 KB)", "16 MB (16384 KB)" };
static const char *const ED_CHIPS[] = { "AUTO", "512 KB", "1 MB", "2 MB", "4 MB", "8 MB (max 4M Stock)" };
static const char *const ED_FASTS[] = { "AUTO", "0 MB", "2 MB", "4 MB", "8 MB" };
static const char *const ED_Z3S[]   = { "AUTO", "0 MB", "16 MB", "32 MB", "64 MB", "128 MB" };
static const char *const ED_BLITS[] = { "AUTO", "Fast (Immediate)", "Cycle-Exact (Dema)" };
static const char *const ED_GEOMS[] = { "AUTO", "RDB (0,0,0,512)", "OFS/FFS (32,1,2,512)" };
static const char *const ED_JOYS[]  = { "AUTO", "JOY (2-przyciski)", "CD32 Pad (7-przyciskow)", "Mysz (Mouse)" };
static const char *const ED_SAVES[] = { "Zapisz dla tej gry", "Zapisz domyslne formatu (.LHA/.HDF/.ADF)", "Przywroc z Bazy THEA1200" };

static void item_cfg_key(const Item *it, char *out, size_t n) {
    if (it->slave && *it->slave) snprintf(out, n, "WHD:%s", it->slave);
    else if (it->file && *it->file) snprintf(out, n, "FILE:%s", it->file);
    else snprintf(out, n, "NAME:%s", it->name ? it->name : "");
}

static int find_game_cfg_idx(const char *key) {
    for (int i = 0; i < g_ngcfgs; i++) if (!strcasecmp(g_gcfgs[i].key, key)) return i;
    return -1;
}

static int resolve_item_cfg(const Item *it, GameCfg *out, int *out_origin) {
    memset(out, 0, sizeof *out);
    if (out_origin) *out_origin = 0;
    if (!it) return 0;
    char k[256]; item_cfg_key(it, k, sizeof k);
    int idx = find_game_cfg_idx(k);
    if (idx >= 0 && g_gcfgs[idx].src_mode == 1) { *out = g_gcfgs[idx]; if (out_origin) *out_origin = 2; return 1; }
    if (it->type >= 0 && it->type < 3 && g_fmt_has[it->type] && g_fmt_def[it->type].src_mode == 1) {
        *out = g_fmt_def[it->type]; if (out_origin) *out_origin = 1; return 1;
    }
    return 0;
}

/* Poprawia wykluczajace sie opcje. keep = numer pozycji edytora, ktora uzytkownik wlasnie zmienil
   (jej nie ruszamy), -1 = przy wczytywaniu. Zwraca opis poprawki albo NULL. */
static const char *fix_cfg(GameCfg *c, int keep) {
    const char *why = NULL;
#define CLAMP(f, n) if (c->f < 0 || c->f >= (n)) c->f = 0
    CLAMP(profile, 7); CLAMP(mem_preset, 6); CLAMP(oc_mode, 3); CLAMP(emu_ver, 3); CLAMP(cpu, 6); CLAMP(speed, 3);
    CLAMP(jit, 4); CLAMP(chip, 6); CLAMP(fast, 5); CLAMP(z3, 6); CLAMP(blit, 3); CLAMP(geom, 3); CLAMP(joy, 4);
#undef CLAMP
    if (c->emu_ver == 1 && (c->cpu == 5 || c->profile == 6)) { /* STOCK nie ma 68060 */
        if (c->cpu == 5) c->cpu = 0;
        if (c->profile == 6) c->profile = 0;
        why = "68060 wylaczone (emulator STOCK)";
    }
    if (c->emu_ver == 1 && (c->z3 > 3 || c->mem_preset == 5)) { /* STOCK: Zorro III do 32 MB */
        if (c->z3 > 3) c->z3 = 3;
        if (c->mem_preset == 5) c->mem_preset = 4;
        why = "Zorro III = 32 MB (limit STOCK)";
    }
    int p000 = (c->profile == 1 || c->profile == 2);
    if (p000 && c->cpu >= 2) {
        if (keep == 8) { c->profile = 0; p000 = 0; why = "Profil -> AUTO (wybrano mocniejszy CPU)"; }
        else { c->cpu = 0; why = "CPU -> AUTO (profil A500 to 68000)"; }
    }
    if (c->profile == 6 && c->cpu && c->cpu != 5) {
        if (keep == 8) { c->profile = 0; why = "Profil -> AUTO (wybrano inny CPU)"; }
        else { c->cpu = 0; why = "CPU -> AUTO (profil 68060)"; }
    }
    if (c->cpu == 1 || p000) { /* 68000: bez JIT i bez 32-bitowej pamieci */
        if (c->jit > 1) {
            if (keep == 10) { c->cpu = 2; if (p000) c->profile = 0; why = "CPU -> 68020 (JIT wymaga 68020+)"; }
            else { c->jit = 1; why = "JIT wylaczony (68000)"; }
        }
        if (c->cpu == 1 || c->profile == 1 || c->profile == 2) {
            if (c->z3 > 1) { c->z3 = 1; why = "Zorro III = 0 (68000)"; }
            if (c->mem_preset >= 4) { c->mem_preset = 3; why = "Pamiec bez Zorro III (68000)"; }
        }
    }
    if (c->jit > 1 && (c->blit == 2 || c->speed == 1)) { /* JIT kontra cycle-exact / predkosc real */
        if (keep == 14 || keep == 9) { c->jit = 1; why = "JIT wylaczony (cycle-exact / real)"; }
        else { if (c->blit == 2) c->blit = 0; if (c->speed == 1) c->speed = 0; why = "Wylaczone cycle-exact / real (JIT)"; }
    }
    if (c->chip == 5 && c->fast > 1) { /* 8 MB Chip zajmuje miejsce Fast RAM Zorro II */
        if (keep == 12) { c->chip = 4; why = "Chip -> 4 MB (miejsce na Fast)"; }
        else { c->fast = 1; why = "Fast = 0 MB (Chip 8 MB)"; }
    }
    if ((c->profile == 6 || c->cpu == 5) && c->blit == 2) {
        if (keep == 14) { c->cpu = 4; if (c->profile == 6) c->profile = 0; why = "CPU -> 68040 (cycle-exact)"; }
        else { c->blit = 0; why = "Cycle-exact wylaczony (68060)"; }
    }
    return why;
}

static int usb_has(const char *name) {
    char p[600]; snprintf(p, sizeof p, "%s/HybridOS/%s", g_usb, name);
    return !access(p, R_OK);
}
static int have_full(void) { return usb_has("amiberry_lite_mali_armhf"); }
static int have_060(void) { return usb_has("run060.sh") && usb_has("thea_amiberry8_a53.sqxz"); }

/* Czy wartosc w wierszu edytora ma sens dla tego tytulu i emulatora; niedozwolone sa przeskakiwane */
static int ed_ok(const GameCfg *c, int row, const Item *it) {
    int hdf = it && it->type == T_HDF;
    int stock = c->emu_ver == 1 || (c->emu_ver == 0 && !g_use_full_emu) || !have_full();
    int can060 = hdf && c->emu_ver != 1 && have_060();
    if (row == 1 && c->profile == 6) return can060;
    if (row == 8 && c->cpu == 5) return can060;
    if (row == 4 && c->emu_ver == 1 && (c->cpu == 5 || c->profile == 6)) return 0;
    if (row == 4 && c->emu_ver == 2) return have_full();
    if (row == 11 && c->chip == 5) return !stock;
    int stock_ram = stock && c->cpu != 5 && c->profile != 6; /* 060 ma wlasny emulator */
    if (row == 13 && c->z3 > 3) return !stock_ram;
    if (row == 2 && c->mem_preset == 5) return !stock_ram;
    if (row == 15 && c->geom) return hdf;
    return 1;
}

static void save_game_profiles(void) {
    if (!*g_usb) return;
    char pth[512]; snprintf(pth, sizeof pth, "%s/HybridOS/game_profiles.tsv", g_usb);
    FILE *f = atomic_open(pth);
    if (f) {
        for (int i = 0; i < g_ngcfgs; i++) {
            GameCfg *c = &g_gcfgs[i];
            fprintf(f, "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                c->key, c->adv, c->src_mode, c->profile, c->mem_preset, c->oc_mode, c->emu_ver,
                c->cpu, c->speed, c->jit, c->chip, c->fast, c->z3, c->blit, c->geom, c->joy);
        }
        atomic_close(f, pth);
    }
    char fpth[512]; snprintf(fpth, sizeof fpth, "%s/HybridOS/format_defaults.tsv", g_usb);
    FILE *ff = atomic_open(fpth);
    if (ff) {
        for (int t = 0; t < 3; t++) if (g_fmt_has[t]) {
            GameCfg *c = &g_fmt_def[t];
            fprintf(ff, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                t, c->adv, c->src_mode, c->profile, c->mem_preset, c->oc_mode, c->emu_ver,
                c->cpu, c->speed, c->jit, c->chip, c->fast, c->z3, c->blit, c->geom, c->joy);
        }
        atomic_close(ff, fpth);
    }
}

static void load_game_profiles(const char *usb) {
    g_ngcfgs = 0; memset(g_fmt_has, 0, sizeof g_fmt_has);
    char pth[512]; snprintf(pth, sizeof pth, "%s/HybridOS/game_profiles.tsv", usb);
    FILE *f = fopen(pth, "r");
    if (f) {
        char ln[512];
        while (fgets(ln, sizeof ln, f)) {
            GameCfg c; memset(&c, 0, sizeof c);
            char *t = strchr(ln, '\t'); if (!t) continue;
            *t = 0; snprintf(c.key, sizeof c.key, "%s", ln);
            if (sscanf(t + 1, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d",
                &c.adv, &c.src_mode, &c.profile, &c.mem_preset, &c.oc_mode, &c.emu_ver,
                &c.cpu, &c.speed, &c.jit, &c.chip, &c.fast, &c.z3, &c.blit, &c.geom, &c.joy) >= 6) {
                fix_cfg(&c, -1);
                if (g_ngcfgs >= g_capgcfgs) {
                    g_capgcfgs = g_capgcfgs ? g_capgcfgs * 2 : 64;
                    g_gcfgs = (GameCfg *)realloc(g_gcfgs, (size_t)g_capgcfgs * sizeof(GameCfg));
                }
                g_gcfgs[g_ngcfgs++] = c;
            }
        }
        fclose(f);
    }
    char fpth[512]; snprintf(fpth, sizeof fpth, "%s/HybridOS/format_defaults.tsv", usb);
    FILE *ff = fopen(fpth, "r");
    if (ff) {
        char ln[512];
        while (fgets(ln, sizeof ln, ff)) {
            int t = -1; GameCfg c; memset(&c, 0, sizeof c);
            if (sscanf(ln, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d",
                &t, &c.adv, &c.src_mode, &c.profile, &c.mem_preset, &c.oc_mode, &c.emu_ver,
                &c.cpu, &c.speed, &c.jit, &c.chip, &c.fast, &c.z3, &c.blit, &c.geom, &c.joy) >= 7 && t >= 0 && t < 3) {
                fix_cfg(&c, -1); g_fmt_def[t] = c; g_fmt_has[t] = 1;
            }
        }
        fclose(ff);
    }
}

static void save_db_override(const Item *it) {
    if (!*g_usb || !it) return;
    char k[256]; item_cfg_key(it, k, sizeof k);
    char pth[512]; snprintf(pth, sizeof pth, "%s/HybridOS/db_overrides.tsv", g_usb);
    char tmp[520]; snprintf(tmp, sizeof tmp, "%s.tmp", pth);
    FILE *fin = fopen(pth, "r"), *fout = fopen(tmp, "w");
    if (!fout) { if (fin) fclose(fin); return; }
    if (fin) {
        char ln[512]; size_t kl = strlen(k);
        while (fgets(ln, sizeof ln, fin)) {
            if (!strncasecmp(ln, k, kl) && ln[kl] == '\t') continue;
            fputs(ln, fout);
        }
        fclose(fin);
    }
    fprintf(fout, "%s\t%s\t%d\n", k, it->arch ? it->arch : "A1200", it->cat);
    fclose(fout);
    rename(tmp, pth);
}

static void drop_db_override(const Item *it) {
    if (!*g_usb || !it) return;
    char k[256]; item_cfg_key(it, k, sizeof k);
    char pth[512], ln[512]; snprintf(pth, sizeof pth, "%s/HybridOS/db_overrides.tsv", g_usb);
    FILE *fin = fopen(pth, "r");
    if (!fin) return;
    FILE *fout = atomic_open(pth);
    size_t kl = strlen(k);
    while (fout && fgets(ln, sizeof ln, fin))
        if (strncasecmp(ln, k, kl) || ln[kl] != '\t') fputs(ln, fout);
    fclose(fin);
    if (fout) atomic_close(fout, pth);
}

static void apply_db_overrides(const char *usb) {
    char pth[512]; snprintf(pth, sizeof pth, "%s/HybridOS/db_overrides.tsv", usb);
    FILE *f = fopen(pth, "r");
    if (!f) return;
    char ln[512];
    while (fgets(ln, sizeof ln, f)) {
        char *t1 = strchr(ln, '\t'); if (!t1) continue;
        *t1 = 0;
        char *t2 = strchr(t1 + 1, '\t'); if (!t2) continue;
        *t2 = 0;
        int cat = atoi(t2 + 1);
        for (int i = 0; i < g_nall; i++) {
            char k[256]; item_cfg_key(g_all[i], k, sizeof k);
            if (!strcasecmp(k, ln)) {
                free(g_all[i]->arch); g_all[i]->arch = strdup(t1 + 1);
                if (cat >= 0 && cat <= 2) g_all[i]->cat = cat;
            }
        }
    }
    fclose(f);
}

static void open_item_editor(const Item *it) {
    if (!it) return;
    char k[256]; item_cfg_key(it, k, sizeof k);
    int idx = find_game_cfg_idx(k);
    if (idx >= 0) g_ed = g_gcfgs[idx];
    else if (it->type >= 0 && it->type < 3 && g_fmt_has[it->type]) {
        g_ed = g_fmt_def[it->type]; snprintf(g_ed.key, sizeof g_ed.key, "%s", k);
    } else { memset(&g_ed, 0, sizeof g_ed); snprintf(g_ed.key, sizeof g_ed.key, "%s", k); }
    g_ed.save_act = 0; g_ed_arch = 2;
    if (it->arch) for (int i = 0; i < 5; i++) if (!strcasecmp(it->arch, ED_ARCHS[i])) g_ed_arch = i;
    g_ed_cat = (it->cat >= 0 && it->cat <= 2) ? it->cat : 0;
    g_ed_orig = g_ed; g_ed_orig_arch = g_ed_arch; g_ed_orig_cat = g_ed_cat;
    g_ed_at = 0; g_page = PAGE_EDIT;
}

static void drop_hardfile(const char *cfg, const char *hdf) {
    char *txt = read_file_alloc(cfg, 256 << 10, NULL);
    FILE *f = txt ? fopen(cfg, "w") : NULL;
    for (char *ln = f ? strtok(txt, "\n") : NULL; ln; ln = strtok(NULL, "\n"))
        if (strncmp(ln, "hardfile2=", 10) || !strstr(ln, hdf)) fprintf(f, "%s\n", ln);
    if (f) fclose(f);
    free(txt);
}

static void apply_user_cfg_to_file(const Item *it, const GameCfg *uc, const char *cfg, const char **pmodel, int use_full) {
    if (uc->profile == 1 || uc->profile == 2) *pmodel = "A500R130";
    else if (uc->profile >= 3) *pmodel = "A1200R310";
    if (uc->geom && it->type == T_HDF) drop_hardfile(cfg, it->path);
    FILE *uf = fopen(cfg, "a");
    if (!uf) return;
    if (uc->profile == 1) fprintf(uf, "chipset=ocs\ncpu_model=68000\nz3mem_size=0\ncpu_speed=real\ncachesize=0\n");
    else if (uc->profile == 2) fprintf(uf, "chipset=ecs_agnus\ncpu_model=68000\nz3mem_size=0\ncpu_speed=real\ncachesize=0\n");
    else if (uc->profile == 3) fprintf(uf, "chipset=aga\ncpu_model=68020\ncpu_speed=max\ncachesize=0\n");
    else if (uc->profile == 4) fprintf(uf, "chipset=aga\ncpu_model=68040\ncpu_speed=max\ncachesize=16384\namiberry.force_jit=true\n");
    else if (uc->profile == 5) fprintf(uf, "chipset=aga\ncpu_model=68020\njoyport1mode=cd32joy\n");
    else if (uc->profile == 6) fprintf(uf, "chipset=aga\ncpu_model=68060\ncpu_speed=max\ncachesize=16384\namiberry.force_jit=true\n");
    if (uc->mem_preset == 1) fprintf(uf, "chipmem_size=1\nfastmem_size=0\nz3mem_size=0\n");
    else if (uc->mem_preset == 2) fprintf(uf, "chipmem_size=2\nfastmem_size=0\nz3mem_size=0\n");
    else if (uc->mem_preset == 3) fprintf(uf, "chipmem_size=4\nfastmem_size=8\nz3mem_size=0\n");
    else if (uc->mem_preset == 4) fprintf(uf, "chipmem_size=4\nfastmem_size=8\nz3mem_size=32\nz3mem_start=0x40000000\n");
    else if (uc->mem_preset == 5) fprintf(uf, "chipmem_size=4\nfastmem_size=8\nz3mem_size=64\nz3mem_start=0x40000000\n");
    const char *cpus[] = {"", "68000", "68020", "68030", "68040", "68060"};
    if (uc->cpu == 1) fprintf(uf, "cpu_model=68000\nz3mem_size=0\n"); else if (uc->cpu >= 2 && uc->cpu <= 5) fprintf(uf, "cpu_model=%s\n", cpus[uc->cpu]);
    if (uc->speed == 1) fprintf(uf, "cpu_speed=real\n"); else if (uc->speed == 2) fprintf(uf, "cpu_speed=max\n");
    if (uc->jit == 1) fprintf(uf, "cachesize=0\namiberry.force_jit=false\n");
    else if (uc->jit == 2) fprintf(uf, "cachesize=8192\namiberry.force_jit=true\n");
    else if (uc->jit == 3) fprintf(uf, "cachesize=16384\namiberry.force_jit=true\n");
    int chips[] = {0, 1, 2, 4, 8, 16};
    if (uc->chip >= 1 && uc->chip <= 5) { int cv = chips[uc->chip]; if (!use_full && cv > 4) cv = 4; fprintf(uf, "chipmem_size=%d\n", cv); }
    int fasts[] = {0, 0, 2, 4, 8};
    if (uc->fast >= 1 && uc->fast <= 4) fprintf(uf, "fastmem_size=%d\n", fasts[uc->fast]);
    int z3s[] = {0, 0, 16, 32, 64, 128};
    if (uc->z3 >= 1 && uc->z3 <= 5) fprintf(uf, "z3mem_size=%d\nz3mem_start=0x40000000\n", z3s[uc->z3]);
    if (uc->blit == 1) fprintf(uf, "immediate_blits=true\nwaiting_blits=disabled\nfast_copper=true\ncpu_compatible=false\nblitter_cycle_exact=false\n");
    else if (uc->blit == 2) fprintf(uf, "immediate_blits=false\nwaiting_blits=automatic\nfast_copper=false\ncpu_compatible=true\nblitter_cycle_exact=true\n");
    if (uc->geom == 1 && it->type == T_HDF) fprintf(uf, "hardfile2=rw,DH0:%s,0,0,0,512,0,,uae0\n", it->path);
    else if (uc->geom == 2 && it->type == T_HDF) fprintf(uf, "hardfile2=rw,DH0:%s,32,1,2,512,0,,uae0\n", it->path);
    if (uc->joy == 1) fprintf(uf, "joyport1=joy0\njoyport1mode=djoy\n");
    else if (uc->joy == 2) fprintf(uf, "joyport1=joy0\njoyport1mode=cd32joy\n");
    else if (uc->joy == 3) fprintf(uf, "joyport1=mouse\njoyport1mode=mouse\n");
    /* 68000 nie uruchomi Kickstartu z A1200 ("requires a 68EC020"): dobierz ROM dla 68000.
       ADF: A500 1.3 (lub 2.04 dla ECS), dyski twarde/WHDLoad: 3.1 z A600. */
    if (uc->cpu == 1 || (uc->cpu == 0 && (uc->profile == 1 || uc->profile == 2)))
        fprintf(uf, "kickstart_rom_file=/usr/share/amiberry/kickstarts/%s\n",
                it->type != T_ADF ? "kick40063.A600" : uc->profile == 2 ? "kick37175.A500" : "kick34005.A500");
    fclose(uf);
}
