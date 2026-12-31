#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

/* ============================================================================
 * THEA1200 Hybrid OS - Interaktywny Workbench FB (1280x720@32bpp, aarch64)
 * ============================================================================
 * - ZERO zależności zewnętrznych (statyczny ELF aarch64, -static -pthread)
 * - Benchmark 1 rdzeń + MULTIRDZENIE (pthread, wszystkie dostępne rdzenie)
 * - Live zużycie CPU % (/proc/stat), RAM %, temperatury CPU/GPU
 * - Wersje: jądro Linux, liczba modułów, Mali/fb0, glibc (z /lib/libc.so.6)
 * - 100% TimeMachine: zero zapisów na eMMC
 */

#define MENU_COUNT 8
#define MAX_INPUT_FDS 16
#define MAX_CORES 16
#define MAX_ITEMS 64

typedef enum {
    VIEW_MENU = 0,
    VIEW_LAUNCHER,
    VIEW_CPU_BENCH,
    VIEW_RAM_BENCH,
    VIEW_USB_BENCH,
    VIEW_COLOR_TEST,
    VIEW_DIAG,
    VIEW_USB
} ViewMode;

typedef struct {
    const char *label;
    const char *desc;
    ViewMode target;
} MenuItem;

static const MenuItem MENU_ITEMS[MENU_COUNT] = {
    { "AMIGA: GRY I DEMA",        "Tylko pliki .hdf/.lha/.adf/.iso/.cue/.chd",   VIEW_LAUNCHER },
    { "AMIBERRY GUI (MALI-T720)", "Pelne GUI emulatora ze sprzetowym GPU",       VIEW_MENU },
    { "TEST CPU (1 + MULTICORE)", "Benchmark 1 rdzen vs 4 rdzenie + temp",       VIEW_CPU_BENCH },
    { "TEST PAMIECI RAM",         "Zapis i odczyt 32 MB w RAM (MB/s)",           VIEW_RAM_BENCH },
    { "TEST PREDKOSCI USB",       "Zapis i odczyt 16 MB na pendrive (MB/s)",     VIEW_USB_BENCH },
    { "TEST EKRANU (COPPER)",     "Plansza 1280x720 32bpp RGB i gradient",       VIEW_COLOR_TEST },
    { "DIAGNOSTYKA NA ZYWO",      "CPU%, RAM%, temp, jadro, Mali, glibc",        VIEW_DIAG },
    { "WYJSCIE (TIMEMACHINE)",    "Czysty powrot bez zapisu na pamiec eMMC",     VIEW_MENU },
};

typedef struct {
    char name[96];
    char path[320];
    char tag[12];
    long size_kb;
} LaunchEntry;

static LaunchEntry g_entries[MAX_ITEMS];
static int g_entry_count = 0;
static int g_entry_sel = 0;
static bool g_osd_on = false;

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
    static const unsigned char under[7] = {0,0,0,0,0,0,31};
    static const unsigned char lbr[7]   = {14,8,8,8,8,8,14};
    static const unsigned char rbr[7]   = {14,2,2,2,2,2,14};
    static const unsigned char comma[7] = {0,0,0,0,0,4,8};
    static const unsigned char gt[7]    = {8,4,2,1,2,4,8};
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
    if (u == '_') return under;
    if (u == '[') return lbr;
    if (u == ']') return rbr;
    if (u == ',') return comma;
    if (u == '>') return gt;
    return space;
}

static inline uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

typedef struct {
    uint32_t *px;     /* backbuffer w RAM (zero migania!) */
    uint32_t *hw;     /* realny /dev/fb0 */
    int w;
    int h;
    int stride_px;
} FB;

static void fb_present(const FB *fb) {
    if (!fb->hw || !fb->px) return;
    for (int y = 0; y < fb->h; ++y) {
        memcpy(fb->hw + y * fb->stride_px,
               fb->px + y * fb->stride_px,
               (size_t)fb->w * 4u);
    }
}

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

static int read_cpu_usage_pct(void) {
    static unsigned long long prev_total = 0, prev_idle = 0;
    static int last_pct = 0;
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return last_pct;
    unsigned long long u=0, n=0, s=0, idle=0, iow=0, irq=0, sirq=0, st=0;
    if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
               &u, &n, &s, &idle, &iow, &irq, &sirq, &st) == 8) {
        unsigned long long tot = u + n + s + idle + iow + irq + sirq + st;
        unsigned long long idl = idle + iow;
        if (prev_total > 0 && tot > prev_total) {
            unsigned long long dt = tot - prev_total;
            unsigned long long di = idl - prev_idle;
            last_pct = (int)(((dt - di) * 100ULL) / dt);
        }
        prev_total = tot;
        prev_idle = idl;
    }
    fclose(f);
    return last_pct;
}

static int count_modules(void) {
    FILE *f = fopen("/proc/modules", "r");
    if (!f) return 0;
    int cnt = 0;
    char line[256];
    while (fgets(line, sizeof(line), f)) cnt++;
    fclose(f);
    return cnt;
}

