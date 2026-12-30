#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

/* ============================================================================
 * libthea_fb_present.so (64-bit aarch64 LD_PRELOAD shim)
 * ============================================================================
 * Przechwytuje klatki z SDL_VIDEODRIVER=dummy (SDL_RenderPresent i
 * SDL_UpdateWindowSurface) i kopiuje je prosto na /dev/fb0 (1280x720@32bpp).
 * Dzięki temu 64-bitowy Amiberry-Lite 5.9.7 (Cortex-A53 -O3 + LTO) ma pełny
 * obraz na THEA1200 bez Waylanda, X11, DRM i bez 32-bitowego armhf!
 */

static int g_fbfd = -1;
static uint32_t *g_fb = NULL;
static size_t g_fb_len = 0;
static int g_fb_w = 0, g_fb_h = 0, g_fb_stride = 0;
static uint32_t *g_tmp = NULL;
static int g_tmp_w = 0, g_tmp_h = 0;
static int g_inited = 0;

static void (*real_RenderPresent)(SDL_Renderer *) = NULL;
static int (*real_UpdateWindowSurface)(SDL_Window *) = NULL;

static void init_fb_once(void) {
    if (g_inited) return;
    g_inited = 1;
    g_fbfd = open("/dev/fb0", O_RDWR);
    if (g_fbfd < 0) return;
    struct fb_fix_screeninfo fi;
    struct fb_var_screeninfo vi;
    if (ioctl(g_fbfd, FBIOGET_FSCREENINFO, &fi) < 0 ||
        ioctl(g_fbfd, FBIOGET_VSCREENINFO, &vi) < 0 ||
        vi.bits_per_pixel != 32) {
        close(g_fbfd);
        g_fbfd = -1;
        return;
    }
    g_fb_len = (size_t)fi.smem_len;
    void *m = mmap(NULL, g_fb_len, PROT_READ | PROT_WRITE, MAP_SHARED, g_fbfd, 0);
    if (m == MAP_FAILED) {
        close(g_fbfd);
        g_fbfd = -1;
        return;
    }
    g_fb = (uint32_t *)m;
    g_fb_w = (int)vi.xres;
    g_fb_h = (int)vi.yres;
    g_fb_stride = (int)(fi.line_length / 4u);
    fprintf(stderr, "[thea_fb_present] /dev/fb0 OK: %dx%d stride=%d\n", g_fb_w, g_fb_h, g_fb_stride);
}

static void blit_argb_to_fb(const uint32_t *src, int sw, int sh, int spitch_px) {
    if (!g_fb || !src || sw <= 0 || sh <= 0) return;
    int dw = (sw < g_fb_w) ? sw : g_fb_w;
    int dh = (sh < g_fb_h) ? sh : g_fb_h;
    int ox = (g_fb_w - dw) / 2;
    int oy = (g_fb_h - dh) / 2;
    for (int y = 0; y < dh; ++y) {
        memcpy(g_fb + (oy + y) * g_fb_stride + ox,
               src + y * spitch_px,
               (size_t)dw * 4u);
    }
}

void SDL_RenderPresent(SDL_Renderer *renderer) {
    if (!real_RenderPresent)
        real_RenderPresent = dlsym(RTLD_NEXT, "SDL_RenderPresent");
    init_fb_once();
    if (g_fb && renderer) {
        int rw = 0, rh = 0;
        if (SDL_GetRendererOutputSize(renderer, &rw, &rh) == 0 && rw > 0 && rh > 0) {
            if (rw != g_tmp_w || rh != g_tmp_h || !g_tmp) {
                free(g_tmp);
                g_tmp = malloc((size_t)rw * (size_t)rh * 4u);
                g_tmp_w = rw;
                g_tmp_h = rh;
            }
            if (g_tmp && SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888,
                                              g_tmp, rw * 4) == 0) {
                blit_argb_to_fb(g_tmp, rw, rh, rw);
            }
        }
    }
    if (real_RenderPresent) real_RenderPresent(renderer);
}

int SDL_UpdateWindowSurface(SDL_Window *window) {
    if (!real_UpdateWindowSurface)
        real_UpdateWindowSurface = dlsym(RTLD_NEXT, "SDL_UpdateWindowSurface");
    init_fb_once();
    if (g_fb && window) {
        SDL_Surface *surf = SDL_GetWindowSurface(window);
        if (surf && surf->pixels && surf->format && surf->format->BytesPerPixel == 4) {
            blit_argb_to_fb((const uint32_t *)surf->pixels, surf->w, surf->h, surf->pitch / 4);
        }
    }
    return real_UpdateWindowSurface ? real_UpdateWindowSurface(window) : 0;
}
