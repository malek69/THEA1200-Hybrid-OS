#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

/* ============================================================================
 * THEA1200 Hybrid OS - Interaktywny Workbench FB (1280x720@32bpp, aarch64)
 * ============================================================================
 * - ZERO zależności (statyczny ELF aarch64, bez SDL2, bez X11, bez Pandory!)
 * - Wszystkie testy i wyniki rysowane NA ŻYWO na ekranie /dev/fb0
 * - Sterowanie: strzałki / W / S / D-Pad, Enter / Spacja / A / Start, Esc / B
 * - 100% TimeMachine: zero zapisów na eMMC
 */

#define MENU_COUNT 5
#define MAX_INPUT_FDS 16

typedef enum {
    VIEW_MENU = 0,
    VIEW_CPU_BENCH,
    VIEW_RAM_BENCH,
    VIEW_COLOR_TEST,
    VIEW_DIAG
} ViewMode;

typedef struct {
    const char *label;
    const char *desc;
    ViewMode target;
} MenuItem;

static const MenuItem MENU_ITEMS[MENU_COUNT] = {
    { "TEST CPU (BENCHMARK)",  "Mierzy MOPS, czas w ms oraz temp CPU przed/po",   VIEW_CPU_BENCH },
    { "TEST PAMIECI RAM",      "Zapis i odczyt 32 MB w RAM - wynik w MB/s",       VIEW_RAM_BENCH },
    { "TEST EKRANU (COPPER)",  "Plansza 1280x720 RGB, gradient i ramka overscan", VIEW_COLOR_TEST },
    { "DIAGNOSTYKA NA ZYWO",   "RAM, CPU MHz, temp CPU/GPU, fb0, kontrolery",     VIEW_DIAG },
    { "WYJSCIE (TIMEMACHINE)", "Czysty powrot bez zapisu na pamiec eMMC",         VIEW_MENU },
};

static const unsigned char *glyph5x7(char c) {
    static const unsigned char space[7] = {0,0,0,0,0,0,0};
    static const unsigned char dash[7]  = {0,0,0,31,0,0,0};
    static const unsigned char colon[7] = {0,4,0,0,0,4,0};
    static const unsigned char slash[7] = {1,2,2,4,8,8,16};
    static const unsigned char dot[7]   = {0,0,0,0,0,0,4};
    static const unsigned char lparen[7]= {2,4,8,8,8,4,2};
    static const unsigned char rparen[7]= {8,4,2,2,2,4,8};
    static const unsigned char eq[7]    = {0,0,31,0,31,0,0};
    static const unsigned char plus[7]  = {0,4,4,31,4,4,0};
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
    if (u == '=') return eq;
    if (u == '+') return plus;
    if (u == '%') return pct;
    return space;
}

static inline uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

typedef struct {
    uint32_t *px;
    int w;
    int h;
    int stride_px;
} FB;

static void fb_rect(const FB *fb, int x, int y, int w, int h, uint32_t c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > fb->w) w = fb->w - x;
    if (y + h > fb->h) h = fb->h - y;
    for (int yy = y; yy < y + h; ++yy) {
        uint32_t *row = fb->px + yy * fb->stride_px;
        for (int xx = x; xx < x + w; ++xx) row[xx] = c;
    }
}

static void fb_text(const FB *fb, int x, int y, int scale, const char *txt, uint32_t c) {
    int cx = x;
    for (const char *p = txt; *p; ++p) {
        const unsigned char *g = glyph5x7(*p);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (g[row] & (1 << (4 - col))) {
                    fb_rect(fb, cx + col * scale, y + row * scale, scale, scale, c);
                }
            }
        }
        cx += 6 * scale;
    }
}

static void fb_bevel(const FB *fb, int x, int y, int w, int h, uint32_t fill) {
    fb_rect(fb, x, y, w, h, fill);
    fb_rect(fb, x, y, w, 2, rgb(255, 255, 255));
    fb_rect(fb, x, y, 2, h, rgb(255, 255, 255));
    fb_rect(fb, x, y + h - 2, w, 2, rgb(0, 0, 0));
    fb_rect(fb, x + w - 2, y, 2, h, rgb(0, 0, 0));
}