static void read_glibc_ver(char *buf, size_t len) {
    char linkbuf[64];
    ssize_t n = readlink("/lib/libc.so.6", linkbuf, sizeof(linkbuf) - 1);
    if (n > 0) {
        linkbuf[n] = '\0';
        snprintf(buf, len, "%.*s", (int)(len - 1), linkbuf);
        return;
    }
    n = readlink("/lib/aarch64-linux-gnu/libc.so.6", linkbuf, sizeof(linkbuf) - 1);
    if (n > 0) {
        linkbuf[n] = '\0';
        snprintf(buf, len, "%.*s", (int)(len - 1), linkbuf);
        return;
    }
    snprintf(buf, len, "STATIC (WLASNY LIBC)");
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
    int cpu_pct = read_cpu_usage_pct();
    char status[160];
    read_mem(&tot, &used, &free_mb, &cache);
    snprintf(status, sizeof(status), "CPU %d%%  T:%ldC  RAM %ld/%ld MB", cpu_pct, cpu_t, free_mb, tot);

    fb_rect(fb, 0, 0, fb->w, fb->h, rgb(0, 85, 170));
    fb_rect(fb, 0, 0, fb->w, 46, rgb(255, 255, 255));
    fb_text(fb, 20, 12, 3, title, rgb(0, 0, 0));
    fb_text(fb, fb->w - 460, 16, 2, status, rgb(0, 85, 170));
}

static void draw_footer(const FB *fb, const char *hint) {
    fb_rect(fb, 0, fb->h - 42, fb->w, 42, rgb(0, 0, 0));
    fb_text(fb, 24, fb->h - 28, 2, hint, rgb(255, 255, 255));
}

static void fb_present(const FB *fb);

static void draw_osd_overlay(const FB *fb) {
    if (!g_osd_on) return;
    int ox = fb->w - 360;
    int oy = 46;
    int ow = 342;
    int oh = 132;
    int cpu = read_cpu_usage_pct();
    char fbuf[32];
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", fbuf, sizeof(fbuf), "0");
    int freq_khz = atoi(fbuf);
    long t_cpu = read_temp_c(0);
    long t_gpu = read_temp_c(1);
    long m_tot = 0, m_used = 0, m_free = 0, m_cache = 0;
    read_mem(&m_tot, &m_used, &m_free, &m_cache);
    int m_pct = (m_tot > 0) ? (int)(m_used * 100 / m_tot) : 0;

    fb_rect(fb, ox, oy, ow, oh, rgb(12, 18, 32));
    fb_rect(fb, ox, oy, ow, 2, rgb(255, 136, 0));
    fb_rect(fb, ox, oy + oh - 2, ow, 2, rgb(255, 136, 0));
    fb_rect(fb, ox, oy, 2, oh, rgb(255, 136, 0));
    fb_rect(fb, ox + ow - 2, oy, 2, oh, rgb(255, 136, 0));

    char b[96];
    fb_text(fb, ox + 12, oy + 10, 2, "THEA1200 OSD [O/TAB/SEL]", rgb(255, 200, 80));
    snprintf(b, sizeof(b), "CPU: %3d%%  %d MHZ", cpu, freq_khz / 1000);
    fb_text(fb, ox + 12, oy + 36, 2, b, rgb(255, 255, 255));
    uint32_t tcol = (t_cpu >= 75) ? rgb(255, 80, 80) : (t_cpu >= 65) ? rgb(255, 220, 80) : rgb(100, 255, 140);
    snprintf(b, sizeof(b), "TMP: CPU %ldC  GPU %ldC", t_cpu, t_gpu);
    fb_text(fb, ox + 12, oy + 58, 2, b, tcol);
    snprintf(b, sizeof(b), "RAM: %ld/%ld MB (%d%%)", m_used, m_tot, m_pct);
    fb_text(fb, ox + 12, oy + 80, 2, b, rgb(160, 220, 255));
    fb_text(fb, ox + 12, oy + 102, 2, "GPU: MALI-T720  1280X720", rgb(200, 200, 200));
    fb_present(fb);
}

static void draw_menu(const FB *fb, int selected) {
    draw_header(fb, "THEA1200 HYBRID OS WORKBENCH 3.0");
    fb_text(fb, 60, 58, 2, "INTERAKTYWNY LAUNCHER AMIGA + LINUX (AARCH64, TIMEMACHINE)", rgb(180, 220, 255));

    int row_h = (fb->h >= 900) ? 72 : 58;
    int row_gap = (fb->h >= 900) ? 12 : 8;
    int start_y = (fb->h >= 900) ? 120 : 96;
    for (int i = 0; i < MENU_COUNT; ++i) {
        bool active = (i == selected);
        int bx = 60, by = start_y + i * (row_h + row_gap), bw = fb->w - 120, bh = row_h;
        fb_bevel(fb, bx, by, bw, bh, active ? rgb(255, 136, 0) : rgb(0, 68, 136));
        fb_text(fb, bx + 24, by + 8, 3, MENU_ITEMS[i].label,
                active ? rgb(0, 0, 0) : rgb(255, 255, 255));
        fb_text(fb, bx + 24, by + 35, 2, MENU_ITEMS[i].desc,
                active ? rgb(30, 30, 30) : rgb(200, 225, 255));
    }
    draw_footer(fb, "GORA/DOL: WYBOR  ENTER/A: URUCHOM  P/L1/R1: ZRZUT  ESC/B: WYJSCIE");
    fb_present(fb);
}

