/* hybvideo.c - obraz Amiberry FULL prosto na Mali (fbdev + GLES2). MIT.
 *
 * SDL na THEA1200 (sterownik "malifb") nie ma OpenGL, wiec SDL_CreateRenderer konczy sie
 * segfaultem. Biblioteka (LD_PRELOAD) przejmuje renderer i tekstury SDL; okno i wejscie
 * zostaja w SDL. Pomija linie/prostokaty (FULL uzywa ich tylko w swoim menu).
 * Caly GL dzieje sie w SDL_RenderPresent, wiec w jednym watku.
 */
#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXQ 64

struct SDL_Texture {
    Uint32 format;
    int w, h, bpp, dirty, blend;
    unsigned char *pix;
    unsigned gl;
    struct SDL_Texture *next;
};
struct SDL_Renderer {
    SDL_Window *win;
    int lw, lh, nq;
    struct { SDL_Texture *t; SDL_Rect src, dst; int flip; } q[MAXQ];
    Uint8 color[4];
};

static SDL_Texture *textures;
static void *dpy, *surf, *ctx;
static int sw = 1280, sh = 720, failed;
static unsigned progs[4];
static struct { unsigned short w, h; } native;

#define GLF(ret, name, args) static ret (*p_##name) args
GLF(void *, eglGetDisplay, (void *));
GLF(int, eglInitialize, (void *, int *, int *));
GLF(int, eglBindAPI, (unsigned));
GLF(int, eglChooseConfig, (void *, const int *, void **, int, int *));
GLF(void *, eglCreateWindowSurface, (void *, void *, void *, const int *));
GLF(void *, eglCreateContext, (void *, void *, void *, const int *));
GLF(int, eglMakeCurrent, (void *, void *, void *, void *));
GLF(int, eglQuerySurface, (void *, void *, int, int *));
GLF(int, eglSwapInterval, (void *, int));
GLF(int, eglSwapBuffers, (void *, void *));
GLF(int, eglDestroyContext, (void *, void *));
GLF(int, eglDestroySurface, (void *, void *));
GLF(int, eglTerminate, (void *));
GLF(int, eglGetError, (void));
GLF(unsigned, glCreateShader, (unsigned));
GLF(void, glShaderSource, (unsigned, int, const char *const *, const int *));
GLF(void, glCompileShader, (unsigned));
GLF(unsigned, glCreateProgram, (void));
GLF(void, glAttachShader, (unsigned, unsigned));
GLF(void, glBindAttribLocation, (unsigned, unsigned, const char *));
GLF(void, glLinkProgram, (unsigned));
GLF(void, glGetProgramiv, (unsigned, unsigned, int *));
GLF(void, glUseProgram, (unsigned));
GLF(void, glVertexAttribPointer, (unsigned, int, unsigned, unsigned char, int, const void *));
GLF(void, glEnableVertexAttribArray, (unsigned));
GLF(void, glGenTextures, (int, unsigned *));
GLF(void, glDeleteTextures, (int, const unsigned *));
GLF(void, glBindTexture, (unsigned, unsigned));
GLF(void, glTexParameteri, (unsigned, unsigned, int));
GLF(void, glPixelStorei, (unsigned, int));
GLF(void, glTexImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void *));
GLF(void, glTexSubImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void *));
GLF(void, glViewport, (int, int, int, int));
GLF(void, glClearColor, (float, float, float, float));
GLF(void, glClear, (unsigned));
GLF(void, glEnable, (unsigned));
GLF(void, glDisable, (unsigned));
GLF(void, glBlendFunc, (unsigned, unsigned));
GLF(void, glDrawArrays, (unsigned, int, int));