static void fb_bar(const FB *fb, int x, int y, int w, int h, int pct, uint32_t color) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    fb_bevel(fb, x, y, w, h, rgb(0, 34, 68));
    int inner_w = (w - 8) * pct / 100;
    if (inner_w > 0) fb_rect(fb, x + 4, y + 4, inner_w, h - 8, color);
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void read_first_line(const char *path, char *buf, size_t len, const char *fallback) {
    FILE *f = fopen(path, "r");
    if (!f) { snprintf(buf, len, "%s", fallback); return; }
    if (!fgets(buf, (int)len, f)) snprintf(buf, len, "%s", fallback);
    fclose(f);
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
}

static long read_temp_c(int zone) {
    char path[96], buf[32];
    snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/temp", zone);
    read_first_line(path, buf, sizeof(buf), "0");
    long v = atol(buf);
    if (v > 1000) v /= 1000;
    return v;
}

static void read_mem(long *tot_mb, long *used_mb, long *free_mb, long *cache_mb) {
    long total = 0, free_kb = 0, avail = 0, buf = 0, cached = 0;
    FILE *f = fopen("/proc/meminfo", "r");
    if (f) {
        char line[128];
        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "MemTotal:", 9) == 0) sscanf(line + 9, "%ld", &total);
            else if (strncmp(line, "MemFree:", 8) == 0) sscanf(line + 8, "%ld", &free_kb);
            else if (strncmp(line, "MemAvailable:", 13) == 0) sscanf(line + 13, "%ld", &avail);
            else if (strncmp(line, "Buffers:", 8) == 0) sscanf(line + 8, "%ld", &buf);
            else if (strncmp(line, "Cached:", 7) == 0) sscanf(line + 7, "%ld", &cached);
        }
        fclose(f);
    }
    *tot_mb = total / 1024;
    *free_mb = (avail > 0 ? avail : free_kb) / 1024;
    *cache_mb = (buf + cached) / 1024;
    *used_mb = *tot_mb - (free_kb / 1024) - *cache_mb;
    if (*used_mb < 0) *used_mb = 0;
}

static void draw_header(const FB *fb, const char *title) {
    long tot, used, free_mb, cache, cpu_t = read_temp_c(0);
    char freq_s[32], status[160];
    read_mem(&tot, &used, &free_mb, &cache);
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", freq_s, sizeof(freq_s), "0");
    snprintf(status, sizeof(status), "RAM %ld/%ld MB  CPU %ld MHZ  TEMP %ld C",
             free_mb, tot, atol(freq_s) / 1000, cpu_t);

    fb_rect(fb, 0, 0, fb->w, fb->h, rgb(0, 85, 170));
    fb_rect(fb, 0, 0, fb->w, 46, rgb(255, 255, 255));
    fb_text(fb, 20, 12, 3, title, rgb(0, 0, 0));
    fb_text(fb, fb->w - 520, 16, 2, status, rgb(0, 85, 170));
}

static void draw_footer(const FB *fb, const char *hint) {
    fb_rect(fb, 0, fb->h - 42, fb->w, 42, rgb(0, 0, 0));
    fb_text(fb, 24, fb->h - 28, 2, hint, rgb(255, 255, 255));
}

static void draw_menu(const FB *fb, int selected) {
    draw_header(fb, "THEA1200 HYBRID OS WORKBENCH 1.0");
    fb_text(fb, 60, 78, 3, "INTERAKTYWNY TESTBENCH (AARCH64)", rgb(255, 255, 255));
    fb_text(fb, 60, 112, 2, "ZERO ZALEZNOSCI - TIMEMACHINE - DOMYSLNIE 1488 MHZ", rgb(180, 220, 255));

    for (int i = 0; i < MENU_COUNT; ++i) {
        bool active = (i == selected);
        int bx = 60, by = 165 + i * 90, bw = fb->w - 120, bh = 74;
        fb_bevel(fb, bx, by, bw, bh, active ? rgb(255, 136, 0) : rgb(0, 68, 136));
        fb_text(fb, bx + 28, by + 14, 3, MENU_ITEMS[i].label,
                active ? rgb(0, 0, 0) : rgb(255, 255, 255));
        fb_text(fb, bx + 28, by + 46, 2, MENU_ITEMS[i].desc,
                active ? rgb(30, 30, 30) : rgb(200, 225, 255));
    }
    draw_footer(fb, "GORA/DOL: WYBOR   ENTER/A: URUCHOM   ESC/B: WYJSCIE");
}