static bool has_ext_ci(const char *name, const char *ext) {
    size_t nl = strlen(name), el = strlen(ext);
    if (nl < el) return false;
    const char *p = name + (nl - el);
    for (size_t i = 0; i < el; ++i) {
        if (tolower((unsigned char)p[i]) != tolower((unsigned char)ext[i])) return false;
    }
    return true;
}

static void scan_dir_for_launch(const char *dir, const char *tag) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && g_entry_count < MAX_ITEMS) {
        if (e->d_name[0] == '.') continue;
        if (strncasecmp(e->d_name, "thea1200_system", 15) == 0 ||
            strncasecmp(e->d_name, "THEA1200_Hybrid_OS", 18) == 0) continue;
        bool ok = has_ext_ci(e->d_name, ".hdf") || has_ext_ci(e->d_name, ".lha") ||
                  has_ext_ci(e->d_name, ".adf") || has_ext_ci(e->d_name, ".iso") ||
                  has_ext_ci(e->d_name, ".cue") || has_ext_ci(e->d_name, ".chd");
        if (!ok) continue;
        char full[384];
        struct stat st;
        snprintf(full, sizeof(full), "%s/%s", dir, e->d_name);
        if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        LaunchEntry *en = &g_entries[g_entry_count++];
        snprintf(en->name, sizeof(en->name), "%.95s", e->d_name);
        snprintf(en->path, sizeof(en->path), "%.319s", full);
        snprintf(en->tag, sizeof(en->tag), "%.11s", tag);
        en->size_kb = (long)(st.st_size / 1024);
    }
    closedir(d);
}

static const char *find_usb_slot(void);

static void scan_all_launchables(void) {
    g_entry_count = 0;
    g_entry_sel = 0;
    const char *slot = find_usb_slot();
    if (!slot) return;
    char dpath[320];
    snprintf(dpath, sizeof(dpath), "%s/Demos", slot);    scan_dir_for_launch(dpath, "DEMO");
    snprintf(dpath, sizeof(dpath), "%s/Games", slot);    scan_dir_for_launch(dpath, "GRA");
    snprintf(dpath, sizeof(dpath), "%s/Programs", slot); scan_dir_for_launch(dpath, "PROG");
    snprintf(dpath, sizeof(dpath), "%s/WHDLoad", slot);  scan_dir_for_launch(dpath, "WHD");
    snprintf(dpath, sizeof(dpath), "%s/ADF", slot);      scan_dir_for_launch(dpath, "ADF");
}

static void draw_launcher_view(const FB *fb) {
    char buf[180];
    draw_header(fb, "AMIGA: GRY I DEMA (USB)");
    fb_bevel(fb, 48, 68, fb->w - 96, fb->h - 130, rgb(0, 51, 102));

    if (g_entry_count == 0) {
        fb_text(fb, 80, 140, 3, "BRAK PLIKOW .HDF / .LHA / .ADF / .SQXZ", rgb(255, 220, 80));
        fb_text(fb, 80, 196, 2, "WRZUC DEM/GRY DO: DEMOS/, GAMES/, PROGRAMS/ LUB HYBRIDOS/APPS/", rgb(180, 220, 255));
        draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
        fb_present(fb);
        return;
    }

    int visible = 10;
    int start = g_entry_sel - visible / 2;
    if (start < 0) start = 0;
    if (start + visible > g_entry_count) start = g_entry_count - visible;
    if (start < 0) start = 0;

    int y = 92;
    for (int i = start; i < g_entry_count && i < start + visible; ++i) {
        bool act = (i == g_entry_sel);
        fb_bevel(fb, 68, y, fb->w - 136, 44, act ? rgb(255, 136, 0) : rgb(0, 68, 136));
        if (g_entries[i].size_kb >= 1024)
            snprintf(buf, sizeof(buf), "[%-4s] %4ldM  %.48s", g_entries[i].tag, g_entries[i].size_kb / 1024, g_entries[i].name);
        else
            snprintf(buf, sizeof(buf), "[%-4s] %4ldK  %.48s", g_entries[i].tag, g_entries[i].size_kb, g_entries[i].name);
        fb_text(fb, 86, y + 13, 2, buf, act ? rgb(0, 0, 0) : rgb(255, 255, 255));
        y += 50;
    }
    snprintf(buf, sizeof(buf), "ZNALEZIONO: %d   WYBRANO: %d/%d", g_entry_count, g_entry_sel + 1, g_entry_count);
    fb_text(fb, 68, fb->h - 92, 2, buf, rgb(120, 255, 140));
    draw_footer(fb, "GORA/DOL: WYBOR  ENTER/A: WYBIERZ  P/L1/R1: ZRZUT  ESC/B: POWROT");
    fb_present(fb);
}

