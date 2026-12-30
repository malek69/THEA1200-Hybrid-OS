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
#include <unistd.h>

/* ============================================================================
 * THEA1200 Hybrid OS - Natywny graficzny launcher na /dev/fb0 (aarch64 static)
 * ============================================================================
 * - ZERO zależności zewnętrznych (bez SDL2, bez X11, bez Waylanda, bez Pandory!)
 * - Bezpośredni render 32bpp BGRA/ARGB na /dev/fb0 (1280x720)
 * - Bezpośredni odczyt klawiatury i pada z /dev/input/event*
 * - 100% TimeMachine: zero zapisów na eMMC
 */

#define MENU_COUNT 5
#define MAX_INPUT_FDS 16

typedef struct {
    const char *label;
    const char *desc;
    const char *action;
} MenuItem;

static const MenuItem MENU_ITEMS[MENU_COUNT] = {
    { "GRY I APLIKACJE",       "Skanuje paczki .app / .sqxz / .hdf z USB",        "apps" },
    { "NARZEDZIA LINUKSOWE",   "sysinfo, free/ps, df, lsusb, ip, dmesg, sh",      "tools" },
    { "PROFIL CPU",            "Bezpieczne 1488 MHz (domyslnie) lub test 1800",   "cpu" },
    { "DIAGNOSTYKA SPRZETU",   "Podglad RAM, temperatur CPU/GPU i SquashFS",      "diag" },
    { "WYJSCIE (TIMEMACHINE)", "Czysty powrot bez zapisu na pamiec eMMC",         "exit" },
};

static const unsigned char *glyph5x7(char c) {
    static const unsigned char space[7] = {0,0,0,0,0,0,0};
    static const unsigned char dash[7]  = {0,0,0,31,0,0,0};
    static const unsigned char colon[7] = {0,4,0,0,0,4,0};
    static const unsigned char slash[7] = {1,2,2,4,8,8,16};
    static const unsigned char dot[7]   = {0,0,0,0,0,0,4};
    static const unsigned char lparen[7]= {2,4,8,8,8,4,2};
    static const unsigned char rparen[7]= {8,4,2,2,2,4,8};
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

static void fb_bevel(const FB *fb, int x, int y, int w, int h, bool active) {
    uint32_t fill = active ? rgb(255, 136, 0) : rgb(0, 68, 136);
    fb_rect(fb, x, y, w, h, fill);
    fb_rect(fb, x, y, w, 2, rgb(255, 255, 255));
    fb_rect(fb, x, y, 2, h, rgb(255, 255, 255));
    fb_rect(fb, x, y + h - 2, w, 2, rgb(0, 0, 0));
    fb_rect(fb, x + w - 2, y, 2, h, rgb(0, 0, 0));
}

static void read_first_line(const char *path, char *buf, size_t len, const char *fallback) {
    FILE *f = fopen(path, "r");
    if (!f) { snprintf(buf, len, "%s", fallback); return; }
    if (!fgets(buf, (int)len, f)) snprintf(buf, len, "%s", fallback);
    fclose(f);
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
}

static void get_status(char *out, size_t len) {
    char freq_s[32], temp_s[32];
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
    snprintf(out, len, "RAM %ld/%ld MB  CPU %ld MHZ  TEMP %ld C", ram_free, ram_tot, mhz, temp_c);
}

static void draw_screen(const FB *fb, int selected, const char *status) {
    fb_rect(fb, 0, 0, fb->w, fb->h, rgb(0, 85, 170));
    fb_rect(fb, 0, 0, fb->w, 44, rgb(255, 255, 255));
    fb_text(fb, 20, 12, 3, "THEA1200 HYBRID OS WORKBENCH FB", rgb(0, 0, 0));
    fb_text(fb, 760, 15, 2, status, rgb(0, 85, 170));

    fb_text(fb, 60, 80, 3, "NATYWNY TRYB AARCH64 (BEZ PANDORY)", rgb(255, 255, 255));
    fb_text(fb, 60, 116, 2, "ZERO ZALEZNOSCI - TIMEMACHINE - DOMYSLNIE 1488 MHZ", rgb(180, 220, 255));

    for (int i = 0; i < MENU_COUNT; ++i) {
        bool active = (i == selected);
        int bx = 60, by = 170 + i * 88, bw = fb->w - 120, bh = 72;
        fb_bevel(fb, bx, by, bw, bh, active);
        fb_text(fb, bx + 28, by + 14, 3, MENU_ITEMS[i].label,
                active ? rgb(0, 0, 0) : rgb(255, 255, 255));
        fb_text(fb, bx + 28, by + 44, 2, MENU_ITEMS[i].desc,
                active ? rgb(30, 30, 30) : rgb(200, 225, 255));
    }

    fb_rect(fb, 0, fb->h - 42, fb->w, 42, rgb(0, 0, 0));
    fb_text(fb, 24, fb->h - 28, 2, "GORA/DOL: WYBOR   ENTER/A: URUCHOM   ESC/B: WYJSCIE", rgb(255, 255, 255));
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
    char status[160];
    get_status(status, sizeof(status));
    draw_screen(&fb, selected, status);

    bool running = true;
    int ticks = 0;
    while (running) {
        bool dirty = false;
        for (int i = 0; i < nfds; ++i) {
            struct input_event ev;
            while (read(fds[i], &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                if (ev.type == EV_KEY && ev.value == 1) {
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
                        if (strcmp(MENU_ITEMS[selected].action, "exit") != 0) {
                            printf("THEA1200_ACTION=%s\n", MENU_ITEMS[selected].action);
                            fflush(stdout);
                        }
                        running = false;
                    }
                }
            }
        }
        if (++ticks >= 40) {
            get_status(status, sizeof(status));
            dirty = true;
            ticks = 0;
        }
        if (dirty) draw_screen(&fb, selected, status);
        usleep(25000);
    }

    for (int i = 0; i < nfds; ++i) close(fds[i]);
    munmap(map, screensize);
    close(fbfd);
    return 0;
}