static void draw_cpu_bench(const FB *fb) {
    char buf[160], freq_s[32];
    draw_header(fb, "TEST CPU - LICZENIE...");
    fb_bevel(fb, 80, 160, fb->w - 160, 360, rgb(0, 51, 102));
    fb_text(fb, 120, 200, 3, "URUCHAMIAM BENCHMARK CPU (20 MLN OP)...", rgb(255, 220, 80));

    long t0 = read_temp_c(0);
    const uint32_t ITERS = 20000000u;
    volatile uint32_t sink = 0;
    uint32_t x = 0x12345678u;
    double s = now_ms();
    for (uint32_t i = 0; i < ITERS; ++i) {
        x = x * 1664525u + 1013904223u;
        x ^= (x >> 13);
    }
    double dt = now_ms() - s;
    sink = x;
    (void)sink;
    long t1 = read_temp_c(0);
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", freq_s, sizeof(freq_s), "0");
    double mops = (dt > 0.0) ? ((double)ITERS / (dt * 1000.0)) : 0.0;

    draw_header(fb, "WYNIK BENCHMARKU CPU");
    fb_bevel(fb, 80, 110, fb->w - 160, 480, rgb(0, 51, 102));
    fb_text(fb, 120, 150, 3, "BENCHMARK ZAKONCZONY!", rgb(120, 255, 140));

    snprintf(buf, sizeof(buf), "CZAS:       %.1f MS", dt);
    fb_text(fb, 120, 220, 3, buf, rgb(255, 255, 255));
    snprintf(buf, sizeof(buf), "WYDAJNOSC:  %.1f MOPS (1 RDZEN)", mops);
    fb_text(fb, 120, 270, 3, buf, rgb(255, 220, 80));
    snprintf(buf, sizeof(buf), "ZEGAR CPU:  %ld MHZ", atol(freq_s) / 1000);
    fb_text(fb, 120, 320, 3, buf, rgb(180, 220, 255));
    snprintf(buf, sizeof(buf), "TEMP CPU:   %ld C -> %ld C", t0, t1);
    fb_text(fb, 120, 370, 3, buf, rgb(255, 160, 120));

    int score_pct = (int)(mops * 100.0 / 350.0);
    fb_bar(fb, 120, 440, fb->w - 240, 42, score_pct, rgb(255, 136, 0));
    snprintf(buf, sizeof(buf), "KONTROLNA SKALA: %d%% (ODNIESIENIE 350 MOPS)", score_pct > 100 ? 100 : score_pct);
    fb_text(fb, 120, 505, 2, buf, rgb(200, 225, 255));

    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
}

static void draw_ram_bench(const FB *fb) {
    char buf[160];
    const size_t SIZE = 32u * 1024u * 1024u;
    draw_header(fb, "TEST PAMIECI RAM (32 MB)...");
    fb_bevel(fb, 80, 160, fb->w - 160, 360, rgb(0, 51, 102));
    fb_text(fb, 120, 200, 3, "TESTUJE ZAPIS I ODCZYT 32 MB...", rgb(255, 220, 80));

    uint32_t *mem = malloc(SIZE);
    if (!mem) {
        fb_text(fb, 120, 280, 3, "BLAD ALOKACJI 32 MB RAM!", rgb(255, 100, 100));
        draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
        return;
    }

    size_t words = SIZE / sizeof(uint32_t);
    double s1 = now_ms();
    for (size_t i = 0; i < words; ++i) mem[i] = (uint32_t)(i ^ 0xA5A55A5Au);
    double dt_w = now_ms() - s1;

    volatile uint64_t sum = 0;
    double s2 = now_ms();
    for (size_t i = 0; i < words; ++i) sum += mem[i];
    double dt_r = now_ms() - s2;
    (void)sum;
    free(mem);

    double mb_w = (dt_w > 0.0) ? (32000.0 / dt_w) : 0.0;
    double mb_r = (dt_r > 0.0) ? (32000.0 / dt_r) : 0.0;

    draw_header(fb, "WYNIK TESTU RAM (32 MB)");
    fb_bevel(fb, 80, 110, fb->w - 160, 480, rgb(0, 51, 102));
    fb_text(fb, 120, 150, 3, "TEST PAMIECI ZAKONCZONY!", rgb(120, 255, 140));

    snprintf(buf, sizeof(buf), "ZAPIS:  %.0f MB/S  (%.1f MS)", mb_w, dt_w);
    fb_text(fb, 120, 230, 3, buf, rgb(255, 220, 80));
    fb_bar(fb, 120, 280, fb->w - 240, 38, (int)(mb_w / 15.0), rgb(80, 220, 120));

    snprintf(buf, sizeof(buf), "ODCZYT: %.0f MB/S  (%.1f MS)", mb_r, dt_r);
    fb_text(fb, 120, 360, 3, buf, rgb(180, 220, 255));
    fb_bar(fb, 120, 410, fb->w - 240, 38, (int)(mb_r / 15.0), rgb(80, 180, 255));

    fb_text(fb, 120, 490, 2, "ALOKACJA 32 MB ZWOLNIONA NATYCHMIAST (TIMEMACHINE)", rgb(200, 225, 255));
    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
}