static void *sym(const char *lib1, const char *lib2, const char *name) {
    /* najpierw to, co juz zaladowane/podstawione (emuTHEA1200), potem biblioteki konsoli */
    void *p = dlsym(RTLD_DEFAULT, name), *h;
    if (p) return p;
    h = dlopen(lib1, RTLD_NOW | RTLD_GLOBAL);
    if (!h) h = dlopen(lib2, RTLD_NOW | RTLD_GLOBAL);
    p = h ? dlsym(h, name) : NULL;
    if (!p) { fprintf(stderr, "hybvideo: brak %s\n", name); failed = 1; }
    return p;
}

static void load(void) {
#define E(n) *(void **)&p_##n = sym("libEGL.so", "libEGL.so.1", #n)
#define G(n) *(void **)&p_##n = sym("libGLESv2.so", "libGLESv2.so.2", #n)
    E(eglGetDisplay); E(eglInitialize); E(eglBindAPI); E(eglChooseConfig); E(eglCreateWindowSurface);
    E(eglCreateContext); E(eglMakeCurrent); E(eglQuerySurface); E(eglSwapInterval); E(eglSwapBuffers);
    E(eglDestroyContext); E(eglDestroySurface); E(eglTerminate); E(eglGetError);
    G(glCreateShader); G(glShaderSource); G(glCompileShader); G(glCreateProgram); G(glAttachShader);
    G(glBindAttribLocation); G(glLinkProgram); G(glGetProgramiv); G(glUseProgram); G(glVertexAttribPointer);
    G(glEnableVertexAttribArray); G(glGenTextures); G(glDeleteTextures); G(glBindTexture); G(glTexParameteri);
    G(glPixelStorei); G(glTexImage2D); G(glTexSubImage2D); G(glViewport); G(glClearColor); G(glClear);
    G(glEnable); G(glDisable); G(glBlendFunc); G(glDrawArrays);
}

static unsigned shader(unsigned type, const char *src) {
    unsigned s = p_glCreateShader(type);
    p_glShaderSource(s, 1, &src, NULL);
    p_glCompileShader(s);
    return s;
}

static int gl_open(void) {
    static const int want[] = { 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3033, 4, 0x3040, 4, 0x3038 };
    static const int es2[] = { 0x3098, 2, 0x3038 };
    /* kolejnosc bajtow tekstury -> RGB */
    static const char *swz[4] = { "bgr", "rgb", "abg", "gba" };
    void *cfg = NULL;
    int n = 0, i, ok = 0;
    char fs[256];
    load();
    if (failed) return 0;
    native.w = sw;
    native.h = sh;
    dpy = p_eglGetDisplay(NULL);
    if (!dpy || !p_eglInitialize(dpy, NULL, NULL)) return 0;
    p_eglBindAPI(0x30A0);
    if (!p_eglChooseConfig(dpy, want, &cfg, 1, &n) || n < 1) return 0;
    surf = p_eglCreateWindowSurface(dpy, cfg, &native, NULL);
    ctx = p_eglCreateContext(dpy, cfg, NULL, es2);
    if (!surf || !ctx || !p_eglMakeCurrent(dpy, surf, surf, ctx)) return 0;
    p_eglQuerySurface(dpy, surf, 0x3057, &sw);
    p_eglQuerySurface(dpy, surf, 0x3056, &sh);
    p_eglSwapInterval(dpy, 1);
    for (i = 0; i < 4; i++) {
        progs[i] = p_glCreateProgram();
        p_glAttachShader(progs[i], shader(0x8B31,
            "attribute vec2 a;attribute vec2 t;varying vec2 v;void main(){v=t;gl_Position=vec4(a,0.0,1.0);}"));
        snprintf(fs, sizeof fs, "precision mediump float;varying vec2 v;uniform sampler2D s;"
                 "void main(){vec4 c=texture2D(s,v);gl_FragColor=vec4(c.%s,c.a);}", swz[i]);
        p_glAttachShader(progs[i], shader(0x8B30, fs));
        p_glBindAttribLocation(progs[i], 0, "a");
        p_glBindAttribLocation(progs[i], 1, "t");
        p_glLinkProgram(progs[i]);
        p_glGetProgramiv(progs[i], 0x8B82, &ok);
        if (!ok) return 0;
    }
    p_glPixelStorei(0x0CF5, 1);
    fprintf(stderr, "hybvideo: EGL OK %dx%d\n", sw, sh);
    return 1;
}