typedef struct {
    uint32_t iters;
    uint32_t seed;
    uint32_t out;
} BenchArg;

static void *bench_worker(void *p) {
    BenchArg *a = (BenchArg *)p;
    uint32_t x = a->seed;
    for (uint32_t i = 0; i < a->iters; ++i) {
        x = x * 1664525u + 1013904223u;
        x ^= (x >> 13);
        __asm__ volatile("" : "+r"(x));
    }
    a->out = x;
    return NULL;
}

static void log_result(const char *msg) {
    const char *slot = find_usb_slot();
    if (!slot) return;
    char path[320];
    snprintf(path, sizeof(path), "%s/HybridOS/workbench_results.log", slot);
    FILE *f = fopen(path, "a");
    if (!f) return;
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char ts[32] = "brak-daty";
    if (tm_info) strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", tm_info);
    fprintf(f, "[%s] %s\n", ts, msg);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
}

static void save_screenshot_bmp(const FB *fb) {
    const char *slot = find_usb_slot();
    if (!slot) return;
    char path[320];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char ts[32] = "shot";
    if (tm_info) strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", tm_info);
    snprintf(path, sizeof(path), "%s/HybridOS/screenshot_%s.bmp", slot, ts);

    FILE *f = fopen(path, "wb");
    if (!f) return;

    uint32_t row_bytes = (uint32_t)fb->w * 3u;
    uint32_t pad = (4u - (row_bytes % 4u)) % 4u;
    uint32_t stride = row_bytes + pad;
    uint32_t img_size = stride * (uint32_t)fb->h;
    uint32_t file_size = 54u + img_size;

    uint8_t hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    hdr[2] = file_size & 0xFF; hdr[3] = (file_size >> 8) & 0xFF;
    hdr[4] = (file_size >> 16) & 0xFF; hdr[5] = (file_size >> 24) & 0xFF;
    hdr[10] = 54;
    hdr[14] = 40;
    uint32_t w = (uint32_t)fb->w, h = (uint32_t)fb->h;
    hdr[18] = w & 0xFF; hdr[19] = (w >> 8) & 0xFF; hdr[20] = (w >> 16) & 0xFF; hdr[21] = (w >> 24) & 0xFF;
    hdr[22] = h & 0xFF; hdr[23] = (h >> 8) & 0xFF; hdr[24] = (h >> 16) & 0xFF; hdr[25] = (h >> 24) & 0xFF;
    hdr[26] = 1;
    hdr[28] = 24;
    hdr[34] = img_size & 0xFF; hdr[35] = (img_size >> 8) & 0xFF;
    hdr[36] = (img_size >> 16) & 0xFF; hdr[37] = (img_size >> 24) & 0xFF;
    fwrite(hdr, 1, 54, f);

    uint8_t *row = malloc(stride);
    if (row) {
        memset(row, 0, stride);
        for (int y = fb->h - 1; y >= 0; --y) {
            const uint32_t *src = fb->px + y * fb->stride_px;
            for (int x = 0; x < fb->w; ++x) {
                uint32_t p = src[x];
                row[x * 3 + 0] = (uint8_t)(p & 0xFF);         /* B */
                row[x * 3 + 1] = (uint8_t)((p >> 8) & 0xFF);  /* G */
                row[x * 3 + 2] = (uint8_t)((p >> 16) & 0xFF); /* R */
            }
            fwrite(row, 1, stride, f);
        }
        free(row);
    }
    fflush(f);
    fsync(fileno(f));
    fclose(f);
    log_result("SCREENSHOT zapisany do HybridOS/screenshot_*.bmp");
    fb_rect(fb, 0, fb->h - 42, fb->w, 42, rgb(0, 120, 40));
    fb_text(fb, 24, fb->h - 28, 2, "SCREENSHOT ZAPISANY NA USB (HYBRIDOS/SCREENSHOT_*.BMP)", rgb(255, 255, 255));
    fb_present(fb);
}

