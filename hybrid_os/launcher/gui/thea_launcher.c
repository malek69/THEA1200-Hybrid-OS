#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================================
 * THEA1200 Hybrid OS - Graficzny launcher 1280x720 (SDL2 + pad + klawiatura)
 * ============================================================================
 * - Bez zależności od SDL2_ttf (wbudowany minimalny generator tekstu 5x7)
 * - Styl AmigaOS / Workbench 3.x (#0055AA, biały pasek, pomarańczowy akcent)
 * - 100% TimeMachine: odczyt parametrów tylko read-only (/proc, /sys)
 */

#define WIN_W 1280
#define WIN_H 720
#define MENU_COUNT 5

typedef struct {
    const char *label;
    const char *desc;
    const char *action;
} MenuItem;

static const MenuItem MENU_ITEMS[MENU_COUNT] = {
    { "GRY I APLIKACJE",       "Skanuje paczki .app / .sqxz / .hdf z USB",        "apps" },
    { "NARZEDZIA LINUKSOWE",   "htop/ps, dyski, USB, siec, dmesg, powloka sh",    "tools" },
    { "PROFIL CPU",            "Bezpieczne 1488 MHz (domyslnie) lub test 1800",   "cpu" },
    { "DIAGNOSTYKA SPRZETU",   "Podglad RAM, temperatur CPU/GPU i SquashFS",      "diag" },
    { "WYJSCIE (TIMEMACHINE)", "Czysty powrot bez zapisu na pamiec eMMC",         "exit" },
};

/* Minimalny font 5x7 (wielkie litery, cyfry, podstawowe znaki) */
static const unsigned char *glyph5x7(char c) {
    static const unsigned char space[7] = {0,0,0,0,0,0,0};
    static const unsigned char dash[7]  = {0,0,0,31,0,0,0};
    static const unsigned char colon[7] = {0,4,0,0,0,4,0};
    static const unsigned char slash[7] = {1,2,2,4,8,8,16};
    static const unsigned char dot[7]   = {0,0,0,0,0,0,4};
    static const unsigned char lparen[7]= {2,4,8,8,8,4,2};
    static const unsigned char rparen[7]= {8,4,2,2,2,4,8};
    static const unsigned char pct[7]   = {25,25,2,4,8,19,19};
    static const unsigned char digits[10][7] = {
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
        {14,16,30,17,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14}
    };
    static const unsigned char alpha[26][7] = {
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
        {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {14,17,16,14,1,17,14},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
    };
    unsigned char u = (unsigned char)toupper((unsigned char)c);
    if (u >= '0' && u <= '9') return digits[u - '0'];
    if (u >= 'A' && u <= 'Z') return alpha[u - 'A'];
    if (u == '-') return dash;
    if (u == ':') return colon;
    if (u == '/') return slash;
    if (u == '.') return dot;
    if (u == '(') return lparen;
    if (u == ')') return rparen;
    if (u == '%') return pct;
    return space;
}

static void draw_text(SDL_Renderer *r, int x, int y, int scale, const char *txt,
                      Uint8 cr, Uint8 cg, Uint8 cb) {
    SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
    int cx = x;
    for (const char *p = txt; *p; ++p) {
        const unsigned char *g = glyph5x7(*p);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (g[row] & (1 << (4 - col))) {
                    SDL_Rect px = { cx + col * scale, y + row * scale, scale, scale };
                    SDL_RenderFillRect(r, &px);
                }
            }
        }
        cx += 6 * scale;
    }
}

static void read_first_line(const char *path, char *buf, size_t len, const char *fallback) {
    FILE *f = fopen(path, "r");
    if (!f) {
        snprintf(buf, len, "%s", fallback);
        return;
    }
    if (!fgets(buf, (int)len, f)) {
        snprintf(buf, len, "%s", fallback);
    }
    fclose(f);
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
}

static void get_status_line(char *out, size_t len) {
    char freq_s[32];
    char temp_s[32];
    long total_kb = 0, free_kb = 0, avail_kb = 0;
    FILE *f = fopen("/proc/meminfo", "r");
    if (f) {
        char line[128];
        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "MemTotal:", 9) == 0) sscanf(line + 9, "%ld", &total_kb);
            else if (strncmp(line, "MemFree:", 8) == 0) sscanf(line + 8, "%ld", &free_kb);
            else if (strncmp(line, "MemAvailable:", 13) == 0) sscanf(line + 13, "%ld", &avail_kb);
        }
        fclose(f);
    }
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", freq_s, sizeof(freq_s), "0");
    read_first_line("/sys/class/thermal/thermal_zone0/temp", temp_s, sizeof(temp_s), "0");
    long mhz = atol(freq_s) / 1000;
    long temp_c = atol(temp_s);
    if (temp_c > 1000) temp_c /= 1000;
    long ram_free = (avail_kb > 0 ? avail_kb : free_kb) / 1024;
    long ram_tot = total_kb / 1024;
    snprintf(out, len, "RAM %ld/%ld MB   CPU %ld MHZ   TEMP %ld C", ram_free, ram_tot, mhz, temp_c);
}