static int order(Uint32 f) {
    switch (f) {
    case SDL_PIXELFORMAT_ABGR8888: case SDL_PIXELFORMAT_BGR888: case SDL_PIXELFORMAT_RGB565: return 1;
    case SDL_PIXELFORMAT_RGBA8888: case SDL_PIXELFORMAT_RGBX8888: return 2;
    case SDL_PIXELFORMAT_BGRA8888: case SDL_PIXELFORMAT_BGRX8888: return 3;
    default: return 0; /* ARGB8888, RGB888 */
    }
}

static int has_alpha(Uint32 f) {
    return f == SDL_PIXELFORMAT_ARGB8888 || f == SDL_PIXELFORMAT_ABGR8888 ||
           f == SDL_PIXELFORMAT_RGBA8888 || f == SDL_PIXELFORMAT_BGRA8888;
}

static void upload(SDL_Texture *t) {
    unsigned fmt = t->bpp == 2 ? 0x1907 : 0x1908, type = t->bpp == 2 ? 0x8363 : 0x1401;
    if (!t->gl) {
        p_glGenTextures(1, &t->gl);
        p_glBindTexture(0x0DE1, t->gl);
        p_glTexParameteri(0x0DE1, 0x2801, 0x2601);
        p_glTexParameteri(0x0DE1, 0x2800, 0x2601);
        p_glTexParameteri(0x0DE1, 0x2802, 0x812F);
        p_glTexParameteri(0x0DE1, 0x2803, 0x812F);
        p_glTexImage2D(0x0DE1, 0, fmt, t->w, t->h, 0, fmt, type, NULL);
        t->dirty = 1;
    }
    p_glBindTexture(0x0DE1, t->gl);
    if (t->dirty) p_glTexSubImage2D(0x0DE1, 0, 0, 0, t->w, t->h, fmt, type, t->pix);
    t->dirty = 0;
}

SDL_Renderer *SDL_CreateRenderer(SDL_Window *win, int index, Uint32 flags) {
    SDL_Renderer *r;
    (void)index; (void)flags;
    if (!ctx && !gl_open()) {
        SDL_SetError("hybvideo: EGL %x", p_eglGetError ? p_eglGetError() : 0);
        fprintf(stderr, "hybvideo: %s\n", SDL_GetError());
        return NULL;
    }
    r = calloc(1, sizeof *r);
    if (r) { r->win = win; r->color[3] = 255; }
    return r;
}

void SDL_DestroyTexture(SDL_Texture *t) {
    SDL_Texture **p;
    if (!t) return;
    for (p = &textures; *p; p = &(*p)->next)
        if (*p == t) { *p = t->next; break; }
    if (t->gl) p_glDeleteTextures(1, &t->gl);
    free(t->pix);
    free(t);
}

void SDL_DestroyRenderer(SDL_Renderer *r) {
    if (!r) return;
    while (textures) SDL_DestroyTexture(textures);
    free(r);
    if (ctx) {
        p_eglMakeCurrent(dpy, NULL, NULL, NULL);
        p_eglDestroyContext(dpy, ctx);
        p_eglDestroySurface(dpy, surf);
        p_eglTerminate(dpy);
        dpy = surf = ctx = NULL;
    }
}

SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 format, int access, int w, int h) {
    SDL_Texture *t;
    (void)access;
    if (!r || w <= 0 || h <= 0) return NULL;
    t = calloc(1, sizeof *t);
    if (!t) return NULL;
    t->format = format;
    t->w = w;
    t->h = h;
    t->bpp = format == SDL_PIXELFORMAT_RGB565 ? 2 : 4;
    t->pix = calloc((size_t)w * h, t->bpp);
    if (!t->pix) { free(t); return NULL; }
    t->next = textures;
    textures = t;
    fprintf(stderr, "hybvideo: tekstura %dx%d %s\n", w, h, SDL_GetPixelFormatName(format));
    return t;
}

int SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *rect, const void *pixels, int pitch) {
    SDL_Rect a = { 0, 0, 0, 0 };
    int y, x0, y0, w, h;
    if (!t || !pixels) return -1;
    a.w = t->w;
    a.h = t->h;
    if (rect) a = *rect;
    x0 = a.x < 0 ? 0 : a.x;
    y0 = a.y < 0 ? 0 : a.y;
    w = a.x + a.w > t->w ? t->w - x0 : a.x + a.w - x0;
    h = a.y + a.h > t->h ? t->h - y0 : a.y + a.h - y0;
    for (y = 0; y < h && w > 0; y++)
        memcpy(t->pix + ((size_t)(y0 + y) * t->w + x0) * t->bpp,
               (const unsigned char *)pixels + (size_t)(y0 - a.y + y) * pitch + (x0 - a.x) * t->bpp,
               (size_t)w * t->bpp);
    t->dirty = 1;
    return 0;
}

SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *r, SDL_Surface *s) {
    SDL_Surface *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    SDL_Texture *t = c ? SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, 0, c->w, c->h) : NULL;
    if (t) {
        SDL_UpdateTexture(t, NULL, c->pixels, c->pitch);
        t->blend = 1;
    }
    SDL_FreeSurface(c);
    return t;
}

int SDL_QueryTexture(SDL_Texture *t, Uint32 *format, int *access, int *w, int *h) {
    if (!t) return -1;
    if (format) *format = t->format;
    if (access) *access = SDL_TEXTUREACCESS_STREAMING;
    if (w) *w = t->w;
    if (h) *h = t->h;
    return 0;
}

int SDL_RenderSetLogicalSize(SDL_Renderer *r, int w, int h) {
    if (!r) return -1;
    r->lw = w;
    r->lh = h;
    return 0;
}

int SDL_RenderClear(SDL_Renderer *r) {
    if (!r) return -1;
    r->nq = 0;
    return 0;
}

int SDL_RenderCopyEx(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *src, const SDL_Rect *dst,
                     const double angle, const SDL_Point *center, const SDL_RendererFlip flip) {
    SDL_Rect s, d;
    (void)angle; (void)center;
    if (!r || !t || r->nq >= MAXQ) return -1;
    s.x = s.y = 0;
    s.w = t->w;
    s.h = t->h;
    if (src) s = *src;
    d.x = d.y = 0;
    d.w = r->lw ? r->lw : sw;
    d.h = r->lh ? r->lh : sh;
    if (dst) d = *dst;
    r->q[r->nq].t = t;
    r->q[r->nq].src = s;
    r->q[r->nq].dst = d;
    r->q[r->nq].flip = flip;
    r->nq++;
    return 0;
}

int SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *src, const SDL_Rect *dst) {
    return SDL_RenderCopyEx(r, t, src, dst, 0, NULL, SDL_FLIP_NONE);
}