static void draw_cpu_bench(const FB *fb) {
    char buf[160], freq_s[32];
    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    if (cores < 1) cores = 1;
    if (cores > MAX_CORES) cores = MAX_CORES;

    draw_header(fb, "TEST CPU (1 + MULTICORE)...");
    fb_bevel(fb, 80, 160, fb->w - 160, 360, rgb(0, 51, 102));
    snprintf(buf, sizeof(buf), "LICZENIE: 1 RDZEN + %ld RDZENI...", cores);
    fb_text(fb, 120, 220, 3, buf, rgb(255, 220, 80));
    fb_present(fb);

    const uint32_t ITERS = 20000000u;
    long t0 = read_temp_c(0);
    long g0 = read_temp_c(1);

    /* Test 1: pojedynczy rdzeń */
    BenchArg single = { .iters = ITERS, .seed = 0x12345678u, .out = 0 };
    double s1 = now_ms();
    bench_worker(&single);
    double dt1 = now_ms() - s1;
    double mops1 = (dt1 > 0.0) ? ((double)ITERS / (dt1 * 1000.0)) : 0.0;

    /* Test 2: wszystkie rdzenie równolegle */
    pthread_t th[MAX_CORES];
    BenchArg args[MAX_CORES];
    double s2 = now_ms();
    for (long i = 0; i < cores; ++i) {
        args[i].iters = ITERS;
        args[i].seed = 0x12345678u + (uint32_t)i;
        args[i].out = 0;
        pthread_create(&th[i], NULL, bench_worker, &args[i]);
    }
    for (long i = 0; i < cores; ++i) pthread_join(th[i], NULL);
    double dt_m = now_ms() - s2;
    double mops_m = (dt_m > 0.0) ? (((double)ITERS * (double)cores) / (dt_m * 1000.0)) : 0.0;
    double scale = (mops1 > 0.0) ? (mops_m / mops1) : 1.0;

    long t1 = read_temp_c(0);
    long g1 = read_temp_c(1);
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", freq_s, sizeof(freq_s), "0");

    draw_header(fb, "WYNIK BENCHMARKU CPU");
    fb_bevel(fb, 60, 96, fb->w - 120, 520, rgb(0, 51, 102));
    fb_text(fb, 100, 130, 3, "BENCHMARK ZAKONCZONY!", rgb(120, 255, 140));

    snprintf(buf, sizeof(buf), "1 RDZEN:     %.1f MOPS  (%.1f MS)", mops1, dt1);
    fb_text(fb, 100, 198, 3, buf, rgb(255, 255, 255));
    fb_bar(fb, 100, 240, fb->w - 200, 34, (int)(mops1 * 100.0 / 350.0), rgb(80, 180, 255));

    snprintf(buf, sizeof(buf), "%ld RDZENI:   %.1f MOPS  (%.1f MS)", cores, mops_m, dt_m);
    fb_text(fb, 100, 304, 3, buf, rgb(255, 220, 80));
    fb_bar(fb, 100, 346, fb->w - 200, 34, (int)(mops_m * 100.0 / (350.0 * cores)), rgb(255, 136, 0));

    snprintf(buf, sizeof(buf), "SKALOWANIE:  %.2fX   ZEGAR: %ld MHZ", scale, atol(freq_s) / 1000);
    fb_text(fb, 100, 412, 3, buf, rgb(180, 220, 255));
    snprintf(buf, sizeof(buf), "TEMP CPU: %ld C -> %ld C   GPU: %ld C -> %ld C", t0, t1, g0, g1);
    fb_text(fb, 100, 466, 3, buf, rgb(255, 160, 120));

    snprintf(buf, sizeof(buf), "CPU_BENCH: 1C=%.1f MOPS (%.1f ms) | %ldC=%.1f MOPS (%.1f ms) | scale=%.2fx | %ld MHz | CPU %ld->%ldC GPU %ld->%ldC",
             mops1, dt1, cores, mops_m, dt_m, scale, atol(freq_s) / 1000, t0, t1, g0, g1);
    log_result(buf);

    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
    fb_present(fb);
}

static void draw_ram_bench(const FB *fb) {
    char buf[160];
    const size_t SIZE = 32u * 1024u * 1024u;
    draw_header(fb, "TEST PAMIECI RAM (32 MB)...");
    fb_bevel(fb, 80, 160, fb->w - 160, 360, rgb(0, 51, 102));
    fb_text(fb, 120, 200, 3, "TESTUJE ZAPIS I ODCZYT 32 MB...", rgb(255, 220, 80));
    fb_present(fb);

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
    snprintf(buf, sizeof(buf), "RAM_BENCH_32MB: write=%.0f MB/s (%.1f ms) | read=%.0f MB/s (%.1f ms)",
             mb_w, dt_w, mb_r, dt_r);
    log_result(buf);
    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
    fb_present(fb);
}