static void draw_color_test(const FB *fb) {
    /* Klasyczne amigowe pasy Copper */
    for (int y = 0; y < fb->h; ++y) {
        uint8_t r = (uint8_t)((y * 255) / fb->h);
        uint8_t g = (uint8_t)(((y * 510) / fb->h) & 255);
        uint8_t b = (uint8_t)(255 - r);
        fb_rect(fb, 0, y, fb->w, 1, rgb(r, g, b));
    }
    /* Ramka overscan + paski RGB */
    fb_rect(fb, 0, 0, fb->w, 4, rgb(255, 255, 255));
    fb_rect(fb, 0, fb->h - 4, fb->w, 4, rgb(255, 255, 255));
    fb_rect(fb, 0, 0, 4, fb->h, rgb(255, 255, 255));
    fb_rect(fb, fb->w - 4, 0, 4, fb->h, rgb(255, 255, 255));

    int bw = (fb->w - 160) / 4;
    fb_rect(fb, 80, 260, bw, 180, rgb(255, 0, 0));
    fb_rect(fb, 80 + bw, 260, bw, 180, rgb(0, 255, 0));
    fb_rect(fb, 80 + bw * 2, 260, bw, 180, rgb(0, 0, 255));
    fb_rect(fb, 80 + bw * 3, 260, bw, 180, rgb(255, 255, 255));

    char res[80];
    snprintf(res, sizeof(res), "TEST OBRAZU %dx%d 32BPP - AMIGA COPPER", fb->w, fb->h);
    fb_bevel(fb, 80, 140, fb->w - 160, 74, rgb(0, 0, 0));
    fb_text(fb, 110, 166, 3, res, rgb(255, 255, 255));
    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
}

static void draw_diag(const FB *fb, int nfds) {
    char buf[160], freq_c[32], freq_m[32], gov[32], kern[96];
    long tot, used, free_mb, cache;
    read_mem(&tot, &used, &free_mb, &cache);
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", freq_c, sizeof(freq_c), "0");
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", freq_m, sizeof(freq_m), "0");
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", gov, sizeof(gov), "?");
    read_first_line("/proc/sys/kernel/osrelease", kern, sizeof(kern), "?");

    draw_header(fb, "DIAGNOSTYKA SPRZETU (LIVE)");
    fb_bevel(fb, 60, 86, fb->w - 120, 540, rgb(0, 51, 102));

    snprintf(buf, sizeof(buf), "KERNEL:      LINUX %s (AARCH64)", kern);
    fb_text(fb, 96, 122, 3, buf, rgb(255, 255, 255));
    snprintf(buf, sizeof(buf), "CPU ZEGAR:   %ld / %ld MHZ (%s)", atol(freq_c) / 1000, atol(freq_m) / 1000, gov);
    fb_text(fb, 96, 174, 3, buf, rgb(255, 220, 80));
    snprintf(buf, sizeof(buf), "TEMPERATURA: CPU %ld C   GPU %ld C", read_temp_c(0), read_temp_c(1));
    fb_text(fb, 96, 226, 3, buf, rgb(255, 160, 120));
    snprintf(buf, sizeof(buf), "RAM CALK.:   %ld MB  (UZYTE %ld MB, BUFORY %ld MB)", tot, used, cache);
    fb_text(fb, 96, 278, 2, buf, rgb(180, 220, 255));

    int ram_pct = (tot > 0) ? (int)((used * 100) / tot) : 0;
    fb_bar(fb, 96, 318, fb->w - 192, 34, ram_pct, rgb(80, 220, 120));

    snprintf(buf, sizeof(buf), "EKRAN FB0:   %dx%d 32BPP", fb->w, fb->h);
    fb_text(fb, 96, 390, 3, buf, rgb(255, 255, 255));
    snprintf(buf, sizeof(buf), "KONTROLERY:  %d URZADZEN /DEV/INPUT/EVENT", nfds);
    fb_text(fb, 96, 442, 3, buf, rgb(200, 225, 255));
    fb_text(fb, 96, 514, 2, "TRYB TIMEMACHINE: ZERO ZAPISU NA EMMC", rgb(120, 255, 140));
    fb_text(fb, 96, 550, 2, "ODSWIEZANIE CO 1 SEKUNDE", rgb(180, 220, 255));

    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
}

