/* libthea_fb060.so - obraz Amiberry 8 (SDL3 dummy) na /dev/fb0 THEA1200 + wyjscie padem.
 * Na bazie hybrid_os/build/thea_sdl3_fb_present.c. Bez naglowkow SDL. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

typedef struct { uint32_t flags; uint32_t format; int w, h, pitch; void *pixels; } Surf; /* poczatek SDL_Surface z SDL3 */
#define ARGB8888 0x16362004u
#define XRGB8888 0x16161804u

static uint32_t *fb;
static int fw, fh, stride, swap_rb, tried;

static void fb_open(void) {
    if (tried) return;
    tried = 1;
    const char *test = getenv("THEA_FB_TEST");
    int fd = open(test ? test : "/dev/fb0", O_RDWR);
    if (fd < 0) { fprintf(stderr, "[fb060] brak /dev/fb0\n"); return; }
    size_t len;
    if (test) { fw = 1280; fh = 720; stride = 1280; len = (size_t)fw * fh * 4; }
    else {
        struct fb_fix_screeninfo f; struct fb_var_screeninfo v;
        if (ioctl(fd, FBIOGET_VSCREENINFO, &v) || v.bits_per_pixel != 32) { fprintf(stderr, "[fb060] zly tryb fb0\n"); return; }
        v.xoffset = v.yoffset = 0;
        ioctl(fd, FBIOPAN_DISPLAY, &v);
        if (ioctl(fd, FBIOGET_FSCREENINFO, &f)) return;
        fw = v.xres; fh = v.yres; stride = f.line_length / 4; len = f.smem_len; swap_rb = v.red.offset == 0;
        fprintf(stderr, "[fb060] fb0 %dx%d virt %dx%d r=%u b=%u a=%u\n", fw, fh, v.xres_virtual, v.yres_virtual,
                v.red.offset, v.blue.offset, v.transp.length);
    }
    void *m = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (m == MAP_FAILED) { fprintf(stderr, "[fb060] mmap nieudany\n"); return; }
    fb = m;
    memset(fb, 0, len);
}

static void blit(Surf *s) {
    static void *(*convert)(void *, uint32_t);
    static void (*destroy)(void *);
    static int xmap[4096], last_sw, last_sh, ow, oh, ox, oy;
    static unsigned frames, total;
    static time_t t0;
    fb_open();
    if (!fb || !s || !s->pixels || s->w <= 0 || s->h <= 0 || fw > 4096) return;
    Surf *c = NULL;
    if (s->format != ARGB8888 && s->format != XRGB8888) {
        if (!convert) convert = dlsym(RTLD_DEFAULT, "SDL_ConvertSurface");
        if (!destroy) destroy = dlsym(RTLD_DEFAULT, "SDL_DestroySurface");
        if (!convert || !(c = convert(s, ARGB8888))) return;
        s = c;
    }
    if (s->w != last_sw || s->h != last_sh) { /* zachowaj proporcje */
        last_sw = s->w; last_sh = s->h;
        oh = fh; ow = s->w * fh / s->h;
        if (ow > fw) { ow = fw; oh = s->h * fw / s->w; }
        ox = (fw - ow) / 2; oy = (fh - oh) / 2;
        for (int x = 0; x < ow; x++) xmap[x] = (int)((long long)x * s->w / ow);
        memset(fb, 0, (size_t)stride * fh * 4);
        fprintf(stderr, "[fb060] obraz %dx%d -> %dx%d\n", s->w, s->h, ow, oh);
    }
    static uint32_t line[4096];
    int prev = -1;
    for (int y = 0; y < oh; y++) {
        int sy = (int)((long long)y * s->h / oh);
        if (sy != prev) {
            const uint32_t *r = (const uint32_t *)((const char *)s->pixels + (size_t)sy * s->pitch);
            for (int x = 0; x < ow; x++) {
                uint32_t p = r[xmap[x]] | 0xff000000u; /* warstwa fb ma kanal alfa */
                if (swap_rb) p = (p & 0xff00ff00u) | ((p >> 16) & 0xff) | ((p & 0xff) << 16);
                line[x] = p;
            }
            prev = sy;
        }
        memcpy(fb + (size_t)(oy + y) * stride + ox, line, (size_t)ow * 4);
    }
    if (c) destroy(c);
    frames++; total++;
    time_t now = time(NULL);
    if (!t0) t0 = now;
    if (now - t0 >= 10) { fprintf(stderr, "[fb060] %u klatek/s (razem %u)\n", frames / (unsigned)(now - t0), total); frames = 0; t0 = now; }
}

bool SDL_RenderPresent(void *ren) {
    static bool (*present)(void *);
    static Surf *(*read_px)(void *, const void *);
    static void (*destroy)(void *);
    if (!present) present = dlsym(RTLD_NEXT, "SDL_RenderPresent");
    if (!read_px) read_px = dlsym(RTLD_DEFAULT, "SDL_RenderReadPixels");
    if (!destroy) destroy = dlsym(RTLD_DEFAULT, "SDL_DestroySurface");
    if (ren && read_px) {
        Surf *s = read_px(ren, NULL);
        if (s) { blit(s); destroy(s); }
    }
    return present ? present(ren) : false;
}

bool SDL_UpdateWindowSurface(void *win) {
    static bool (*update)(void *);
    static Surf *(*get)(void *);
    if (!update) update = dlsym(RTLD_NEXT, "SDL_UpdateWindowSurface");
    if (!get) get = dlsym(RTLD_DEFAULT, "SDL_GetWindowSurface");
    if (win && get) blit(get(win));
    return update ? update(win) : false;
}

/* Wyjscie: SELECT+START przez 1 s na padzie albo F12 */
static void *watch(void *arg) {
    (void)arg;
    struct pollfd p[16]; int n = 0;
    for (int i = 0; i < 16; i++) {
        char path[32]; snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) { p[n].fd = fd; p[n].events = POLLIN; n++; }
    }
    fprintf(stderr, "[fb060] wejscia: %d (wyjscie: SELECT+START 1 s lub F12)\n", n);
    int sel = 0, start = 0; time_t since = 0;
    for (;;) {
        poll(p, n, 250);
        for (int i = 0; i < n; i++) {
            struct input_event e;
            while (read(p[i].fd, &e, sizeof e) == sizeof e) {
                if (e.type != EV_KEY) continue;
                if (e.code == BTN_JOYSTICK + 8 || e.code == BTN_SELECT) sel = e.value != 0;
                if (e.code == BTN_JOYSTICK + 9 || e.code == BTN_START) start = e.value != 0;
                if (e.code == KEY_F12 && e.value) { fprintf(stderr, "[fb060] wyjscie F12\n"); _exit(0); }
            }
            if (p[i].revents & (POLLERR | POLLHUP)) p[i].fd = -1;
        }
        if (sel && start) {
            struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
            if (!since) since = ts.tv_sec + 1;
            else if (ts.tv_sec >= since) { fprintf(stderr, "[fb060] wyjscie padem\n"); _exit(0); }
        } else since = 0;
    }
    return NULL;
}

__attribute__((constructor)) static void start_watch(void) {
    pthread_t t;
    if (!pthread_create(&t, NULL, watch, NULL)) pthread_detach(t);
}
