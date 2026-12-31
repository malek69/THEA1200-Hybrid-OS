#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

/* ============================================================================
 * thea_osd_daemon - Globalna nakladka OSD (jak w jailbreakach) na /dev/fb0
 * ============================================================================
 * Przelacznik: klawisz O, Tab lub przycisk Select (BTN_SELECT) na padzie.
 * Dziala w tle podczas gier/dem w Amiberry oraz w Workbench 3.0.
 * Zero zmian na eMMC. Zabijany czysto przy wyjsciu z Hybrid OS.
 */

static volatile sig_atomic_t g_stop = 0;
static void on_sig(int s) { (void)s; g_stop = 1; }

static uint32_t rgb(int r, int g, int b) {
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static const unsigned char *glyph5x7(char c) {
    static const unsigned char space[7]={0}, dash[7]={0,0,0,31,0,0,0}, colon[7]={0,4,0,0,0,4,0},
        slash[7]={1,2,2,4,8,8,16}, dot[7]={0,0,0,0,0,0,4}, lp[7]={2,4,8,8,8,4,2}, rp[7]={8,4,2,2,2,4,8},
        pct[7]={25,25,2,4,8,19,19}, lbr[7]={14,8,8,8,8,8,14}, rbr[7]={14,2,2,2,2,2,14};
    static const unsigned char dig[10][7]={
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},
        {31,16,30,1,1,17,14},{14,16,30,17,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}
    };
    static const unsigned char alp[26][7]={
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
        {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,16,16,23,17,17,14},{17,17,17,31,17,17,17},
        {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
        {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{14,17,16,14,1,17,14},{31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
    };
    unsigned char u = (unsigned char)toupper((unsigned char)c);
    if (u >= '0' && u <= '9') return dig[u - '0'];
    if (u >= 'A' && u <= 'Z') return alp[u - 'A'];
    if (u == '-') return dash; if (u == ':') return colon; if (u == '/') return slash;
    if (u == '.') return dot; if (u == '(') return lp; if (u == ')') return rp;
    if (u == '%') return pct; if (u == '[') return lbr; if (u == ']') return rbr;
    return space;
}

static void rect(uint32_t *fb, int w, int h, int stride, int x, int y, int rw, int rh, uint32_t col) {
    if (x < 0) { rw += x; x = 0; }
    if (y < 0) { rh += y; y = 0; }
    if (x + rw > w) rw = w - x;
    if (y + rh > h) rh = h - y;
    for (int yy = 0; yy < rh; ++yy) {
        uint32_t *row = fb + (y + yy) * stride + x;
        for (int xx = 0; xx < rw; ++xx) row[xx] = col;
    }
}

static void text2(uint32_t *fb, int w, int h, int stride, int x, int y, const char *s, uint32_t col) {
    for (; *s; ++s, x += 12) {
        const unsigned char *g = glyph5x7(*s);
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (g[r] & (1 << (4 - c))) rect(fb, w, h, stride, x + c * 2, y + r * 2, 2, 2, col);
            }
        }
    }
}

static long read_num(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    long v = 0;
    if (fscanf(f, "%ld", &v) != 1) v = 0;
    fclose(f);
    return v;
}

static int read_cpu_pct(void) {
    static unsigned long long p_tot = 0, p_idle = 0;
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return 0;
    unsigned long long u=0,n=0,s=0,id=0,io=0,irq=0,si=0,st=0;
    if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &u,&n,&s,&id,&io,&irq,&si,&st) < 4) {
        fclose(f); return 0;
    }
    fclose(f);
    unsigned long long idle = id + io, tot = u+n+s+id+io+irq+si+st;
    unsigned long long dt = tot - p_tot, di = idle - p_idle;
    p_tot = tot; p_idle = idle;
    if (dt == 0) return 0;
    return (int)((dt - di) * 100ULL / dt);
}