static void draw_usb_bench(const FB *fb) {
    char buf[200], path[320];
    const char *slot = find_usb_slot();
    draw_header(fb, "TEST PREDKOSCI USB (16 MB)...");
    fb_bevel(fb, 80, 160, fb->w - 160, 360, rgb(0, 51, 102));
    fb_text(fb, 120, 210, 3, "TESTUJE ZAPIS I ODCZYT 16 MB NA USB...", rgb(255, 220, 80));
    fb_present(fb);

    if (!slot) {
        fb_text(fb, 120, 290, 3, "BLAD: BRAK ZAMONTOWANEGO USB!", rgb(255, 100, 100));
        draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
        fb_present(fb);
        return;
    }

    const size_t CHUNK = 1024u * 1024u;
    const int COUNT = 16;
    uint8_t *blk = malloc(CHUNK);
    if (!blk) {
        fb_text(fb, 120, 290, 3, "BLAD ALOKACJI 1 MB BUFORA!", rgb(255, 100, 100));
        draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
        fb_present(fb);
        return;
    }
    memset(blk, 0x5A, CHUNK);
    snprintf(path, sizeof(path), "%s/HybridOS/_usb_bench.tmp", slot);

    double s1 = now_ms();
    FILE *fw = fopen(path, "wb");
    int ok_w = 0;
    if (fw) {
        ok_w = 1;
        for (int i = 0; i < COUNT; ++i) {
            if (fwrite(blk, 1, CHUNK, fw) != CHUNK) { ok_w = 0; break; }
        }
        fflush(fw);
        fsync(fileno(fw));
        fclose(fw);
    }
    double dt_w = now_ms() - s1;

    double s2 = now_ms();
    FILE *fr = fopen(path, "rb");
    int ok_r = 0;
    if (fr) {
        ok_r = 1;
        for (int i = 0; i < COUNT; ++i) {
            if (fread(blk, 1, CHUNK, fr) != CHUNK) { ok_r = 0; break; }
        }
        fclose(fr);
    }
    double dt_r = now_ms() - s2;
    free(blk);
    unlink(path);

    double mb_w = (ok_w && dt_w > 0.0) ? (16000.0 / dt_w) : 0.0;
    double mb_r = (ok_r && dt_r > 0.0) ? (16000.0 / dt_r) : 0.0;

    draw_header(fb, "WYNIK TESTU USB (16 MB)");
    fb_bevel(fb, 80, 110, fb->w - 160, 480, rgb(0, 51, 102));
    fb_text(fb, 120, 150, 3, "TEST USB ZAKONCZONY!", rgb(120, 255, 140));

    snprintf(buf, sizeof(buf), "ZAPIS:  %.1f MB/S  (%.1f MS)", mb_w, dt_w);
    fb_text(fb, 120, 230, 3, buf, rgb(255, 220, 80));
    fb_bar(fb, 120, 280, fb->w - 240, 38, (int)(mb_w * 2.0), rgb(255, 136, 0));

    snprintf(buf, sizeof(buf), "ODCZYT: %.1f MB/S  (%.1f MS)", mb_r, dt_r);
    fb_text(fb, 120, 360, 3, buf, rgb(180, 220, 255));
    fb_bar(fb, 120, 410, fb->w - 240, 38, (int)(mb_r * 2.0), rgb(80, 180, 255));

    fb_text(fb, 120, 490, 2, "PLIK TYMCZASOWY 16 MB USUNIETY PO TESCIE (SYNC)", rgb(200, 225, 255));
    snprintf(buf, sizeof(buf), "USB_BENCH_16MB: write=%.1f MB/s (%.1f ms) | read=%.1f MB/s (%.1f ms) | slot=%s",
             mb_w, dt_w, mb_r, dt_r, slot);
    log_result(buf);
    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
    fb_present(fb);
}

static void draw_color_test(const FB *fb) {
    for (int y = 0; y < fb->h; ++y) {
        uint8_t r = (uint8_t)((y * 255) / fb->h);
        uint8_t g = (uint8_t)(((y * 510) / fb->h) & 255);
        uint8_t b = (uint8_t)(255 - r);
        fb_rect(fb, 0, y, fb->w, 1, rgb(r, g, b));
    }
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
    fb_present(fb);
}

