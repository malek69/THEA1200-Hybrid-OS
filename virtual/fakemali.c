/* fakemali.c - atrapa ekranu Mali (fbdev) dla wirtualnej THEA1200.
 * Okno fbdev -> pbuffer Mesa; kazda klatka trafia do $THEA_FB (BGRA/RGBA, gora-dol). MIT. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef void *D, *S, *C; typedef int I; typedef unsigned U;
static int W = 1280, H = 720; static unsigned long frames;
static void *real(const char *n) {
    static void *egl, *gl; void *p;
    if (!egl) egl = dlopen("/opt/virt/lib/libEGL.so.1", RTLD_NOW);
    if (!gl) gl = dlopen("/opt/virt/lib/libGLESv2.so.2", RTLD_NOW);
    p = dlsym(n[0] == 'e' ? egl : gl, n);
    if (!p) { fprintf(stderr, "fakemali: brak %s\n", n); exit(3); }
    return p;
}
I eglChooseConfig(D d, const I *a, C *cfg, I size, I *num) {
    I (*f)(D, const I *, C *, I, I *) = real("eglChooseConfig");
    I b[64], i = 0, seen = 0;
    for (; a && a[i] != 0x3038 && i < 60; i += 2) {
        b[i] = a[i]; b[i + 1] = a[i + 1];
        if (a[i] == 0x3033) { b[i + 1] = 1; seen = 1; } /* SURFACE_TYPE = PBUFFER */
    }
    if (!seen) { b[i++] = 0x3033; b[i++] = 1; }
    b[i] = 0x3038;
    return f(d, b, cfg, size, num);
}
S eglCreateWindowSurface(D d, C cfg, void *win, const I *attr) {
    S (*f)(D, C, const I *) = real("eglCreatePbufferSurface");
    unsigned short *fb = win; (void)attr;
    if (fb && fb[0] >= 320 && fb[0] <= 1920 && fb[1] >= 200 && fb[1] <= 1200) { W = fb[0]; H = fb[1]; }
    I a[] = { 0x3057, W, 0x3056, H, 0x3038 };
    fprintf(stderr, "fakemali: okno %dx%d\n", W, H);
    return f(d, cfg, a);
}
I eglSwapBuffers(D d, S s) {
    (void)d; (void)s;
    const char *out = getenv("THEA_FB");
    frames++;
    if (frames % 200 == 0) fprintf(stderr, "fakemali: klatka %lu\n", frames);
    if (out && (frames <= 3 || frames % 25 == 0)) {
        void (*rp)(I, I, I, I, U, U, void *) = real("glReadPixels");
        unsigned char *buf = malloc((size_t)W * H * 4);
        if (buf) {
            rp(0, 0, W, H, 0x1908, 0x1401, buf);
            FILE *o = fopen(out, "wb");
            if (o) { for (int y = H - 1; y >= 0; y--) fwrite(buf + (size_t)y * W * 4, 4, W, o); fclose(o); }
            free(buf);
        }
    }
    return 1;
}
void glViewport(I x, I y, I w, I h) {
    static int n; void (*f)(I, I, I, I) = real("glViewport");
    if (n++ < 4) fprintf(stderr, "fakemali: viewport %d,%d %dx%d\n", x, y, w, h);
    f(x, y, w, h);
}

/* --- /dev/disp (Allwinner display engine): program pyta o rozmiar ekranu --- */
#include <fcntl.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/syscall.h>
static int disp_fd = -1;
static int my_open(const char *p, int flags, mode_t m) {
    if (p && !strcmp(p, "/dev/disp")) {
        disp_fd = syscall(SYS_openat, AT_FDCWD, "/dev/null", O_RDWR, 0);
        fprintf(stderr, "fakemali: /dev/disp otwarte (atrapa)\n");
        return disp_fd;
    }
    return syscall(SYS_openat, AT_FDCWD, p, flags, m);
}
#define OPEN(name, extra) int name(const char *p, int flags, ...) { \
    va_list ap; va_start(ap, flags); mode_t m = va_arg(ap, int); va_end(ap); return my_open(p, flags | extra, m); }
OPEN(open, 0)
OPEN(open64, 0)
/* Interpreter wywolan sunxi disp2 (H6). arg = {ekran, wskaznik, liczba, 0}.
 * Czytamy/piszemy tylko pierwsze 6 slow struktur - ich uklad jest pewny. */
static unsigned dev_cfg[6] = { 4 /* HDMI */, 5 /* 720p60 */, 0, 0, 4, 0x101 /* BT709 */ };
static unsigned layer_cfg[6] = { 0, 0, 0, 0, 1280, 720 };
static const char *tv_mode(unsigned m) {
    switch (m) { case 2: return "480p"; case 3: return "576p"; case 4: return "720p50"; case 5: return "720p60";
                 case 9: return "1080p50"; case 10: return "1080p60"; default: return "inny"; }
}
static int disp_ioctl(unsigned long req, unsigned long *a) {
    unsigned *p;
    if (req == 0x07) return W;
    if (req == 0x08) return H;
    if (req == 0x09) return 4;
    if (!a) return 0;
    p = (unsigned *)a[1];
    { static int n; if (n++ < 12) fprintf(stderr, "disp: ioctl 0x%lx\n", req); }
    switch (req) {
    case 0x0c: fprintf(stderr, "disp: wygaszanie ekranu %s\n", a[1] ? "WL" : "WYL"); break;
    case 0x14: if (p) { memcpy(dev_cfg, p, sizeof dev_cfg);
                   fprintf(stderr, "disp: ustaw wyjscie: typ %u, tryb %u (%s), format %u\n", p[0], p[1], tv_mode(p[1]), p[2]); } break;
    case 0x15: if (p) memcpy(p, dev_cfg, sizeof dev_cfg); break;
    case 0x47: if (p) { memcpy(layer_cfg, p, sizeof layer_cfg);
                   fprintf(stderr, "disp: warstwa: okno %d,%d %ux%u\n", (int)p[2], (int)p[3], p[4], p[5]); } break;
    case 0x48: if (p) memcpy(p, layer_cfg, sizeof layer_cfg); break;
    default: fprintf(stderr, "disp: nieznane wywolanie 0x%lx\n", req);
    }
    return 0;
}
int ioctl(int fd, unsigned long req, ...) {
    va_list ap; va_start(ap, req); void *arg = va_arg(ap, void *); va_end(ap);
    if (fd >= 0 && fd == disp_fd) return disp_ioctl(req, arg);
    return syscall(SYS_ioctl, fd, req, arg);
}
int __ioctl_time64(int fd, unsigned long req, ...) {
    va_list ap; va_start(ap, req); void *arg = va_arg(ap, void *); va_end(ap);
    return ioctl(fd, req, arg);
}
