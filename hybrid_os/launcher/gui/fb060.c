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

/* Emulator tylko kopiuje klatke; skalowanie do 1280x720 robia NW watki na wolnych rdzeniach.
 * Gdy jeszcze nie skonczyly, klatka jest pomijana zamiast wstrzymywac emulacje. */
#define NW 2
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t go = PTHREAD_COND_INITIALIZER;
static uint32_t *src;
static size_t src_cap;
static int sw, sh, ow, oh, ox, oy, busy, workers;
static unsigned gen;
static int xmap[4096];

static void scale_band(int y0, int y1) {
    static __thread uint32_t line[4096];
    int prev = -1;
    for (int y = y0; y < y1; y++) {
        int sy = (int)((long long)y * sh / oh);
        if (sy != prev) {
            const uint32_t *r = src + (size_t)sy * sw;
            for (int x = 0; x < ow; x++) {
                uint32_t p = r[xmap[x]] | 0xff000000u; /* warstwa fb ma kanal alfa */
                if (swap_rb) p = (p & 0xff00ff00u) | ((p >> 16) & 0xff) | ((p & 0xff) << 16);
                line[x] = p;
            }
            prev = sy;
        }
        memcpy(fb + (size_t)(oy + y) * stride + ox, line, (size_t)ow * 4);
    }
}

static void *worker(void *arg) {
    int id = (int)(intptr_t)arg;
    unsigned seen = 0;
    pthread_mutex_lock(&mx);
    for (;;) {
        while (gen == seen) pthread_cond_wait(&go, &mx);
        seen = gen;
        pthread_mutex_unlock(&mx);
        scale_band(oh * id / NW, oh * (id + 1) / NW);
        pthread_mutex_lock(&mx);
        busy--;
    }
    return NULL;
}

static unsigned long long now_us(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long long)t.tv_sec * 1000000ull + (unsigned long long)t.tv_nsec / 1000;
}

static void blit(Surf *s) {
    static void *(*convert)(void *, uint32_t);
    static void (*destroy)(void *);
    static unsigned shown, dropped;
    static unsigned long long t0, copy_us;
    fb_open();
    if (!fb || !s || !s->pixels || s->w <= 0 || s->h <= 0 || fw > 4096) return;
    if (!workers) {
        for (int i = 0; i < NW; i++) {
            pthread_t t;
            if (pthread_create(&t, NULL, worker, (void *)(intptr_t)i)) { fprintf(stderr, "[fb060] brak watku\n"); return; }
            pthread_detach(t);
        }
        workers = NW;
    }
    pthread_mutex_lock(&mx);
    int free_now = !busy;
    pthread_mutex_unlock(&mx);
    unsigned long long a = now_us();
    if (!t0) t0 = a;
    if (!free_now) dropped++;
    else {
        Surf *c = NULL;
        if (s->format != ARGB8888 && s->format != XRGB8888) {
            if (!convert) convert = dlsym(RTLD_DEFAULT, "SDL_ConvertSurface");
            if (!destroy) destroy = dlsym(RTLD_DEFAULT, "SDL_DestroySurface");
            if (!convert || !(c = convert(s, ARGB8888))) return;
            s = c;
        }
        size_t need = (size_t)s->w * s->h * 4;
        if (need > src_cap) {
            uint32_t *n = realloc(src, need);
            if (!n) { if (c) destroy(c); return; }
            src = n; src_cap = need;
        }
        if (s->w != sw || s->h != sh) { /* zachowaj proporcje */
            sw = s->w; sh = s->h;
            oh = fh; ow = sw * fh / sh;
            if (ow > fw) { ow = fw; oh = sh * fw / sw; }
            ox = (fw - ow) / 2; oy = (fh - oh) / 2;
            for (int x = 0; x < ow; x++) xmap[x] = (int)((long long)x * sw / ow);
            memset(fb, 0, (size_t)stride * fh * 4);
            fprintf(stderr, "[fb060] obraz %dx%d -> %dx%d\n", sw, sh, ow, oh);
        }
        for (int y = 0; y < sh; y++)
            memcpy(src + (size_t)y * sw, (const char *)s->pixels + (size_t)y * s->pitch, (size_t)sw * 4);
        if (c) destroy(c);
        pthread_mutex_lock(&mx);
        busy = NW; gen++;
        pthread_cond_broadcast(&go);
        pthread_mutex_unlock(&mx);
        shown++;
        copy_us += now_us() - a;
    }
    if (a - t0 >= 10000000ull) {
        fprintf(stderr, "[fb060] na ekranie %u kl/s, pominiete %u kl/s, kopia %llu us\n",
                shown / 10, dropped / 10, shown ? copy_us / shown : 0);
        shown = dropped = 0; copy_us = 0; t0 = a;
    }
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

/* Wyjscie: maly przycisk pada (b6..b12; THEGamepad: back=b6, start=b7) przez 1 s,
 * albo L+R (b4+b5) przez 2 s, albo F10/F12 na klawiaturze. Nacisniecia trafiaja do logu. */
static void *watch(void *arg) {
    (void)arg;
    struct pollfd p[16]; int n = 0;
    for (int i = 0; i < 16; i++) {
        char path[32]; snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) { p[n].fd = fd; p[n].events = POLLIN; n++; }
    }
    fprintf(stderr, "[fb060] wejscia: %d (wyjscie: maly przycisk 1 s, L+R 2 s, F10)\n", n);
    unsigned small = 0, lr = 0; int logged = 0;
    unsigned long long small_at = 0, lr_at = 0;
    for (;;) {
        poll(p, n, 100);
        for (int i = 0; i < n; i++) {
            struct input_event e;
            while (read(p[i].fd, &e, sizeof e) == sizeof e) {
                if (e.type != EV_KEY || e.value == 2) continue;
                if (e.value && logged < 60) { fprintf(stderr, "[fb060] przycisk %d\n", e.code); logged++; }
                int b = e.code - BTN_JOYSTICK;
                unsigned bit = 0;
                if (b >= 6 && b <= 12) bit = 1u << b;
                else if (e.code >= BTN_SELECT && e.code <= BTN_MODE) bit = 1u << 13;
                if (bit) small = e.value ? small | bit : small & ~bit;
                if (b == 4 || b == 5) lr = e.value ? lr | (1u << (b - 4)) : lr & ~(1u << (b - 4));
                if ((e.code == KEY_F10 || e.code == KEY_F12) && e.value) { fprintf(stderr, "[fb060] wyjscie klawiszem\n"); _exit(0); }
            }
            if (p[i].revents & (POLLERR | POLLHUP)) p[i].fd = -1;
        }
        unsigned long long t = now_us();
        if (!small) small_at = 0; else if (!small_at) small_at = t;
        if (lr != 3) lr_at = 0; else if (!lr_at) lr_at = t;
        if ((small_at && t - small_at >= 1000000ull) || (lr_at && t - lr_at >= 2000000ull)) {
            fprintf(stderr, "[fb060] wyjscie padem\n"); _exit(0);
        }
    }
    return NULL;
}

__attribute__((constructor)) static void start_watch(void) {
    pthread_t t;
    if (!pthread_create(&t, NULL, watch, NULL)) pthread_detach(t);
}