static void draw_diag(const FB *fb, int nfds) {
    char buf[160], freq_c[32], freq_m[32], gov[32], kern[96], glibc[64], mali_v[64];
    long tot, used, free_mb, cache;
    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    int cpu_pct = read_cpu_usage_pct();
    read_mem(&tot, &used, &free_mb, &cache);
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", freq_c, sizeof(freq_c), "0");
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", freq_m, sizeof(freq_m), "0");
    read_first_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", gov, sizeof(gov), "?");
    read_first_line("/proc/sys/kernel/osrelease", kern, sizeof(kern), "?");
    read_first_line("/sys/module/mali_kbase/version", mali_v, sizeof(mali_v), "OK (/dev/mali0)");
    read_glibc_ver(glibc, sizeof(glibc));

    draw_header(fb, "DIAGNOSTYKA SPRZETU (LIVE)");
    fb_bevel(fb, 50, 74, fb->w - 100, 574, rgb(0, 51, 102));

    snprintf(buf, sizeof(buf), "KERNEL:  LINUX %s (AARCH64, %ld RDZENI)", kern, cores);
    fb_text(fb, 84, 98, 2, buf, rgb(255, 255, 255));
    snprintf(buf, sizeof(buf), "SOC/CPU: SUN50IW6 CORTEX-A53   GLIBC: %s   MODULY: %d", glibc, count_modules());
    fb_text(fb, 84, 128, 2, buf, rgb(200, 225, 255));
    snprintf(buf, sizeof(buf), "GPU:     MALI-T720 (%s)   FB0: %dx%d 32BPP", mali_v, fb->w, fb->h);
    fb_text(fb, 84, 158, 2, buf, rgb(180, 220, 255));
    snprintf(buf, sizeof(buf), "API GFX: EGL/GLES2=%s   VULKAN=BRAK   DRM=BRAK",
             access("/usr/lib/libGLESv2.so", F_OK) == 0 ? "TAK" : "BRAK");
    fb_text(fb, 84, 188, 2, buf, rgb(180, 220, 255));
    snprintf(buf, sizeof(buf), "CPU:     %ld / %ld MHZ (%s)   TEMP CPU %ld C / GPU %ld C",
             atol(freq_c) / 1000, atol(freq_m) / 1000, gov, read_temp_c(0), read_temp_c(1));
    fb_text(fb, 84, 222, 2, buf, rgb(255, 220, 80));

    snprintf(buf, sizeof(buf), "ZUZYCIE CPU: %d%%", cpu_pct);
    fb_text(fb, 84, 270, 3, buf, rgb(255, 255, 255));
    fb_bar(fb, 84, 306, fb->w - 168, 34, cpu_pct, rgb(255, 136, 0));

    int ram_pct = (tot > 0) ? (int)((used * 100) / tot) : 0;
    snprintf(buf, sizeof(buf), "ZUZYCIE RAM: %ld / %ld MB (%d%%)  BUFORY: %ld MB", used, tot, ram_pct, cache);
    fb_text(fb, 84, 368, 3, buf, rgb(255, 255, 255));
    fb_bar(fb, 84, 404, fb->w - 168, 34, ram_pct, rgb(80, 220, 120));

    snprintf(buf, sizeof(buf), "AUDIO: SNDHDMI (ALSA)   KONTROLERY: %d (/DEV/INPUT/EVENT)", nfds);
    fb_text(fb, 84, 470, 2, buf, rgb(200, 225, 255));
    fb_text(fb, 84, 514, 2, "TRYB TIMEMACHINE: ZERO ZAPISU NA EMMC - ODSWIEZANIE CO 1 S", rgb(120, 255, 140));

    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
    fb_present(fb);
}

static const char *find_usb_slot(void) {
    static const char *cands[] = { "/tmp/mnt/usb0", "/tmp/mnt/usb1", "/tmp/mnt/usb2", "/run/media/usb", "/mnt", NULL };
    for (int i = 0; cands[i]; ++i) {
        DIR *d = opendir(cands[i]);
        if (d) {
            struct dirent *e;
            int non_empty = 0;
            while ((e = readdir(d)) != NULL) {
                if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
                    non_empty = 1;
                    break;
                }
            }
            closedir(d);
            if (non_empty) return cands[i];
        }
    }
    return NULL;
}