static int open_inputs(int fds[MAX_INPUT_FDS]) {
    int count = 0;
    DIR *d = opendir("/dev/input");
    if (!d) return 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL && count < MAX_INPUT_FDS) {
        if (strncmp(ent->d_name, "event", 5) != 0) continue;
        char path[280];
        snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) fds[count++] = fd;
    }
    closedir(d);
    return count;
}

int main(void) {
    int fbfd = open("/dev/fb0", O_RDWR);
    if (fbfd < 0) {
        fprintf(stderr, "BLAD: nie mozna otworzyc /dev/fb0: %s\n", strerror(errno));
        return 1;
    }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (ioctl(fbfd, FBIOGET_FSCREENINFO, &finfo) < 0 ||
        ioctl(fbfd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
        fprintf(stderr, "BLAD: ioctl fb0 nie powiodl sie: %s\n", strerror(errno));
        close(fbfd);
        return 1;
    }

    if (vinfo.bits_per_pixel != 32) {
        fprintf(stderr, "BLAD: oczekiwano 32 bpp na /dev/fb0 (jest %u)\n", vinfo.bits_per_pixel);
        close(fbfd);
        return 1;
    }

    size_t screensize = (size_t)finfo.smem_len;
    void *map = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
    if (map == MAP_FAILED) {
        fprintf(stderr, "BLAD: mmap /dev/fb0: %s\n", strerror(errno));
        close(fbfd);
        return 1;
    }

    FB fb = {
        .px = (uint32_t *)map,
        .w = (int)vinfo.xres,
        .h = (int)vinfo.yres,
        .stride_px = (int)(finfo.line_length / 4)
    };

    int fds[MAX_INPUT_FDS];
    int nfds = open_inputs(fds);
    int selected = 0;
    ViewMode mode = VIEW_MENU;
    draw_menu(&fb, selected);

    bool running = true;
    int ticks = 0;
    while (running) {
        bool dirty = false;
        for (int i = 0; i < nfds; ++i) {
            struct input_event ev;
            while (read(fds[i], &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                if (ev.type != EV_KEY || ev.value != 1) continue;
                if (mode == VIEW_MENU) {
                    if (ev.code == KEY_UP || ev.code == BTN_DPAD_UP || ev.code == KEY_W) {
                        selected = (selected + MENU_COUNT - 1) % MENU_COUNT;
                        dirty = true;
                    } else if (ev.code == KEY_DOWN || ev.code == BTN_DPAD_DOWN || ev.code == KEY_S) {
                        selected = (selected + 1) % MENU_COUNT;
                        dirty = true;
                    } else if (ev.code == KEY_ESC || ev.code == KEY_Q || ev.code == BTN_EAST) {
                        running = false;
                    } else if (ev.code == KEY_ENTER || ev.code == KEY_SPACE ||
                               ev.code == BTN_SOUTH || ev.code == BTN_START) {
                        if (selected == MENU_COUNT - 1) {
                            running = false;
                        } else {
                            mode = MENU_ITEMS[selected].target;
                            if (mode == VIEW_CPU_BENCH) draw_cpu_bench(&fb);
                            else if (mode == VIEW_RAM_BENCH) draw_ram_bench(&fb);
                            else if (mode == VIEW_COLOR_TEST) draw_color_test(&fb);
                            else if (mode == VIEW_DIAG) draw_diag(&fb, nfds);
                            dirty = false;
                        }
                    }
                } else {
                    if (ev.code == KEY_ENTER || ev.code == KEY_SPACE || ev.code == KEY_ESC ||
                        ev.code == KEY_Q || ev.code == BTN_SOUTH || ev.code == BTN_EAST || ev.code == BTN_START) {
                        mode = VIEW_MENU;
                        dirty = true;
                    }
                }
            }
        }
        if (++ticks >= 40) {
            if (mode == VIEW_MENU || mode == VIEW_DIAG) dirty = true;
            ticks = 0;
        }
        if (dirty) {
            if (mode == VIEW_MENU) draw_menu(&fb, selected);
            else if (mode == VIEW_DIAG) draw_diag(&fb, nfds);
        }
        usleep(25000);
    }

    for (int i = 0; i < nfds; ++i) close(fds[i]);
    munmap(map, screensize);
    close(fbfd);
    return 0;
}