static void read_mem_mb(long *tot, long *used) {
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) { *tot = *used = 0; return; }
    char k[64]; long v=0, mt=0, mf=0, bu=0, ca=0;
    while (fscanf(f, "%63s %ld %*s", k, &v) == 2) {
        if (!strcmp(k, "MemTotal:")) mt = v;
        else if (!strcmp(k, "MemFree:")) mf = v;
        else if (!strcmp(k, "Buffers:")) bu = v;
        else if (!strcmp(k, "Cached:")) ca = v;
    }
    fclose(f);
    *tot = mt / 1024;
    *used = (mt - mf - bu - ca) / 1024;
    if (*used < 0) *used = 0;
}

int main(void) {
    signal(SIGTERM, on_sig);
    signal(SIGINT, on_sig);

    int fbfd = open("/dev/fb0", O_RDWR);
    if (fbfd < 0) return 1;
    struct fb_fix_screeninfo fi;
    struct fb_var_screeninfo vi;
    if (ioctl(fbfd, FBIOGET_FSCREENINFO, &fi) < 0 || ioctl(fbfd, FBIOGET_VSCREENINFO, &vi) < 0 || vi.bits_per_pixel != 32) {
        close(fbfd);
        return 1;
    }
    uint32_t *fb = mmap(NULL, fi.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
    if (fb == MAP_FAILED) { close(fbfd); return 1; }
    int w = (int)vi.xres, h = (int)vi.yres, stride = (int)(fi.line_length / 4);

    int fds[16], nfds = 0;
    DIR *d = opendir("/dev/input");
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) && nfds < 16) {
            if (strncmp(e->d_name, "event", 5) != 0) continue;
            char p[64];
            snprintf(p, sizeof(p), "/dev/input/%s", e->d_name);
            int fd = open(p, O_RDONLY | O_NONBLOCK);
            if (fd >= 0) fds[nfds++] = fd;
        }
        closedir(d);
    }

    bool on = false;
    int cpu = 0, freq_mhz = 0;
    long t0 = 0, t1 = 0, mt = 0, mu = 0;
    int tick = 0;

    while (!g_stop) {
        for (int i = 0; i < nfds; ++i) {
            struct input_event ev;
            while (read(fds[i], &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                if (ev.type == EV_KEY && ev.value == 1) {
                    if (ev.code == BTN_SELECT || ev.code == KEY_F10 || ev.code == KEY_INSERT) {
                        on = !on;
                        tick = 10;
                    }
                }
            }
        }
        if (on) {
            if (++tick >= 10) {
                cpu = read_cpu_pct();
                freq_mhz = (int)(read_num("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq") / 1000);
                t0 = read_num("/sys/class/thermal/thermal_zone0/temp"); if (t0 > 1000) t0 /= 1000;
                t1 = read_num("/sys/class/thermal/thermal_zone1/temp"); if (t1 > 1000) t1 /= 1000;
                read_mem_mb(&mt, &mu);
                tick = 0;
            }
            int ox = w - 332, oy = 12, ow = 320, oh = 94;
            rect(fb, w, h, stride, ox, oy, ow, oh, rgb(12, 18, 32));
            rect(fb, w, h, stride, ox, oy, ow, 2, rgb(255, 136, 0));
            rect(fb, w, h, stride, ox, oy + oh - 2, ow, 2, rgb(255, 136, 0));
            char b[64];
            snprintf(b, sizeof(b), "CPU:%3d%% %dMHZ", cpu, freq_mhz);
            text2(fb, w, h, stride, ox + 10, oy + 12, b, rgb(255, 255, 255));
            uint32_t tc = (t0 >= 75) ? rgb(255,80,80) : (t0 >= 65) ? rgb(255,220,80) : rgb(100,255,140);
            snprintf(b, sizeof(b), "TMP:%ldC GPU:%ldC", t0, t1);
            text2(fb, w, h, stride, ox + 10, oy + 38, b, tc);
            snprintf(b, sizeof(b), "RAM:%ld/%ldMB", mu, mt);
            text2(fb, w, h, stride, ox + 10, oy + 64, b, rgb(160, 220, 255));
        }
        usleep(100000);
    }

    for (int i = 0; i < nfds; ++i) close(fds[i]);
    munmap(fb, fi.smem_len);
    close(fbfd);
    return 0;
}