static void draw_bevel_box(SDL_Renderer *r, SDL_Rect box, bool active) {
    if (active) {
        SDL_SetRenderDrawColor(r, 255, 136, 0, 255);
    } else {
        SDL_SetRenderDrawColor(r, 0, 68, 136, 255);
    }
    SDL_RenderFillRect(r, &box);
    /* Górna i lewa jasna krawędź (Amiga 3D bevel) */
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderDrawLine(r, box.x, box.y, box.x + box.w - 1, box.y);
    SDL_RenderDrawLine(r, box.x, box.y, box.x, box.y + box.h - 1);
    /* Dolna i prawa ciemna krawędź */
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderDrawLine(r, box.x, box.y + box.h - 1, box.x + box.w - 1, box.y + box.h - 1);
    SDL_RenderDrawLine(r, box.x + box.w - 1, box.y, box.x + box.w - 1, box.y + box.h - 1);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GameController *pad = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            pad = SDL_GameControllerOpen(i);
            break;
        }
    }

    SDL_Window *win = SDL_CreateWindow(
        "THEA1200 Hybrid OS",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H,
        SDL_WINDOW_SHOWN
    );
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) {
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    }

    int selected = 0;
    bool running = true;
    char status[160];
    Uint32 last_status = 0;
    get_status_line(status, sizeof(status));

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            } else if (ev.type == SDL_KEYDOWN) {
                switch (ev.key.keysym.sym) {
                    case SDLK_UP:    selected = (selected + MENU_COUNT - 1) % MENU_COUNT; break;
                    case SDLK_DOWN:  selected = (selected + 1) % MENU_COUNT; break;
                    case SDLK_ESCAPE:
                    case SDLK_q:     running = false; break;
                    case SDLK_RETURN:
                    case SDLK_SPACE:
                        if (strcmp(MENU_ITEMS[selected].action, "exit") == 0) {
                            running = false;
                        } else {
                            printf("THEA1200_ACTION=%s\n", MENU_ITEMS[selected].action);
                            fflush(stdout);
                            running = false;
                        }
                        break;
                    default: break;
                }
            } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (ev.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        selected = (selected + MENU_COUNT - 1) % MENU_COUNT; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        selected = (selected + 1) % MENU_COUNT; break;
                    case SDL_CONTROLLER_BUTTON_B:
                    case SDL_CONTROLLER_BUTTON_BACK:
                        running = false; break;
                    case SDL_CONTROLLER_BUTTON_A:
                    case SDL_CONTROLLER_BUTTON_START:
                        if (strcmp(MENU_ITEMS[selected].action, "exit") == 0) {
                            running = false;
                        } else {
                            printf("THEA1200_ACTION=%s\n", MENU_ITEMS[selected].action);
                            fflush(stdout);
                            running = false;
                        }
                        break;
                    default: break;
                }
            }
        }

        Uint32 now = SDL_GetTicks();
        if (now - last_status >= 1000) {
            get_status_line(status, sizeof(status));
            last_status = now;
        }

        /* Tło Workbench niebieskie #0055AA */
        SDL_SetRenderDrawColor(ren, 0, 85, 170, 255);
        SDL_RenderClear(ren);

        /* Górna belka */
        SDL_Rect topbar = { 0, 0, WIN_W, 44 };
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderFillRect(ren, &topbar);
        draw_text(ren, 20, 12, 3, "THEA1200 HYBRID OS WORKBENCH 1.0", 0, 0, 0);
        draw_text(ren, 740, 15, 2, status, 0, 85, 170);

        /* Podtytuł */
        draw_text(ren, 60, 82, 3, "SAMODZIELNY TRYB TIMEMACHINE (AARCH64)", 255, 255, 255);
        draw_text(ren, 60, 118, 2, "BEZ PANDORY - DOMYSLNIE BEZPIECZNE 1488 MHZ", 180, 220, 255);

        /* Pozycje menu */
        for (int i = 0; i < MENU_COUNT; ++i) {
            bool active = (i == selected);
            SDL_Rect box = { 60, 170 + i * 88, 1160, 72 };
            draw_bevel_box(ren, box, active);
            draw_text(ren, box.x + 28, box.y + 14, 3, MENU_ITEMS[i].label,
                      active ? 0 : 255, active ? 0 : 255, active ? 0 : 255);
            draw_text(ren, box.x + 28, box.y + 44, 2, MENU_ITEMS[i].desc,
                      active ? 30 : 200, active ? 30 : 225, active ? 30 : 255);
        }

        /* Stopka sterowania */
        SDL_Rect foot = { 0, WIN_H - 42, WIN_W, 42 };
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderFillRect(ren, &foot);
        draw_text(ren, 24, WIN_H - 28, 2, "GORA/DOL: WYBOR   A/ENTER: URUCHOM   B/ESC: WYJSCIE", 255, 255, 255);

        SDL_RenderPresent(ren);
    }

    if (pad) SDL_GameControllerClose(pad);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
