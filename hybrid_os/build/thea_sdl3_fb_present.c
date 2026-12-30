#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <SDL3/SDL.h>

/* ============================================================================
 * libthea_sdl3_fb.so - Lekki shim SDL3 -> /dev/fb0 (32bpp) dla THEA1200
 * ============================================================================
 * Przechwytuje SDL_RenderPresent() oraz SDL_UpdateWindowSurface() przy uzyciu
 * SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software i kopiuje obraz na /dev/fb0.
 * Zero zmian w kodzie Amiberry 8.6.1!
 */

static int g_fb_fd = -1;
static uint32_t *g_fb_mem = NULL;
static size_t g_fb_len = 0;
static int g_fb_w = 0;
static int g_fb_h = 0;
static int g_fb_stride_px = 0;
static int g_fb_init_tried = 0;
static uint32_t g_frame_count = 0;

static void fb_open_once(void) {
    if (g_fb_init_tried) return;
    g_fb_init_tried = 1;

    g_fb_fd = open("/dev/fb0", O_RDWR);
    if (g_fb_fd < 0) {
        fprintf(stderr, "[thea_sdl3_fb] nie mozna otworzyc /dev/fb0\n");
        return;
    }
    struct fb_fix_screeninfo finfo;
    struct fb_var_screeninfo vinfo;
    if (ioctl(g_fb_fd, FBIOGET_FSCREENINFO, &finfo) < 0 ||
        ioctl(g_fb_fd, FBIOGET_VSCREENINFO, &vinfo) < 0 ||
        vinfo.bits_per_pixel != 32) {
        fprintf(stderr, "[thea_sdl3_fb] nieobslugiwany tryb /dev/fb0\n");
        close(g_fb_fd);
        g_fb_fd = -1;
        return;
    }
    g_fb_len = finfo.smem_len;
    void *m = mmap(NULL, g_fb_len, PROT_READ | PROT_WRITE, MAP_SHARED, g_fb_fd, 0);
    if (m == MAP_FAILED) {
        fprintf(stderr, "[thea_sdl3_fb] mmap /dev/fb0 nieudany\n");
        close(g_fb_fd);
        g_fb_fd = -1;
        return;
    }
    g_fb_mem = (uint32_t *)m;
    g_fb_w = (int)vinfo.xres;
    g_fb_h = (int)vinfo.yres;
    g_fb_stride_px = (int)(finfo.line_length / 4);
    fprintf(stderr, "[thea_sdl3_fb] /dev/fb0 OK: %dx%d stride=%d px\n",
            g_fb_w, g_fb_h, g_fb_stride_px);
}

static void fb_blit_surface(SDL_Surface *src) {
    if (!src || !src->pixels || src->w <= 0 || src->h <= 0) return;
    fb_open_once();
    if (!g_fb_mem) return;

    SDL_Surface *conv = NULL;
    const SDL_Surface *use = src;
    if (src->format != SDL_PIXELFORMAT_ARGB8888 &&
        src->format != SDL_PIXELFORMAT_XRGB8888) {
        static SDL_Surface *(*real_convert)(SDL_Surface *, SDL_PixelFormat) = NULL;
        if (!real_convert) real_convert = dlsym(RTLD_DEFAULT, "SDL_ConvertSurface");
        if (real_convert) {
            conv = real_convert(src, SDL_PIXELFORMAT_ARGB8888);
            if (conv && conv->pixels) use = conv;
        }
    }

    int sw = use->w;
    int sh = use->h;
    int spitch_px = use->pitch / 4;
    const uint32_t *sp = (const uint32_t *)use->pixels;

    /* Proste skalowanie nearest-neighbor pelnoekranowe do /dev/fb0 */
    for (int y = 0; y < g_fb_h; ++y) {
        int sy = (int)((long long)y * sh / g_fb_h);
        const uint32_t *srow = sp + sy * spitch_px;
        uint32_t *drow = g_fb_mem + y * g_fb_stride_px;
        if (sw == g_fb_w) {
            memcpy(drow, srow, (size_t)g_fb_w * 4);
        } else {
            for (int x = 0; x < g_fb_w; ++x) {
                int sx = (int)((long long)x * sw / g_fb_w);
                drow[x] = srow[sx];
            }
        }
    }

    g_frame_count++;
    if (g_frame_count <= 5 || (g_frame_count % 60) == 0) {
        fprintf(stderr, "[thea_sdl3_fb] klatka=%u (%dx%d -> %dx%d)\n",
                g_frame_count, sw, sh, g_fb_w, g_fb_h);
    }

    if (conv) {
        static void (*real_destroy)(SDL_Surface *) = NULL;
        if (!real_destroy) real_destroy = dlsym(RTLD_DEFAULT, "SDL_DestroySurface");
        if (real_destroy) real_destroy(conv);
    }
}

bool SDL_RenderPresent(SDL_Renderer *renderer) {
    static bool (*real_present)(SDL_Renderer *) = NULL;
    static SDL_Surface *(*real_read)(SDL_Renderer *, const SDL_Rect *) = NULL;
    static void (*real_destroy)(SDL_Surface *) = NULL;

    if (!real_present) real_present = dlsym(RTLD_NEXT, "SDL_RenderPresent");
    if (!real_read) real_read = dlsym(RTLD_DEFAULT, "SDL_RenderReadPixels");
    if (!real_destroy) real_destroy = dlsym(RTLD_DEFAULT, "SDL_DestroySurface");

    if (renderer && real_read) {
        SDL_Surface *surf = real_read(renderer, NULL);
        if (surf) {
            fb_blit_surface(surf);
            if (real_destroy) real_destroy(surf);
        } else if (g_frame_count < 3) {
            static const char *(*real_err)(void) = NULL;
            if (!real_err) real_err = dlsym(RTLD_DEFAULT, "SDL_GetError");
            fprintf(stderr, "[thea_sdl3_fb] SDL_RenderReadPixels=NULL err=%s\n",
                    real_err ? real_err() : "?");
        }
    }

    return real_present ? real_present(renderer) : false;
}

bool SDL_GL_SwapWindow(SDL_Window *window) {
    static bool (*real_swap)(SDL_Window *) = NULL;
    static uint32_t gl_cnt = 0;
    if (!real_swap) real_swap = dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
    gl_cnt++;
    if (gl_cnt <= 3 || (gl_cnt % 120) == 0) {
        fprintf(stderr, "[thea_sdl3_fb] SDL_GL_SwapWindow=%u\n", gl_cnt);
    }
    return real_swap ? real_swap(window) : false;
}

bool SDL_UpdateWindowSurface(SDL_Window *window) {
    static bool (*real_update)(SDL_Window *) = NULL;
    static SDL_Surface *(*real_get_surf)(SDL_Window *) = NULL;

    if (!real_update) real_update = dlsym(RTLD_NEXT, "SDL_UpdateWindowSurface");
    if (!real_get_surf) real_get_surf = dlsym(RTLD_DEFAULT, "SDL_GetWindowSurface");

    if (window && real_get_surf) {
        SDL_Surface *surf = real_get_surf(window);
        if (surf) fb_blit_surface(surf);
    }

    return real_update ? real_update(window) : false;
}