static void draw_usb_view(const FB *fb) {
    char buf[180];
    const char *slot = find_usb_slot();
    draw_header(fb, "ZASOBY USB I THEA1200 (READ-ONLY)");
    fb_bevel(fb, 48, 70, fb->w - 96, fb->h - 134, rgb(0, 51, 102));

    if (!slot) {
        fb_text(fb, 80, 120, 3, "NIE WYKRYTO ZAMONTOWANEGO USB", rgb(255, 160, 120));
        draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
        return;
    }

    struct statvfs vfs;
    if (statvfs(slot, &vfs) == 0) {
        unsigned long long tot_mb = ((unsigned long long)vfs.f_blocks * vfs.f_frsize) / (1024ULL * 1024ULL);
        unsigned long long free_mb = ((unsigned long long)vfs.f_bavail * vfs.f_frsize) / (1024ULL * 1024ULL);
        snprintf(buf, sizeof(buf), "USB: %s   WOLNE: %llu MB / %llu MB", slot, free_mb, tot_mb);
    } else {
        snprintf(buf, sizeof(buf), "USB: %s", slot);
    }
    fb_text(fb, 76, 98, 2, buf, rgb(255, 220, 80));

    fb_text(fb, 76, 134, 2, "PLIKI I KATALOGI NA USB:", rgb(180, 220, 255));
    DIR *d = opendir(slot);
    int y = 166;
    if (d) {
        struct dirent *e;
        int shown = 0;
        while ((e = readdir(d)) != NULL && shown < 10) {
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
            char full[384];
            struct stat st;
            snprintf(full, sizeof(full), "%s/%s", slot, e->d_name);
            if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
                snprintf(buf, sizeof(buf), "[DIR]  %.42s", e->d_name);
                fb_text(fb, 92, y, 2, buf, rgb(120, 255, 140));
            } else if (stat(full, &st) == 0) {
                if (st.st_size >= 1024 * 1024)
                    snprintf(buf, sizeof(buf), "[%4ldM] %.40s", (long)(st.st_size / (1024 * 1024)), e->d_name);
                else
                    snprintf(buf, sizeof(buf), "[%4ldK] %.40s", (long)(st.st_size / 1024), e->d_name);
                fb_text(fb, 92, y, 2, buf, rgb(255, 255, 255));
            }
            y += 24;
            shown++;
        }
        closedir(d);
    }

    y += 14;
    fb_text(fb, 76, y, 2, "AKTYWNE MONTOWANIA THEA1200 (NANDB/SD/SQUASHFS):", rgb(180, 220, 255));
    y += 28;
    FILE *mf = fopen("/proc/mounts", "r");
    if (mf) {
        char line[256];
        int shown = 0;
        while (fgets(line, sizeof(line), mf) && shown < 6 && y < fb->h - 86) {
            if (strstr(line, "/dev/nand") || strstr(line, "/dev/sd") || strstr(line, "squashfs")) {
                line[strcspn(line, "\r\n")] = '\0';
                if (strlen(line) > 74) line[74] = '\0';
                fb_text(fb, 92, y, 2, line, rgb(200, 225, 255));
                y += 22;
                shown++;
            }
        }
        fclose(mf);
    }

    draw_footer(fb, "ENTER/A/ESC/B: POWROT DO MENU");
    fb_present(fb);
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
        fprintf(stderr, "BLAD: ioctl fb0: %s\n", strerror(errno));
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

    int stride_px = (int)(finfo.line_length / 4);
    uint32_t *back = calloc((size_t)stride_px * (size_t)vinfo.yres, sizeof(uint32_t));
    if (!back) {
        fprintf(stderr, "BLAD: alokacja backbuffera\n");
        munmap(map, screensize);
        close(fbfd);
        return 1;
    }

    FB fb = {
        .px = back,
        .hw = (uint32_t *)map,
        .w = (int)vinfo.xres,
        .h = (int)vinfo.yres,
        .stride_px = stride_px
    };

    read_cpu_usage_pct(); /* pierwszy pomiar bazowy */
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
                /* Zrzut ekranu działa z dowolnego widoku */
                if (ev.code == KEY_SYSRQ || ev.code == KEY_F12 || ev.code == KEY_P ||
                    ev.code == BTN_TR || ev.code == BTN_TL) {
                    save_screenshot_bmp(&fb);
                    continue;
                }
                /* Przelacznik OSD z parametrami THEA1200 */
                if (ev.code == KEY_O || ev.code == KEY_TAB || ev.code == BTN_SELECT) {
                    g_osd_on = !g_osd_on;
                    if (g_osd_on) draw_osd_overlay(&fb);
                    else dirty = true;
                    continue;
                }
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
                        } else if (selected == 1) {
                            printf("THEA1200_ACTION=amiberry_gui\n");
                            fflush(stdout);
                            running = false;
                        } else {
                            mode = MENU_ITEMS[selected].target;
                            if (mode == VIEW_LAUNCHER) {
                                scan_all_launchables();
                                draw_launcher_view(&fb);
                            } else if (mode == VIEW_CPU_BENCH) draw_cpu_bench(&fb);
                            else if (mode == VIEW_RAM_BENCH) draw_ram_bench(&fb);
                            else if (mode == VIEW_USB_BENCH) draw_usb_bench(&fb);
                            else if (mode == VIEW_COLOR_TEST) draw_color_test(&fb);
                            else if (mode == VIEW_DIAG) draw_diag(&fb, nfds);
                            else if (mode == VIEW_USB) draw_usb_view(&fb);
                            dirty = false;
                        }
                    }
                } else if (mode == VIEW_LAUNCHER) {
                    if (ev.code == KEY_UP || ev.code == BTN_DPAD_UP || ev.code == KEY_W) {
                        if (g_entry_count > 0) g_entry_sel = (g_entry_sel + g_entry_count - 1) % g_entry_count;
                        draw_launcher_view(&fb);
                    } else if (ev.code == KEY_DOWN || ev.code == BTN_DPAD_DOWN || ev.code == KEY_S) {
                        if (g_entry_count > 0) g_entry_sel = (g_entry_sel + 1) % g_entry_count;
                        draw_launcher_view(&fb);
                    } else if (ev.code == KEY_ESC || ev.code == KEY_Q || ev.code == BTN_EAST) {
                        mode = VIEW_MENU;
                        dirty = true;
                    } else if (ev.code == KEY_ENTER || ev.code == KEY_SPACE ||
                               ev.code == BTN_SOUTH || ev.code == BTN_START) {
                        if (g_entry_count > 0) {
                            char msg[360];
                            snprintf(msg, sizeof(msg), "SELECTED_LAUNCH=%s", g_entries[g_entry_sel].path);
                            log_result(msg);
                            printf("THEA1200_LAUNCH=%s\n", g_entries[g_entry_sel].path);
                            fflush(stdout);
                            running = false;
                        } else {
                            mode = VIEW_MENU;
                            dirty = true;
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
            else if (mode == VIEW_LAUNCHER) draw_launcher_view(&fb);
            if (g_osd_on) draw_osd_overlay(&fb);
        }
        usleep(25000);
    }

    for (int i = 0; i < nfds; ++i) close(fds[i]);
    free(back);
    munmap(map, screensize);
    close(fbfd);
    return 0;
}