void SDL_RenderPresent(SDL_Renderer *r) {
    static Uint32 t0;
    static int frames;
    float scale = 1, ox = 0, oy = 0;
    Uint32 now;
    int i;
    if (!r || !ctx) return;
    p_eglMakeCurrent(dpy, surf, surf, ctx);
    p_glViewport(0, 0, sw, sh);
    p_glClearColor(0, 0, 0, 1);
    p_glClear(0x4000);
    if (r->lw > 0 && r->lh > 0) {
        float sx = (float)sw / r->lw, sy = (float)sh / r->lh;
        scale = sx < sy ? sx : sy;
        ox = (sw - r->lw * scale) / 2;
        oy = (sh - r->lh * scale) / 2;
    }
    for (i = 0; i < r->nq; i++) {
        SDL_Texture *t = r->q[i].t;
        SDL_Rect s = r->q[i].src, d = r->q[i].dst;
        float x0 = (ox + d.x * scale) / sw * 2 - 1, x1 = (ox + (d.x + d.w) * scale) / sw * 2 - 1;
        float y0 = 1 - (oy + d.y * scale) / sh * 2, y1 = 1 - (oy + (d.y + d.h) * scale) / sh * 2;
        float u0 = (float)s.x / t->w, u1 = (float)(s.x + s.w) / t->w;
        float v0 = (float)s.y / t->h, v1 = (float)(s.y + s.h) / t->h, tmp;
        if (r->q[i].flip & SDL_FLIP_HORIZONTAL) { tmp = u0; u0 = u1; u1 = tmp; }
        if (r->q[i].flip & SDL_FLIP_VERTICAL) { tmp = v0; v0 = v1; v1 = tmp; }
        float pos[] = { x0, y0, x1, y0, x0, y1, x1, y1 };
        float uv[] = { u0, v0, u1, v0, u0, v1, u1, v1 };
        upload(t);
        p_glUseProgram(progs[order(t->format)]);
        if (t->blend && has_alpha(t->format)) { p_glEnable(0x0BE2); p_glBlendFunc(0x0302, 0x0303); }
        else p_glDisable(0x0BE2);
        p_glVertexAttribPointer(0, 2, 0x1406, 0, 0, pos);
        p_glVertexAttribPointer(1, 2, 0x1406, 0, 0, uv);
        p_glEnableVertexAttribArray(0);
        p_glEnableVertexAttribArray(1);
        p_glDrawArrays(0x0005, 0, 4);
    }
    p_eglSwapBuffers(dpy, surf);
    r->nq = 0;
    /* telemetria szybkosci w logu emulatora */
    frames++;
    now = SDL_GetTicks();
    if (now - t0 >= 10000) {
        if (t0) fprintf(stderr, "hybvideo: %.1f klatek/s\n", frames * 1000.0 / (now - t0));
        t0 = now;
        frames = 0;
    }
}

int SDL_SetTextureBlendMode(SDL_Texture *t, SDL_BlendMode m) {
    if (!t) return -1;
    t->blend = m != SDL_BLENDMODE_NONE;
    return 0;
}
int SDL_SetTextureAlphaMod(SDL_Texture *t, Uint8 a) { (void)a; return t ? 0 : -1; }
int SDL_SetTextureColorMod(SDL_Texture *t, Uint8 r, Uint8 g, Uint8 b) { (void)r; (void)g; (void)b; return t ? 0 : -1; }
int SDL_SetRenderDrawColor(SDL_Renderer *r, Uint8 a, Uint8 b, Uint8 c, Uint8 d) {
    if (!r) return -1;
    r->color[0] = a; r->color[1] = b; r->color[2] = c; r->color[3] = d;
    return 0;
}
int SDL_GetRenderDrawColor(SDL_Renderer *r, Uint8 *a, Uint8 *b, Uint8 *c, Uint8 *d) {
    if (!r) return -1;
    if (a) *a = r->color[0];
    if (b) *b = r->color[1];
    if (c) *c = r->color[2];
    if (d) *d = r->color[3];
    return 0;
}
int SDL_SetRenderDrawBlendMode(SDL_Renderer *r, SDL_BlendMode m) { (void)m; return r ? 0 : -1; }
int SDL_RenderSetIntegerScale(SDL_Renderer *r, SDL_bool e) { (void)e; return r ? 0 : -1; }
int SDL_RenderSetClipRect(SDL_Renderer *r, const SDL_Rect *c) { (void)c; return r ? 0 : -1; }
int SDL_RenderDrawLine(SDL_Renderer *r, int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; return r ? 0 : -1; }
int SDL_RenderDrawPoint(SDL_Renderer *r, int a, int b) { (void)a; (void)b; return r ? 0 : -1; }
int SDL_RenderFillRect(SDL_Renderer *r, const SDL_Rect *c) { (void)c; return r ? 0 : -1; }
