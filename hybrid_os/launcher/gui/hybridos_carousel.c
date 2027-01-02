/* ============================================================================
 * THEA1200 Hybrid OS v0.0.1 — natywna karuzela (100% autorski kod, licencja MIT)
 * ============================================================================
 * ZERO kodu z Amiga Game Manager (AGM), ZERO GPLv3, ZERO zaleznosci poza SDL2.
 *
 * Kompilacja (armhf THEA1200):
 *   arm-linux-gnueabihf-gcc -O2 -Wall -I/usr/include/SDL2 \
 *     -o hybridos_carousel hybridos_carousel.c -lSDL2 -lm -lpthread -lrt
 *
 * Kod wyjscia:
 *   0  — wyjscie do systemu THEA1200
 *   77 — przelacz na 64-bitowy Linux Desktop & Settings (petla w boot/run.sh)
 * ============================================================================
 */

#define _GNU_SOURCE
#include <SDL.h>
#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <linux/input.h>
#include <time.h>
#include <fcntl.h>
#include <glob.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef HAVE_STB_IMAGE
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"
#endif

#define SCR_W       1280
#define SCR_H       720
#define HYB_VERSION "0.0.4-alpha"
#define MAX_ITEMS   32768
#define MAX_FILTERS 8
#define MAX_META    32768
#define MAX_COVERS  16384
#define LIST_ROWS   12
#define ROW_H       40
#define LIST_X      48
#define LIST_Y      128
#define LIST_W      752
#define FP_COLS     6

/* Paleta HybridOS v0.1 — nowoczesny Amiga Night / Cyan */
#define COL_BG      0xFF070C18U
#define COL_PANEL   0xFF0E172AU
#define COL_PANEL2  0xFF16223CU
#define COL_BORDER  0xFF25385CU
#define COL_CYAN    0xFF00B4D8U
#define COL_CYAN_HI 0xFF00E5FFU
#define COL_TEXT    0xFFE8EEF8U
#define COL_MUTED   0xFF94A3B8U
#define COL_DIM     0xFF64748BU
#define COL_WHITE   0xFFFFFFFFU
#define COL_WARN    0xFFFFD166U
#define COL_RED     0xFF991B1BU
#define COL_PICK    0xFF0369A1U
#define COL_PICK_HI 0xFF0EA5E9U
/* kolory jak na padzie THEA1200: A czerwony, B niebieski, X zielony, Y zolty */
#define COL_BTN_A   0xFFDC2626U
#define COL_BTN_B   0xFF2563EBU
#define COL_BTN_X   0xFF16A34AU
#define COL_BTN_Y   0xFFCA8A04U
#define COL_OK      0xFF16A34AU
#define COL_GREEN   0xFF4ADE80U
#define COL_PURPLE  0xFF7C3AEDU
#define COL_TEAL    0xFF0D9488U
#define COL_AMBER   0xFFB45309U

/* Minimalny font bitmapowy 5x7 (ASCII 32..126, czysta tabela MIT) */
static const uint8_t FONT5X7[95][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},{0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},{0x7F,0x10,0x28,0x44,0x00},
    {0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},{0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,0x08},{0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},
    {0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},
    {0x00,0x00,0x7F,0x00,0x00},{0x00,0x41,0x36,0x08,0x00},{0x08,0x04,0x08,0x10,0x08}
};

typedef enum { T_WHD = 0, T_ADF, T_HDF } ItemType;
typedef enum { C_GAME = 0, C_DEMO, C_APP } ItemCat;
typedef enum { TAB_ALL = 0, TAB_FAV, TAB_GAMES, TAB_DEMOS, TAB_APPS, TAB_WHD, TAB_LHA, TAB_ADF, TAB_HDF, TAB_N } Tab;
typedef enum { SORT_AZ = 0, SORT_ZA, SORT_YR_NEW, SORT_YR_OLD, SORT_PACK, SORT_N } SortMode;
typedef enum { PAGE_LIST = 0, PAGE_MENU, PAGE_FILTERS, PAGE_SEARCH, PAGE_WELCOME, PAGE_EDIT, PAGE_HELP, PAGE_CONFIRM, PAGE_SLOTS, PAGE_SAVE } Page;
enum { CFM_EXTRACT = 1, CFM_LINUX, CFM_EXIT, CFM_SAVE, CFM_RESTORE };

typedef struct {
    char *name;
    char *file;
    char *path;        /* pelna sciezka do .hdf / .adf / .lha / pack .cfg */
    char *slave;       /* dla paczek PFS3/PDS3 */
    char *source;      /* AGS / AMiNIMiga / AmigaVision / Demos / USB */
    char *arch;        /* A500 / A600 / A1200 / A4000 / CD32 */
    char *genre;
    char *pub;
    char *about;
    char *cover;
    int year;
    int type;          /* ItemType */
    int cat;           /* ItemCat */
    int fav;
} Item;

typedef struct { char *key, *year, *genre, *pub, *about; } MetaRec;
typedef struct { char *key, *path; } CoverRec;

static const char *const TAB_NAMES[TAB_N] = { "All", "Fav", "Games", "Demos", "Apps", "WHD", "LHA", "ADF", "HDF" };
static const char *const SORT_NAMES[SORT_N] = { "A-Z", "Z-A", "Year v", "Year ^", "Pack" };
static const char *const FP_TAGS[] = {
    "Demo", "Game", "App", "060", "AGA", "CD32",
    "A500", "A600", "A1200", "A4000", "WHD", "LHA", "HDF",
    "ADF", "Ulubione", "80s", "90s", "2000s", "2010s",
    "2020s", "AGS", "AMiNIMiga", "AmigaVision", "Clear"
};
#define PRE_N 5                  /* wlasne filtry w edytorze */
#define FT_N (24 + PRE_N + 1)    /* tagi + wlasne filtry + ZAPISZ */
static char g_pre[PRE_N][200];
static int g_npre, g_pre_edit = -1, g_panel_text;
enum { FP_N = (int)(sizeof FP_TAGS / sizeof FP_TAGS[0]) };

static const char *g_here = "/tmp/hybridos_car";
static const char *g_mnt = "/tmp/mnt";
static char g_usb[256];
static char g_msg[160];
static uint32_t g_msg_until;

static uint32_t g_fb[SCR_W * SCR_H];
static SDL_Window *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture *g_tex;
static SDL_GameController *g_pad;
static int g_is_mali;
static int g_glw = SCR_W, g_glh = SCR_H;

/* ---------- Sprzetowy backend EGL / GLESv2 dla THEA1200 Mali-T720 (MIT) ---------- */
struct fbdev_win_mali { unsigned short w, h; };
static struct fbdev_win_mali g_native_win;
static void *g_egl_lib, *g_gles_lib;
static void *g_egl_dpy, *g_egl_surf, *g_egl_ctx;

static void *(*p_eglGetDisplay)(void *);
static int (*p_eglInitialize)(void *, int *, int *);
static int (*p_eglBindAPI)(unsigned);
static int (*p_eglChooseConfig)(void *, const int *, void **, int, int *);
static void *(*p_eglCreateWindowSurface)(void *, void *, void *, const int *);
static void *(*p_eglCreateContext)(void *, void *, void *, const int *);
static int (*p_eglMakeCurrent)(void *, void *, void *, void *);
static int (*p_eglQuerySurface)(void *, void *, int, int *);
static int (*p_eglSwapInterval)(void *, int);
static int (*p_eglSwapBuffers)(void *, void *);
static int (*p_eglDestroyContext)(void *, void *);
static int (*p_eglDestroySurface)(void *, void *);
static int (*p_eglTerminate)(void *);
static int (*p_eglGetError)(void);

static unsigned (*p_glCreateShader)(unsigned);
static void (*p_glShaderSource)(unsigned, int, const char *const *, const int *);
static void (*p_glCompileShader)(unsigned);
static unsigned (*p_glCreateProgram)(void);
static void (*p_glAttachShader)(unsigned, unsigned);
static void (*p_glBindAttribLocation)(unsigned, unsigned, const char *);
static void (*p_glLinkProgram)(unsigned);
static void (*p_glGetProgramiv)(unsigned, unsigned, int *);
static void (*p_glUseProgram)(unsigned);
static void (*p_glVertexAttribPointer)(unsigned, int, unsigned, unsigned char, int, const void *);
static void (*p_glEnableVertexAttribArray)(unsigned);
static void (*p_glGenTextures)(int, unsigned *);
static void (*p_glBindTexture)(unsigned, unsigned);
static void (*p_glTexParameteri)(unsigned, unsigned, int);
static void (*p_glTexImage2D)(unsigned, int, int, int, int, int, unsigned, unsigned, const void *);
static void (*p_glTexSubImage2D)(unsigned, int, int, int, int, int, unsigned, unsigned, const void *);
static void (*p_glViewport)(int, int, int, int);
static void (*p_glDrawArrays)(unsigned, int, int);
static const unsigned char *(*p_glGetString)(unsigned);

static unsigned mali_compile_shader(unsigned type, const char *src) {
    unsigned s = p_glCreateShader(type);
    p_glShaderSource(s, 1, &src, NULL);
    p_glCompileShader(s);
    return s;
}

static int mali_gl_load(void) {
    if (!g_egl_lib) g_egl_lib = dlopen("libEGL.so", RTLD_LAZY);
    if (!g_egl_lib) g_egl_lib = dlopen("libEGL.so.1", RTLD_LAZY);
    if (!g_gles_lib) g_gles_lib = dlopen("libGLESv2.so", RTLD_LAZY);
    if (!g_gles_lib) g_gles_lib = dlopen("libGLESv2.so.2", RTLD_LAZY);
    if (!g_egl_lib || !g_gles_lib) return 0;
#define LS(lib, name) do { *(void **)(&p_##name) = dlsym(lib, #name); if (!p_##name) return 0; } while (0)
    LS(g_egl_lib, eglGetDisplay); LS(g_egl_lib, eglInitialize); LS(g_egl_lib, eglBindAPI);
    LS(g_egl_lib, eglChooseConfig); LS(g_egl_lib, eglCreateWindowSurface); LS(g_egl_lib, eglCreateContext);
    LS(g_egl_lib, eglMakeCurrent); LS(g_egl_lib, eglQuerySurface); LS(g_egl_lib, eglSwapInterval);
    LS(g_egl_lib, eglSwapBuffers); LS(g_egl_lib, eglDestroyContext); LS(g_egl_lib, eglDestroySurface);
    LS(g_egl_lib, eglTerminate); LS(g_egl_lib, eglGetError);
    LS(g_gles_lib, glCreateShader); LS(g_gles_lib, glShaderSource); LS(g_gles_lib, glCompileShader);
    LS(g_gles_lib, glCreateProgram); LS(g_gles_lib, glAttachShader); LS(g_gles_lib, glBindAttribLocation);
    LS(g_gles_lib, glLinkProgram); LS(g_gles_lib, glGetProgramiv); LS(g_gles_lib, glUseProgram);
    LS(g_gles_lib, glVertexAttribPointer); LS(g_gles_lib, glEnableVertexAttribArray);
    LS(g_gles_lib, glGenTextures); LS(g_gles_lib, glBindTexture); LS(g_gles_lib, glTexParameteri);
    LS(g_gles_lib, glTexImage2D); LS(g_gles_lib, glTexSubImage2D); LS(g_gles_lib, glViewport);
    LS(g_gles_lib, glDrawArrays); LS(g_gles_lib, glGetString);
#undef LS
    return 1;
}

static void log_msg(const char *fmt, ...);
static int mali_gl_open(void) {
    static const int want[] = { 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3021, 8, 0x3033, 4, 0x3040, 4, 0x3038 };
    static const int es2[]  = { 0x3098, 2, 0x3038 };
    static const float quad[] = { -1, 1, 1, 1, -1, -1, 1, -1 };
    if (!p_eglGetDisplay && !mali_gl_load()) { log_msg("BLAD: nie mozna zaladowac libEGL/libGLESv2"); return 0; }
    void *cfg = NULL;
    int n = 0, ok = 0;
    unsigned tex = 0;
    g_native_win.w = (unsigned short)g_glw;
    g_native_win.h = (unsigned short)g_glh;
    g_egl_dpy = p_eglGetDisplay(NULL);
    if (!g_egl_dpy || !p_eglInitialize(g_egl_dpy, NULL, NULL)) { log_msg("EGL init blad %x", p_eglGetError()); return 0; }
    p_eglBindAPI(0x30A0);
    if (!p_eglChooseConfig(g_egl_dpy, want, &cfg, 1, &n) || n < 1) { log_msg("EGL config blad %x", p_eglGetError()); return 0; }
    g_egl_surf = p_eglCreateWindowSurface(g_egl_dpy, cfg, &g_native_win, NULL);
    g_egl_ctx = p_eglCreateContext(g_egl_dpy, cfg, NULL, es2);
    if (!g_egl_surf || !g_egl_ctx || !p_eglMakeCurrent(g_egl_dpy, g_egl_surf, g_egl_surf, g_egl_ctx)) {
        log_msg("EGL context/surface blad %x", p_eglGetError());
        return 0;
    }
    p_eglQuerySurface(g_egl_dpy, g_egl_surf, 0x3057, &g_glw);
    p_eglQuerySurface(g_egl_dpy, g_egl_surf, 0x3056, &g_glh);
    p_eglSwapInterval(g_egl_dpy, 1);
    unsigned prog = p_glCreateProgram();
    p_glAttachShader(prog, mali_compile_shader(0x8B31,
        "attribute vec2 a;varying vec2 v;void main(){v=vec2(a.x+1.0,1.0-a.y)*0.5;gl_Position=vec4(a,0.0,1.0);}"));
    p_glAttachShader(prog, mali_compile_shader(0x8B30,
        "precision mediump float;varying vec2 v;uniform sampler2D s;void main(){gl_FragColor=vec4(texture2D(s,v).bgr,1.0);}"));
    p_glBindAttribLocation(prog, 0, "a");
    p_glLinkProgram(prog);
    p_glGetProgramiv(prog, 0x8B82, &ok);
    if (!ok) { log_msg("GLSL link blad"); return 0; }
    p_glUseProgram(prog);
    p_glVertexAttribPointer(0, 2, 0x1406, 0, 0, quad);
    p_glEnableVertexAttribArray(0);
    p_glGenTextures(1, &tex);
    p_glBindTexture(0x0DE1, tex);
    p_glTexParameteri(0x0DE1, 0x2801, 0x2601);
    p_glTexParameteri(0x0DE1, 0x2800, 0x2601);
    p_glTexParameteri(0x0DE1, 0x2802, 0x812F);
    p_glTexParameteri(0x0DE1, 0x2803, 0x812F);
    p_glTexImage2D(0x0DE1, 0, 0x1908, SCR_W, SCR_H, 0, 0x1908, 0x1401, NULL);
    p_glViewport(0, 0, g_glw, g_glh);
    log_msg("EGL/GLESv2 OK: %dx%d, %s", g_glw, g_glh, (const char *)p_glGetString(0x1F01));
    return 1;
}

static void mali_gl_close(void) {
    if (!g_egl_dpy) return;
    p_eglMakeCurrent(g_egl_dpy, NULL, NULL, NULL);
    if (g_egl_ctx) p_eglDestroyContext(g_egl_dpy, g_egl_ctx);
    if (g_egl_surf) p_eglDestroySurface(g_egl_dpy, g_egl_surf);
    p_eglTerminate(g_egl_dpy);
    g_egl_dpy = g_egl_surf = g_egl_ctx = NULL;
}

static Item *g_all[MAX_ITEMS];
static int g_nall;
static Item *g_view[MAX_ITEMS];
static int g_nview;

static MetaRec *g_meta;
static int g_nmeta;
static char *g_meta_buf;

static CoverRec *g_cov;
static int g_ncov;

static Tab g_tab = TAB_ALL;
static SortMode g_sort = SORT_AZ;
static Page g_page = PAGE_LIST;
static int g_sel, g_menu_at, g_fp_at, g_wel_at, g_scrolling;
static int g_use_full_emu; /* 0 = stock /usr/bin/amiberry, 1 = HybridOS/amiberry_lite_mali_armhf */
static int g_osk_at; /* kursor klawiatury ekranowej w oknie SZUKAJ */
static char g_held_act;
static int g_menu_sub;
static int g_cfm; /* co potwierdzamy w oknie PAGE_CONFIRM */
static int g_kbd; /* 1 = ostatnio uzyto klawiatury: pokazujemy nazwy klawiszy zamiast przyciskow pada */
static uint32_t g_held_next, g_held_since;
static const char *const OSK_KEYS[] = {
    "1","2","3","4","5","6","7","8","9","0",
    "Q","W","E","R","T","Y","U","I","O","P",
    "A","S","D","F","G","H","J","K","L","-",
    "Z","X","C","V","B","N","M","[","]"," ",
    "USUN","CZYSC","ANULUJ","SZUKAJ"
};
enum { OSK_COLS = 10, OSK_ROWS = 4, OSK_ALPHA = 40, OSK_N = 44 };
static char g_filters[MAX_FILTERS][24];
static int g_nfilters;
static char g_search[32];
static int g_search_len;
static int g_exit_code;
static int g_quit;

/* Podglad okładki aktualnie wybranego tytułu */
static const Item *g_pic_item;
static uint32_t *g_pic_px;
static int g_pic_w, g_pic_h;

static void log_msg(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    fflush(stderr);
}

static void show_toast(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_msg, sizeof g_msg, fmt, ap);
    va_end(ap);
    g_msg_until = SDL_GetTicks() + 3000;
}

static void norm_key(const char *s, char *out, size_t cap) {
    size_t j = 0;
    int skip = 0;
    for (; s && *s && j + 1 < cap; s++) {
        if (*s == '(' || *s == '[') { skip++; continue; }
        if (*s == ')' || *s == ']') { if (skip) skip--; continue; }
        if (skip) continue;
        if (isalnum((unsigned char)*s)) out[j++] = (char)tolower((unsigned char)*s);
    }
    out[j] = 0;
}

/* Fallback klucz bez sufiksow paczek/WHDLoad: aga, ecs, ocs, cd32, ntsc, pal, de, fr, it, es, pl, en, se, fix, whd, v123 */
static void norm_key_base(const char *s, char *out, size_t cap) {
    norm_key(s, out, cap);
    size_t n = strlen(out);
    /* Obetnij koncowe _v123 / v12... */
    for (size_t i = 2; i + 1 < n; i++) {
        if (out[i] == 'v' && isdigit((unsigned char)out[i + 1])) {
            out[i] = 0;
            n = i;
            break;
        }
    }
    static const char *const sufs[] = { "cd32", "ntsc", "amiga", "aga", "ecs", "ocs", "pal", "whd", "fix", "de", "fr", "it", "es", "pl", "en", "se" };
    int changed = 1;
    while (changed && n > 4) {
        changed = 0;
        for (size_t i = 0; i < sizeof sufs / sizeof sufs[0]; i++) {
            size_t sl = strlen(sufs[i]);
            if (n > sl + 2 && !strcmp(out + n - sl, sufs[i])) {
                out[n - sl] = 0;
                n -= sl;
                changed = 1;
                break;
            }
        }
    }
}

static int extract_year(const char *s) {
    if (!s) return 0;
    for (const char *p = s; p[0] && p[1] && p[2] && p[3]; p++) {
        if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) &&
            isdigit((unsigned char)p[2]) && isdigit((unsigned char)p[3])) {
            int y = (p[0]-'0')*1000 + (p[1]-'0')*100 + (p[2]-'0')*10 + (p[3]-'0');
            if (y >= 1984 && y <= 2026) return y;
        }
    }
    return 0;
}

static char *read_file_alloc(const char *path, long max_bytes, long *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0 || (max_bytes > 0 && sz > max_bytes)) { fclose(f); return NULL; }
    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    long rd = (long)fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[rd] = 0;
    if (out_len) *out_len = rd;
    return buf;
}

static void write_sysfs(const char *path, const char *val) {
    int fd = open(path, O_WRONLY);
    if (fd >= 0) { ssize_t r = write(fd, val, strlen(val)); (void)r; close(fd); }
}

static int read_cpu_temp_c(void) {
    FILE *f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (!f) return 0;
    int t = 0;
    if (fscanf(f, "%d", &t) != 1) t = 0;
    fclose(f);
    return t > 1000 ? t / 1000 : t;
}

/* mode: 0 = menu (oszczedzanie), 1 = gra na stalych 1488 MHz, 2 = gra na 1800 MHz */
static void set_cpu_turbo(int mode) {
    if (mode) { /* w grze zegar nie moze spadac: ondemand zbijal go do 1080 MHz */
        write_sysfs("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "performance\n");
        write_sysfs("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", "1488000\n");
    }
    if (mode == 2) {
        int temp = read_cpu_temp_c();
        if (temp >= 82) {
            log_msg("CPU thermal guard: %d C >= 82 C, zostaje 1488 MHz", temp);
            return;
        }
        write_sysfs("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "performance\n");
        write_sysfs("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", "1800000\n");
        char khz[32] = "?";
        FILE *f = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "r");
        if (f) { if (fgets(khz, sizeof khz, f)) khz[strcspn(khz, "\n")] = 0; fclose(f); }
        log_msg("CPU turbo: teraz %s kHz (%d C)", khz, temp);
    } else if (!mode) {
        write_sysfs("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", "1488000\n");
        write_sysfs("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "ondemand\n");
    }
}

static int video_init(void) {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        log_msg("SDL_InitSubSystem blad: %s", SDL_GetError());
        return 0;
    }
    const char *drv = SDL_GetCurrentVideoDriver();
    g_is_mali = drv && !strcasecmp(drv, "malifb");
    log_msg("video driver: %s (mali=%d)", drv ? drv : "?", g_is_mali);

    Uint32 wflags = SDL_WINDOW_SHOWN | (g_is_mali ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    g_win = SDL_CreateWindow("THEA1200 Hybrid OS", 0, 0, SCR_W, SCR_H, wflags);
    if (!g_win) { log_msg("SDL_CreateWindow blad: %s", SDL_GetError()); return 0; }
    SDL_GetWindowSize(g_win, &g_glw, &g_glh);
    SDL_ShowCursor(g_is_mali ? SDL_DISABLE : SDL_ENABLE);
    if (!g_is_mali) SDL_RaiseWindow(g_win);

    if (g_is_mali) {
        if (!mali_gl_open()) return 0;
    } else {
        g_ren = SDL_CreateRenderer(g_win, -1, 0);
        if (!g_ren) { log_msg("SDL_CreateRenderer blad: %s", SDL_GetError()); return 0; }
        g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCR_W, SCR_H);
        if (!g_tex) { log_msg("SDL_CreateTexture blad: %s", SDL_GetError()); return 0; }
    }

    SDL_GameControllerAddMappingsFromFile("/usr/share/manhattan/data/gamecontrollerdb.txt");
    SDL_GameControllerAddMappingsFromFile("/tmp/mnt/usb0/gamecontrollerdb.txt");
    SDL_GameControllerAddMapping("03000000591c00002400000010010000,Retro Games LTD THEGamepad,a:b2,b:b1,x:b3,y:b0,back:b8,start:b9,leftshoulder:b4,rightshoulder:b5,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,leftx:a0,lefty:a1,platform:Linux");
    SDL_JoystickEventState(SDL_ENABLE);
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            g_pad = SDL_GameControllerOpen(i);
            log_msg("pad(GC %d): %s", i, SDL_JoystickNameForIndex(i));
            break;
        }
    }
    if (!g_pad && SDL_NumJoysticks() > 0) {
        SDL_Joystick *j = SDL_JoystickOpen(0);
        log_msg("pad(JOY 0 fallback): %s (%d buttons, %d axes, %d hats)",
                SDL_JoystickNameForIndex(0),
                j ? SDL_JoystickNumButtons(j) : 0,
                j ? SDL_JoystickNumAxes(j) : 0,
                j ? SDL_JoystickNumHats(j) : 0);
    }
    return 1;
}

static void video_shutdown(void) {
    if (g_pad) { SDL_GameControllerClose(g_pad); g_pad = NULL; }
    if (g_is_mali) mali_gl_close();
    if (g_tex) { SDL_DestroyTexture(g_tex); g_tex = NULL; }
    if (g_ren) { SDL_DestroyRenderer(g_ren); g_ren = NULL; }
    if (g_win) { SDL_DestroyWindow(g_win); g_win = NULL; }
    SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}

static void present_fb(void) {
    if (g_is_mali && g_egl_dpy) {
        p_glTexSubImage2D(0x0DE1, 0, 0, 0, SCR_W, SCR_H, 0x1908, 0x1401, g_fb);
        p_glDrawArrays(0x0005, 0, 4);
        p_eglSwapBuffers(g_egl_dpy, g_egl_surf);
        return;
    }
    if (!g_tex || !g_ren) return;
    SDL_UpdateTexture(g_tex, NULL, g_fb, SCR_W * 4);
    SDL_RenderClear(g_ren);
    SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
    SDL_RenderPresent(g_ren);
}

/* ---------- Rysowanie na buforze 1280x720 ARGB ---------- */
static void fill_rect(int x, int y, int w, int h, uint32_t col) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCR_W) w = SCR_W - x;
    if (y + h > SCR_H) h = SCR_H - y;
    for (int j = y; j < y + h; j++) {
        uint32_t *row = g_fb + j * SCR_W + x;
        for (int i = 0; i < w; i++) row[i] = col;
    }
}

/* Zaokraglony prostokat (pill / card) dla nowoczesnego UI */
static void fill_rrect(int x, int y, int w, int h, int r, uint32_t col) {
    if (w <= 0 || h <= 0) return;
    if (r < 1) { fill_rect(x, y, w, h, col); return; }
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    int r2 = r * r;
    for (int j = 0; j < h; j++) {
        int dy = (j < r) ? (r - j) : (j >= h - r ? (j - (h - r - 1)) : 0);
        int inset = 0;
        if (dy > 0) {
            int rem = r2 - dy * dy;
            while (inset < r && (r - inset) * (r - inset) > rem) inset++;
        }
        fill_rect(x + inset, y + j, w - inset * 2, 1, col);
    }
}

static void draw_border(int x, int y, int w, int h, int t, uint32_t col) {
    fill_rect(x, y, w, t, col);
    fill_rect(x, y + h - t, w, t, col);
    fill_rect(x, y, t, h, col);
    fill_rect(x + w - t, y, t, h, col);
}

static void draw_bg_gradient(void) {
    static uint32_t *bg; /* tlo liczone raz */
    if (bg) { memcpy(g_fb, bg, sizeof g_fb); return; }
    for (int y = 0; y < SCR_H; y++) {
        uint32_t r = (uint32_t)(7 + (y * 8) / SCR_H);
        uint32_t g = (uint32_t)(12 + (y * 18) / SCR_H);
        uint32_t b = (uint32_t)(24 + (y * 32) / SCR_H);
        uint32_t c = 0xFF000000U | (r << 16) | (g << 8) | b;
        uint32_t *row = g_fb + y * SCR_W;
        for (int x = 0; x < SCR_W; x++) row[x] = c;
    }
    bg = malloc(sizeof g_fb);
    if (bg) memcpy(bg, g_fb, sizeof g_fb);
}

static int text_w(const char *s, int sc);
static void draw_text(int x, int y, const char *s, int sc, uint32_t col, int max_w);
static void fill_rect(int x, int y, int w, int h, uint32_t col);
/* Znaczek emulatora z ikonka: 0 = STOCK (konsola), 1 = FULL (blyskawica), 2 = 060 (procesor).
 * Zwraca szerokosc; draw=0 tylko liczy. */
static int draw_emu_badge(int x, int y, int kind, int draw) {
    static const char *const name[] = { "STOCK", "FULL", "060" };
    const uint32_t bg[] = { COL_DIM, COL_OK, COL_AMBER };
    int w = text_w(name[kind], 2) + 46;
    if (!draw) return w;
    fill_rrect(x, y, w, 28, 12, bg[kind]);
    int ix = x + 10, iy = y + 6;
    if (kind == 0) {
        fill_rect(ix, iy + 3, 18, 11, COL_WHITE);
        fill_rect(ix + 3, iy + 7, 7, 3, bg[0]); fill_rect(ix + 5, iy + 5, 3, 7, bg[0]);
        fill_rect(ix + 13, iy + 7, 3, 3, bg[0]);
    } else if (kind == 1) {
        for (int r = 0; r < 8; r++) fill_rect(ix + 10 - r, iy + r, 5, 1, COL_WHITE);
        fill_rect(ix + 3, iy + 7, 13, 2, COL_WHITE);
        for (int r = 0; r < 8; r++) fill_rect(ix + 8 - r, iy + 9 + r, 5 - r / 2, 1, COL_WHITE);
    } else {
        fill_rect(ix + 4, iy + 3, 11, 11, COL_WHITE);
        for (int k = 0; k < 3; k++) {
            fill_rect(ix + 5 + k * 4, iy, 2, 3, COL_WHITE); fill_rect(ix + 5 + k * 4, iy + 14, 2, 3, COL_WHITE);
            fill_rect(ix + 1, iy + 4 + k * 4, 3, 2, COL_WHITE); fill_rect(ix + 15, iy + 4 + k * 4, 3, 2, COL_WHITE);
        }
        fill_rect(ix + 7, iy + 6, 5, 5, bg[2]);
    }
    draw_text(x + 36, y + 7, name[kind], 2, COL_WHITE, 0);
    return w;
}

/* Kolorowa pigulka przycisku pada (np. [A] Graj, [X] Szukaj) */
static int draw_pad_hint(int x, int y, const char *btn, uint32_t bcol, const char *label) {
    if (btn[0] == '+' && !g_kbd) { /* krzyzak: "+" wszystkie, "+|" gora/dol, "+-" lewo/prawo */
        uint32_t ud = btn[1] == '-' ? COL_DIM : COL_CYAN_HI, lr = btn[1] == '|' ? COL_DIM : COL_CYAN_HI;
        fill_rrect(x, y, 34, 28, 12, COL_PANEL2);
        fill_rect(x + 14, y + 4, 6, 7, ud); fill_rect(x + 14, y + 17, 6, 7, ud);
        fill_rect(x + 7, y + 11, 7, 6, lr); fill_rect(x + 20, y + 11, 7, 6, lr);
        fill_rect(x + 14, y + 11, 6, 6, COL_DIM);
        draw_text(x + 42, y + 7, label, 2, COL_MUTED, 0);
        return x + 42 + text_w(label, 2) + 22;
    }
    if (btn[0] == '+') btn = btn[1] == '|' ? "GORA/DOL" : btn[1] == '-' ? "LEWO/PRAWO" : "STRZALKI";
    if (g_kbd) {
        static const char *const map[][2] = { {"A", "ENTER"}, {"B", "ESC"}, {"X", "X"}, {"Y", "F"}, {"L/R", "Q/E"}, {"MENU", "M"} };
        for (int i = 0; i < 6; i++) if (!strcmp(btn, map[i][0])) { btn = map[i][1]; break; }
    }
    int bw = text_w(btn, 2) + 18;
    fill_rrect(x, y, bw, 28, 12, bcol);
    draw_text(x + 9, y + 7, btn, 2, COL_WHITE, 0);
    int lx = x + bw + 8;
    draw_text(lx, y + 7, label, 2, COL_MUTED, 0);
    return lx + text_w(label, 2) + 22;
}

static void draw_char(int x, int y, char c, int sc, uint32_t col) {
    if (c < 32 || c > 126) c = '?';
    const uint8_t *g = FONT5X7[(unsigned char)c - 32];
    for (int i = 0; i < 5; i++) {
        uint8_t bits = g[i];
        for (int j = 0; j < 7; j++) {
            if (bits & (1 << j)) fill_rect(x + i * sc, y + j * sc, sc, sc, col);
        }
    }
}

static int text_w(const char *s, int sc) {
    return s ? (int)strlen(s) * 6 * sc : 0;
}

static void draw_text(int x, int y, const char *s, int sc, uint32_t col, int max_w) {
    if (!s) return;
    int cx = x;
    for (; *s; s++) {
        if (max_w > 0 && cx + 6 * sc > x + max_w) break;
        draw_char(cx, y, *s, sc, col);
        cx += 6 * sc;
    }
}

static void draw_badge(int x, int y, const char *txt, uint32_t bg, uint32_t fg, int sc) {
    int tw = text_w(txt, sc);
    int w = tw + 18;
    int h = 7 * sc + 12;
    fill_rrect(x, y, w, h, h / 2, bg);
    draw_text(x + 9, y + 6, txt, sc, fg, 0);
}

/* ---------- Baza metadata.db i indeks okładek ---------- */
static int meta_cmp(const void *a, const void *b) {
    return strcmp(((const MetaRec *)a)->key, ((const MetaRec *)b)->key);
}

/* Zapis przez plik .tmp i rename: wyjecie zasilania nie zeruje starego pliku */
static FILE *atomic_open(const char *p) {
    char tmp[600]; snprintf(tmp, sizeof tmp, "%s.tmp", p);
    return fopen(tmp, "w");
}
static void atomic_close(FILE *f, const char *p) {
    char tmp[600]; snprintf(tmp, sizeof tmp, "%s.tmp", p);
    int bad = fflush(f) || ferror(f);
    if (!bad) (void)fsync(fileno(f));
    bad |= fclose(f) != 0;
    if (!bad) (void)rename(tmp, p); else (void)unlink(tmp);
}

#include "hybridos_edit.inc"
static void load_metadata(const char *usb) {
    char p[512];
    snprintf(p, sizeof p, "%s/HybridOS/metadata.db", usb);
    long len = 0;
    g_meta_buf = read_file_alloc(p, 16 << 20, &len);
    if (!g_meta_buf) return;
    g_meta = calloc(MAX_META, sizeof(MetaRec));
    for (char *ln = strtok(g_meta_buf, "\r\n"); ln && g_nmeta < MAX_META; ln = strtok(NULL, "\r\n")) {
        char *k = ln;
        char *y = strchr(k, '\t'); if (!y) continue; *y++ = 0;
        char *gr = strchr(y, '\t'); if (!gr) continue; *gr++ = 0;
        char *pb = strchr(gr, '\t'); if (!pb) continue; *pb++ = 0;
        char *ab = strchr(pb, '\t'); if (!ab) continue; *ab++ = 0;
        if (!*k) continue;
        g_meta[g_nmeta++] = (MetaRec){ k, y, gr, pb, ab };
    }
    if (g_nmeta > 1) qsort(g_meta, (size_t)g_nmeta, sizeof(MetaRec), meta_cmp);
    log_msg("metadata.db: %d wpisow", g_nmeta);
}

static void apply_metadata(Item *it) {
    if (!g_nmeta || !it) return;
    char k[64];
    norm_key(it->name, k, sizeof k);
    MetaRec q = { k };
    MetaRec *m = strlen(k) >= 2 ? bsearch(&q, g_meta, (size_t)g_nmeta, sizeof(MetaRec), meta_cmp) : NULL;
    if (!m && it->file) {
        norm_key(it->file, k, sizeof k);
        m = strlen(k) >= 2 ? bsearch(&q, g_meta, (size_t)g_nmeta, sizeof(MetaRec), meta_cmp) : NULL;
    }
    if (!m) {
        norm_key_base(it->name, k, sizeof k);
        m = strlen(k) >= 2 ? bsearch(&q, g_meta, (size_t)g_nmeta, sizeof(MetaRec), meta_cmp) : NULL;
    }
    if (!m && it->file) {
        norm_key_base(it->file, k, sizeof k);
        m = strlen(k) >= 2 ? bsearch(&q, g_meta, (size_t)g_nmeta, sizeof(MetaRec), meta_cmp) : NULL;
    }
    if (!m) return;
    if (!it->year && m->year[0]) it->year = atoi(m->year);
    if (!it->genre && m->genre[0]) it->genre = strdup(m->genre);
    if (!it->pub && m->pub[0]) it->pub = strdup(m->pub);
    if (!it->about && m->about[0]) it->about = strdup(m->about);
    if (m->genre[0] && strcasestr(m->genre, "AGA") && (!it->arch || !strcasecmp(it->arch, "A500"))) {
        free(it->arch);
        it->arch = strdup("A1200");
    }
}

static int cov_cmp(const void *a, const void *b) {
    return strcmp(((const CoverRec *)a)->key, ((const CoverRec *)b)->key);
}

static char g_tar_path[512];

/* Okladki AGS maja pelne tytuly ("1943 - The Battle of Midway", "Art of Chess, The", "Aladdin AA"),
 * a gry w paczkach skroty ("1943", "ArtOfChess", "AladdinAGA"). Drugi spis kluczy, uzywany
 * tylko gdy dokladnej nazwy brak. */
static CoverRec *g_alias;
static int g_nalias;

static void add_alias(const char *k, const char *path) {
    if (strlen(k) < 3 || g_nalias >= MAX_COVERS) return;
    if (!g_alias) g_alias = calloc(MAX_COVERS, sizeof(CoverRec));
    if (!g_alias) return;
    g_alias[g_nalias].key = strdup(k);
    g_alias[g_nalias].path = strdup(path);
    g_nalias++;
}

static void add_title_aliases(const char *stem, const char *path) {
    char t[256], k[64], last[64] = "";
    snprintf(t, sizeof t, "%s", stem);
    char *the = strstr(t, ", The");
    if (the) memmove(the, the + 5, strlen(the + 5) + 1);
    if (!strncasecmp(t, "The ", 4)) memmove(t, t + 4, strlen(t + 4) + 1);
    int aga = 0;
    for (;;) {                       /* koncowe: US AA AGA CD32 CDTV NTSC PAL PD */
        char *sp = strrchr(t, ' ');
        if (!sp) break;
        if (!strcmp(sp + 1, "AA") || !strcmp(sp + 1, "AGA")) aga = 1;
        else if (strcmp(sp + 1, "US") && strcmp(sp + 1, "CD32") && strcmp(sp + 1, "CDTV") &&
                 strcmp(sp + 1, "NTSC") && strcmp(sp + 1, "PAL") && strcmp(sp + 1, "PD")) break;
        *sp = 0;
    }
    for (int pass = 0; pass < 2; pass++) {
        norm_key(t, k, sizeof k);
        if (strcmp(k, last)) {
            add_alias(k, path);
            if (aga && strlen(k) + 4 < sizeof k) { char ka[64]; snprintf(ka, sizeof ka, "%.59saga", k); add_alias(ka, path); }
            snprintf(last, sizeof last, "%s", k);
        }
        char *dash = strstr(t, " - "); /* bez podtytulu / wydawcy */
        if (!dash) break;
        *dash = 0;
    }
}

/* fname = nazwa pliku okladki, path = sciezka na dysku albo "tar:offset:rozmiar:nazwa" */
static void add_cover(const char *fname, const char *path) {
    const char *ext = strrchr(fname, '.');
    if (fname[0] == '.' || !ext || (strcasecmp(ext, ".png") && strcasecmp(ext, ".jpg") &&
                 strcasecmp(ext, ".jpeg") && strcasecmp(ext, ".iff"))) return;
    if (!g_cov) g_cov = calloc(MAX_COVERS, sizeof(CoverRec));
    if (g_ncov >= MAX_COVERS) return;
    char stem[256];
    size_t slen = (size_t)(ext - fname);
    if (slen >= sizeof stem) slen = sizeof stem - 1;
    memcpy(stem, fname, slen);
    stem[slen] = 0;
    /* Obetnij sufiksy AGS "-1", "-2", "-3" z nazw okladek */
    if (slen > 2 && stem[slen - 2] == '-' && (stem[slen - 1] == '1' || stem[slen - 1] == '2' || stem[slen - 1] == '3')) {
        stem[slen - 2] = 0;
    }
    char k[64];
    norm_key(stem, k, sizeof k);
    if (strlen(k) < 2) return;
    g_cov[g_ncov].key = strdup(k);
    g_cov[g_ncov].path = strdup(path);
    g_ncov++;
    add_title_aliases(stem, path);
}

static void sort_covers(const char *from) {
    if (g_ncov > 1) qsort(g_cov, (size_t)g_ncov, sizeof(CoverRec), cov_cmp);
    if (g_nalias > 1) qsort(g_alias, (size_t)g_nalias, sizeof(CoverRec), cov_cmp);
    log_msg("okladki (%s): %d kluczy", from, g_ncov);
}

static void load_covers_dir(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        char full[512];
        snprintf(full, sizeof full, "%s/%s", dir, e->d_name);
        add_cover(e->d_name, full);
    }
    closedir(d);
    sort_covers(dir);
}

/* Czyta tylko naglowki tar (ustar / GNU long name) i pamieta polozenie kazdej okladki */
static void load_covers_tar(const char *tar) {
    FILE *f = fopen(tar, "rb");
    if (!f) return;
    snprintf(g_tar_path, sizeof g_tar_path, "%s", tar);
    unsigned char h[512];
    char longname[400] = "";
    long long off = 0;
    while (fread(h, 1, 512, f) == 512 && h[0]) {
        char num[13]; memcpy(num, h + 124, 12); num[12] = 0;
        long long size = strtoll(num, NULL, 8);
        if (size < 0) break;
        long long data = off + 512, pad = (size + 511) / 512 * 512;
        if (h[156] == 'L') {
            size_t n = size < (long long)sizeof longname - 1 ? (size_t)size : sizeof longname - 1;
            if (fread(longname, 1, n, f) != n) break;
            longname[n] = 0;
        } else {
            if (h[156] == '0' || h[156] == 0) {
                char name[400];
                if (longname[0]) snprintf(name, sizeof name, "%s", longname);
                else snprintf(name, sizeof name, "%.100s", (const char *)h);
                const char *base = strrchr(name, '/');
                base = base ? base + 1 : name;
                char p[512];
                snprintf(p, sizeof p, "tar:%lld:%lld:%s", data, size, base);
                add_cover(base, p);
            }
            longname[0] = 0;
        }
        off = data + pad;
        if (fseeko(f, (off_t)off, SEEK_SET)) break;
    }
    fclose(f);
    sort_covers(tar);
}

/* Okladka z tar trafia na chwile do jednego malego pliku w /tmp */
static const char *cover_file(const char *cover, char *buf, size_t cap) {
    if (strncmp(cover, "tar:", 4)) return cover;
    long long off = 0, size = 0;
    if (sscanf(cover + 4, "%lld:%lld:", &off, &size) != 2 || size <= 0 || size > (8 << 20)) return NULL;
    const char *ext = strrchr(cover, '.');
    snprintf(buf, cap, "/tmp/hyb_cover_one%s", ext ? ext : "");
    FILE *in = fopen(g_tar_path, "rb"), *out = fopen(buf, "wb");
    char *data = malloc((size_t)size);
    int ok = in && out && data && !fseeko(in, (off_t)off, SEEK_SET) &&
             fread(data, 1, (size_t)size, in) == (size_t)size && fwrite(data, 1, (size_t)size, out) == (size_t)size;
    free(data);
    if (in) fclose(in);
    if (out) fclose(out);
    return ok ? buf : NULL;
}

static char *find_cover(const char *name) {
    if (!g_ncov || !name) return NULL;
    char k[64];
    norm_key(name, k, sizeof k);
    CoverRec q = { k };
    CoverRec *hit = strlen(k) >= 2 ? bsearch(&q, g_cov, (size_t)g_ncov, sizeof(CoverRec), cov_cmp) : NULL;
    if (!hit) {
        norm_key_base(name, k, sizeof k);
        hit = strlen(k) >= 2 ? bsearch(&q, g_cov, (size_t)g_ncov, sizeof(CoverRec), cov_cmp) : NULL;
    }
    if (!hit && g_nalias) {
        norm_key(name, k, sizeof k);
        hit = bsearch(&q, g_alias, (size_t)g_nalias, sizeof(CoverRec), cov_cmp);
        if (!hit) { norm_key_base(name, k, sizeof k); hit = strlen(k) >= 3 ? bsearch(&q, g_alias, (size_t)g_nalias, sizeof(CoverRec), cov_cmp) : NULL; }
    }
    return hit ? strdup(hit->path) : NULL;
}

/* ---------- Skanowanie USB i indeksow *.idx ---------- */
static int has_word_ci(const char *hay, const char *word);
static void add_item(Item *it) {
    if (g_nall >= MAX_ITEMS) { free(it); return; }
    if (!it->year) it->year = extract_year(it->name);
    if (!it->arch) {
        if (has_word_ci(it->name, "CD32")) it->arch = strdup("CD32");
        else if (has_word_ci(it->name, "AGA") || it->type == T_HDF) it->arch = strdup("A1200");
        else it->arch = strdup("A500");
    }
    apply_metadata(it);
    it->cover = find_cover(it->name);
    if (!it->cover && it->file) it->cover = find_cover(it->file);
    g_all[g_nall++] = it;
}

static void load_pack_indices(const char *usb) {
    char idir[512];
    snprintf(idir, sizeof idir, "%s/HybridOS/index", usb);
    DIR *d = opendir(idir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        size_t n = strlen(e->d_name);
        if (n < 5 || strcasecmp(e->d_name + n - 4, ".idx")) continue;
        char pack[128];
        snprintf(pack, sizeof pack, "%.*s", (int)(n - 4), e->d_name);
        char pdir[512];
        snprintf(pdir, sizeof pdir, "%s/%s", usb, pack);
        struct stat st;
        if (stat(pdir, &st) || !S_ISDIR(st.st_mode)) continue;

        char ipath[512];
        snprintf(ipath, sizeof ipath, "%s/%s", idir, e->d_name);
        char *txt = read_file_alloc(ipath, 8 << 20, NULL);
        if (!txt) continue;
        int added = 0;
        for (char *ln = strtok(txt, "\r\n"); ln && g_nall < MAX_ITEMS; ln = strtok(NULL, "\r\n")) {
            if (!*ln || *ln == '#') continue;
            char *name = ln;
            char *slave = strchr(name, '\t'); if (!slave) continue; *slave++ = 0;
            char *pcfg = strchr(slave, '\t'); if (!pcfg) continue; *pcfg++ = 0;
            char *cat = strchr(pcfg, '\t'); if (cat) *cat++ = 0;
            char *stem = cat ? strchr(cat, '\t') : NULL; if (stem) *stem++ = 0;
            char full_cfg[512];
            snprintf(full_cfg, sizeof full_cfg, "%s/%s", usb, pcfg);
            if (access(full_cfg, R_OK)) continue;
            Item *it = calloc(1, sizeof(Item));
            it->name = strdup(name);
            it->file = strdup(stem && *stem ? stem : name);
            it->path = strdup(full_cfg);
            it->slave = strdup(slave);
            it->source = strdup(pack);
            it->type = T_WHD;
            it->cat = (cat && (*cat == 'D' || *cat == 'd')) ? C_DEMO :
                      (cat && (*cat == 'P' || *cat == 'p')) ? C_APP : C_GAME;
            if (it->cat == C_GAME &&
                (strcasestr(slave, "WHD/D/") || strcasestr(slave, "WHD/N/") || strcasestr(slave, "Demo/")))
                it->cat = C_DEMO;
            add_item(it);
            added++;
        }
        free(txt);
        log_msg("paczka %s: +%d pozycji", pack, added);
    }
    closedir(d);
}

static void scan_tree(const char *usb, const char *rel, const char *sub, int def_cat, int depth) {
    char dpath[512];
    snprintf(dpath, sizeof dpath, "%s/%s", usb, rel);
    DIR *d = opendir(dpath);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && g_nall < MAX_ITEMS) {
        if (e->d_name[0] == '.') continue;
        if (depth > 0) { /* np. Demos/demos/ */
            char sp[512]; struct stat st;
            snprintf(sp, sizeof sp, "%s/%s", rel, e->d_name);
            char fp[1024]; snprintf(fp, sizeof fp, "%s/%s", usb, sp);
            if (!stat(fp, &st) && S_ISDIR(st.st_mode)) { scan_tree(usb, sp, sub, def_cat, depth - 1); continue; }
        }
        const char *ext = strrchr(e->d_name, '.');
        if (!ext) continue;
        int t = -1;
        if (!strcasecmp(ext, ".hdf")) t = T_HDF;
        else if (!strcasecmp(ext, ".adf")) t = T_ADF;
        else if (!strcasecmp(ext, ".lha")) t = T_WHD;
        if (t < 0) continue;
        Item *it = calloc(1, sizeof(Item));
        size_t slen = (size_t)(ext - e->d_name);
        char stem[256];
        if (slen >= sizeof stem) slen = sizeof stem - 1;
        memcpy(stem, e->d_name, slen);
        stem[slen] = 0;
        it->name = strdup(stem);
        it->file = strdup(stem);
        char full[512];
        snprintf(full, sizeof full, "%s/%s", dpath, e->d_name);
        it->path = strdup(full);
        it->source = strdup(sub);
        it->type = t;
        it->cat = def_cat;
        add_item(it);
    }
    closedir(d);
}

static void scan_dir(const char *usb, const char *sub, int def_cat) {
    scan_tree(usb, sub, sub, def_cat, 2);
}

static void load_favourites(void) {
    if (!*g_usb) return;
    char p[512];
    snprintf(p, sizeof p, "%s/HybridOS/favourites.txt", g_usb);
    char *txt = read_file_alloc(p, 1 << 20, NULL);
    if (!txt) return;
    for (char *ln = strtok(txt, "\r\n"); ln; ln = strtok(NULL, "\r\n")) {
        char *tab = strchr(ln, '\t');
        if (tab) {
            *tab++ = 0;
            for (int i = 0; i < g_nall; i++) {
                if (!strcmp(g_all[i]->name, tab) && g_all[i]->source && !strcasecmp(g_all[i]->source, ln)) {
                    g_all[i]->fav = 1;
                    break;
                }
            }
        } else {
            for (int i = 0; i < g_nall; i++) {
                if (!strcmp(g_all[i]->name, ln)) {
                    g_all[i]->fav = 1;
                    break;
                }
            }
        }
    }
    free(txt);
}

static void save_favourites(void) {
    if (!*g_usb) return;
    char p[512];
    snprintf(p, sizeof p, "%s/HybridOS/favourites.txt", g_usb);
    FILE *f = atomic_open(p);
    if (!f) return;
    for (int i = 0; i < g_nall; i++) {
        if (g_all[i]->fav) {
            if (g_all[i]->source && *g_all[i]->source)
                fprintf(f, "%s\t%s\n", g_all[i]->source, g_all[i]->name);
            else
                fprintf(f, "%s\n", g_all[i]->name);
        }
    }
    atomic_close(f, p);
}

static void clear_cover_cache(void);
static void free_loaded_data(void) {
    clear_cover_cache();
    for (int i = 0; i < g_nall; i++) {
        Item *it = g_all[i];
        if (!it) continue;
        free(it->name); free(it->file); free(it->path); free(it->slave);
        free(it->source); free(it->arch); free(it->genre); free(it->pub);
        free(it->about); free(it->cover);
        free(it);
        g_all[i] = NULL;
    }
    g_nall = 0;
    g_nview = 0;
    g_sel = 0;
    free(g_meta); g_meta = NULL; g_nmeta = 0;
    free(g_meta_buf); g_meta_buf = NULL;
    for (int i = 0; i < g_ncov; i++) {
        free(g_cov[i].key);
        free(g_cov[i].path);
    }
    free(g_cov); g_cov = NULL; g_ncov = 0;
    for (int i = 0; i < g_nalias; i++) { free(g_alias[i].key); free(g_alias[i].path); }
    free(g_alias); g_alias = NULL; g_nalias = 0;
    g_usb[0] = 0;
}

static void save_scan_report(void) {
    if (!*g_usb) return;
    char p[512];
    snprintf(p, sizeof p, "%s/HybridOS/packs_detected.txt", g_usb);
    FILE *f = fopen(p, "w");
    if (!f) return;
    int n_ags = 0, n_amm = 0, n_av = 0, n_dem = 0, n_oth = 0;
    for (int i = 0; i < g_nall; i++) {
        const char *s = g_all[i]->source ? g_all[i]->source : "";
        if (!strcasecmp(s, "AGS")) n_ags++;
        else if (!strcasecmp(s, "AMiNIMiga")) n_amm++;
        else if (!strcasecmp(s, "AmigaVision")) n_av++;
        else if (!strcasecmp(s, "Demos")) n_dem++;
        else n_oth++;
    }
    fprintf(f, "TOTAL=%d\nCOVERS=%d\nMETADATA=%d\nAGS=%d\nAMiNIMiga=%d\nAmigaVision=%d\nDemos=%d\nOther=%d\n",
            g_nall, g_ncov, g_nmeta, n_ags, n_amm, n_av, n_dem, n_oth);
    fclose(f);
}

static void rescan_usb(void);
static void load_my_filters(void);

static int count_files_in_dir(const char *dir);
static void find_usb_and_load(void) {
    const char *env_usb = getenv("HYBRIDOS_USB");
    if (env_usb && !access(env_usb, R_OK)) {
        snprintf(g_usb, sizeof g_usb, "%s", env_usb);
    } else {
        for (int u = 0; u < 4; u++) {
            char cand[256], test[300];
            snprintf(cand, sizeof cand, "%s/usb%d", g_mnt, u);
            snprintf(test, sizeof test, "%s/HybridOS", cand);
            struct stat st;
            if (!stat(test, &st) && S_ISDIR(st.st_mode)) {
                snprintf(g_usb, sizeof g_usb, "%s", cand);
                break;
            }
        }
        if (!*g_usb) {
            DIR *md = opendir(g_mnt);
            if (md) {
                struct dirent *de;
                while ((de = readdir(md)) != NULL) {
                    if (de->d_name[0] == '.') continue;
                    char cand[320], test[360];
                    snprintf(cand, sizeof cand, "%s/%s", g_mnt, de->d_name);
                    snprintf(test, sizeof test, "%s/HybridOS", cand);
                    struct stat st;
                    if (!stat(test, &st) && S_ISDIR(st.st_mode)) { snprintf(g_usb, sizeof g_usb, "%s", cand); break; }
                }
                closedir(md);
            }
        }
    }
    if (!*g_usb) { log_msg("Nie znaleziono USB z HybridOS/"); return; }
    log_msg("USB: %s", g_usb);
    {
        char em[512]; snprintf(em, sizeof em, "%s/HybridOS/emu_mode.txt", g_usb);
        char *et = read_file_alloc(em, 64, NULL);
        if (et) { g_use_full_emu = (strstr(et, "full") != NULL); free(et); }
        if (g_use_full_emu && !have_full()) g_use_full_emu = 0;
    }
    load_metadata(g_usb);
    load_covers_dir("/tmp/covers_amiga");
    char tar_cov[512];
    snprintf(tar_cov, sizeof tar_cov, "%s/HybridOS/covers_ags.tar", g_usb);
    load_covers_tar(tar_cov);
    char alt_cov[512];
    snprintf(alt_cov, sizeof alt_cov, "%s/HybridOS/covers", g_usb);
    load_covers_dir(alt_cov);
    snprintf(alt_cov, sizeof alt_cov, "%s/Covers", g_usb);
    load_covers_dir(alt_cov);
    snprintf(alt_cov, sizeof alt_cov, "%s/AGS/SHARED", g_usb);
    load_covers_dir(alt_cov);
    scan_dir(g_usb, "Demos", C_DEMO);
    scan_dir(g_usb, "Games", C_GAME);
    scan_dir(g_usb, "WHDLoad", C_GAME);
    scan_dir(g_usb, "ADF", C_GAME);
    scan_dir(g_usb, "Programs", C_APP);
    load_pack_indices(g_usb);
    load_favourites();
    load_my_filters();
    load_game_profiles(g_usb); /* zapisane ustawienia gier - inaczej gina po restarcie */
    apply_db_overrides(g_usb);
    save_scan_report();
    log_msg("Razem wczytano: %d pozycji", g_nall);
}

/* ---------- Wielokrotne filtry (AND) i sortowanie ---------- */
static int item_is_060(const Item *it);
static void rebuild_view(void);

/* Opis filtra dla czlowieka: "-AGA" to "bez AGA" */
static const char *filter_label(const char *tag, char *b, size_t n) {
    if (tag[0] == '-' && tag[1]) snprintf(b, n, "bez %s", tag + 1); else snprintf(b, n, "%s", tag);
    return b;
}

static int has_filter(const char *tag) {
    for (int i = 0; i < g_nfilters; i++) if (!strcasecmp(g_filters[i], tag)) return 1;
    return 0;
}

static void toggle_filter(const char *tag) {
    for (int i = 0; i < g_nfilters; i++) {
        if (!strcasecmp(g_filters[i], tag)) {
            for (int j = i; j < g_nfilters - 1; j++) strcpy(g_filters[j], g_filters[j + 1]);
            g_nfilters--;
            return;
        }
    }
    if (g_nfilters < MAX_FILTERS) snprintf(g_filters[g_nfilters++], sizeof g_filters[0], "%s", tag);
}

static void add_search_tokens(const char *text) {
    char buf[64];
    snprintf(buf, sizeof buf, "%s", text);
    for (char *tok = strtok(buf, " \t,;+"); tok; tok = strtok(NULL, " \t,;+")) {
        if (*tok && !has_filter(tok) && g_nfilters < MAX_FILTERS)
            snprintf(g_filters[g_nfilters++], sizeof g_filters[0], "%s", tok);
    }
}

static int has_word_ci(const char *hay, const char *word) {
    if (!hay || !word || !*word) return 0;
    size_t wl = strlen(word);
    for (const char *p = hay; *p; p++) {
        if (strncasecmp(p, word, wl) == 0) {
            int before_ok = (p == hay) || !isalnum((unsigned char)p[-1]);
            int after_ok  = !isalnum((unsigned char)p[wl]);
            if (before_ok && after_ok) return 1;
        }
    }
    return 0;
}

static void draw_wrapped(int x, int y, const char *s, int sc, uint32_t col, int max_w, int max_lines) {
    if (!s || !*s) return;
    int max_chars = max_w / (6 * sc);
    if (max_chars < 8) max_chars = 8;
    const char *p = s;
    for (int ln = 0; ln < max_lines && *p; ln++) {
        while (*p == ' ') p++;
        if (!*p) break;
        int len = (int)strlen(p);
        if (len > max_chars) {
            int cut = max_chars;
            while (cut > 0 && p[cut] != ' ') cut--;
            if (cut == 0) cut = max_chars;
            len = cut;
        }
        char buf[128];
        if (len >= (int)sizeof buf) len = (int)sizeof buf - 1;
        memcpy(buf, p, (size_t)len);
        buf[len] = 0;
        draw_text(x, y + ln * (7 * sc + 6), buf, sc, col, max_w);
        p += len;
    }
}

static int match_tag(const Item *it, const char *tag) {
    if (tag[0] == '-' && tag[1]) return !match_tag(it, tag + 1);
    if (!strcmp(tag, "060")) return item_is_060(it);
    if (!strcasecmp(tag, "WHD")) return it->type == T_WHD;
    if (!strcasecmp(tag, "LHA")) return it->type == T_WHD && !it->slave;
    if (!strcasecmp(tag, "HDF")) return it->type == T_HDF;
    if (!strcasecmp(tag, "ADF")) return it->type == T_ADF;
    if (!strcasecmp(tag, "Ulubione")) return it->fav;
    if (!strcasecmp(tag, "demo")) return it->cat == C_DEMO;
    if (!strcasecmp(tag, "demos")) return it->cat == C_DEMO || (it->source && !strcasecmp(it->source, "Demos"));
    if (!strcasecmp(tag, "game") || !strcasecmp(tag, "games")) return it->cat == C_GAME;
    if (!strcasecmp(tag, "app") || !strcasecmp(tag, "apps")) return it->cat == C_APP;
    if (!strcasecmp(tag, "80s")) return it->year >= 1980 && it->year <= 1989;
    if (!strcasecmp(tag, "90s")) return it->year >= 1990 && it->year <= 1999;
    if (!strcasecmp(tag, "2000s")) return it->year >= 2000 && it->year <= 2009;
    if (!strcasecmp(tag, "2010s")) return it->year >= 2010 && it->year <= 2019;
    if (!strcasecmp(tag, "2020s")) return it->year >= 2020;
    if (!strcasecmp(tag, "A500") || !strcasecmp(tag, "A600") || !strcasecmp(tag, "A1200") ||
        !strcasecmp(tag, "A4000") || !strcasecmp(tag, "CD32"))
        return it->arch && !strcasecmp(it->arch, tag);
    if (!strcasecmp(tag, "AGA"))
        return (it->arch && (!strcasecmp(it->arch, "A1200") || !strcasecmp(it->arch, "A4000") || !strcasecmp(it->arch, "CD32"))) ||
               has_word_ci(it->genre, "AGA") || has_word_ci(it->name, "AGA");
    if (!strcasecmp(tag, "AGS") || !strcasecmp(tag, "AMiNIMiga") || !strcasecmp(tag, "AmigaVision"))
        return it->source && !strcasecmp(it->source, tag);
    if (strlen(tag) == 4 && isdigit((unsigned char)tag[0]) && isdigit((unsigned char)tag[1]) &&
        isdigit((unsigned char)tag[2]) && isdigit((unsigned char)tag[3])) {
        int y = atoi(tag);
        return it->year == y || strstr(it->name, tag) != NULL;
    }
    return strcasestr(it->name, tag) ||
           (it->pub && strcasestr(it->pub, tag)) ||
           (it->genre && strcasestr(it->genre, tag)) ||
           (it->source && strcasestr(it->source, tag));
}

static int item_cmp(const void *a, const void *b) {
    const Item *x = *(const Item *const *)a;
    const Item *y = *(const Item *const *)b;
    if (g_sort == SORT_ZA) return strcasecmp(y->name, x->name);
    if (g_sort == SORT_YR_NEW) {
        if (x->year != y->year) return (y->year ? y->year : 0) - (x->year ? x->year : 0);
        return strcasecmp(x->name, y->name);
    }
    if (g_sort == SORT_YR_OLD) {
        int ax = x->year ? x->year : 9999;
        int ay = y->year ? y->year : 9999;
        if (ax != ay) return ax - ay;
        return strcasecmp(x->name, y->name);
    }
    if (g_sort == SORT_PACK) {
        int c = strcasecmp(x->source ? x->source : "", y->source ? y->source : "");
        return c ? c : strcasecmp(x->name, y->name);
    }
    return strcasecmp(x->name, y->name);
}

static void rebuild_view(void) {
    const Item *keep = g_nview > 0 && g_sel < g_nview ? g_view[g_sel] : NULL;
    char live_buf[32];
    char *live_toks[8];
    int nlive = 0;
    if (g_page == PAGE_SEARCH && g_search[0]) {
        snprintf(live_buf, sizeof live_buf, "%s", g_search);
        for (char *t = strtok(live_buf, " \t"); t && nlive < 8; t = strtok(NULL, " \t")) {
            if (*t) live_toks[nlive++] = t;
        }
    }
    g_nview = 0;
    for (int i = 0; i < g_nall; i++) {
        Item *it = g_all[i];
        if (g_tab == TAB_FAV && !it->fav) continue;
        if (g_tab == TAB_GAMES && it->cat != C_GAME) continue;
        if (g_tab == TAB_DEMOS && it->cat != C_DEMO) continue;
        if (g_tab == TAB_APPS && it->cat != C_APP) continue;
        if (g_tab == TAB_WHD && it->type != T_WHD) continue;
        if (g_tab == TAB_LHA && (it->type != T_WHD || it->slave)) continue;
        if (g_tab == TAB_ADF && it->type != T_ADF) continue;
        if (g_tab == TAB_HDF && it->type != T_HDF) continue;
        int ok = 1;
        for (int f = 0; f < g_nfilters; f++) {
            if (!match_tag(it, g_filters[f])) { ok = 0; break; }
        }
        if (ok) {
            for (int f = 0; f < nlive; f++) {
                if (!match_tag(it, live_toks[f])) { ok = 0; break; }
            }
        }
        if (ok) g_view[g_nview++] = it;
    }
    if (g_nview > 1) qsort(g_view, (size_t)g_nview, sizeof(Item *), item_cmp);
    g_sel = 0;
    if (keep) {
        for (int i = 0; i < g_nview; i++) if (g_view[i] == keep) { g_sel = i; break; }
    }
}

/* ---------- Bezposredni start pojedynczego .slave z paczki PFS3/PDS3 ---------- */
static int copy_state(const char *from, const char *to) {
    char tmp[700], buf[65536]; size_t n; int ok = 1;
    FILE *a = fopen(from, "rb"); if (!a) return 0;
    snprintf(tmp, sizeof tmp, "%s.tmp", to);
    FILE *b = fopen(tmp, "wb"); if (!b) { fclose(a); return 0; }
    while ((n = fread(buf, 1, sizeof buf, a)) > 0) if (fwrite(buf, 1, n, b) != n) { ok = 0; break; }
    if (ferror(a)) ok = 0;
    fclose(a);
    if (fclose(b)) ok = 0;
    if (ok && rename(tmp, to)) ok = 0;
    if (!ok) unlink(tmp);
    return ok;
}

static int prepare_pack_slave(const Item *it, char *out_cfg) {
    char *pack_txt = read_file_alloc(it->path, 256 << 10, NULL);
    if (!pack_txt) { show_toast("Brak pliku .cfg paczki"); return 0; }

    /* Wyznacz katalog paczki (dla wzglednych sciezek np. AmigaVision.rom) */
    char pack_dir[512];
    snprintf(pack_dir, sizeof pack_dir, "%s", it->path);
    char *sl = strrchr(pack_dir, '/');
    if (sl) *sl = 0;

    /* Wyciągnij kickstart_rom_file z .cfg paczki, jesli istnieje */
    char kick_line[512] = "";
    char *kp = strstr(pack_txt, "kickstart_rom_file=");
    if (kp) {
        kp += strlen("kickstart_rom_file=");
        char *ke = strpbrk(kp, "\r\n");
        size_t kl = ke ? (size_t)(ke - kp) : strlen(kp);
        if (kl > 0 && kl < sizeof kick_line - 1) {
            memcpy(kick_line, kp, kl);
            kick_line[kl] = 0;
        }
    }

    /* Wyznacz katalog slave na AmigaDOS:
       - jesli konczy sie na ".slave", rozdziel na katalog i plik
       - jesli to sam katalog (z indeksu 0..Z), wyszukaj prawdziwy #?.slave w srodku! */
    char slave_dir[512];
    char slave_name[160] = "";
    snprintf(slave_dir, sizeof slave_dir, "%s", it->slave);
    size_t slen = strlen(slave_dir);
    if (slen > 6 && !strcasecmp(slave_dir + slen - 6, ".slave")) {
        char *ssl = strrchr(slave_dir, '/');
        if (ssl) {
            snprintf(slave_name, sizeof slave_name, "%s", ssl + 1);
            *ssl = 0;
        }
    }

    char boot_dir[512], s_dir[540], seq[580];
    snprintf(boot_dir, sizeof boot_dir, "%s/pboot", g_here);
    snprintf(s_dir, sizeof s_dir, "%s/S", boot_dir);
    snprintf(seq, sizeof seq, "%s/Startup-Sequence", s_dir);
    mkdir(g_here, 0755);
    mkdir(boot_dir, 0755);
    mkdir(s_dir, 0755);

    /* WHDLoad: HybridOS/WHDLoad (wlasny, np. nowszy), potem z paczki Retro Games; dopiero na koncu ten z paczki gry */
    char whd_src[600], whd_dst[580], whd_c[540];
    const char *whd = "WHDLoad";
    snprintf(whd_c, sizeof whd_c, "%s/C", boot_dir);
    snprintf(whd_dst, sizeof whd_dst, "%s/WHDLoad", whd_c);
    mkdir(whd_c, 0755);
    unlink(whd_dst);
    snprintf(whd_src, sizeof whd_src, "%s/HybridOS/WHDLoad", g_usb);
    if (access(whd_src, R_OK)) snprintf(whd_src, sizeof whd_src, "%s/THEA1200/whdboot/WHDLoad", g_usb);
    if (copy_state(whd_src, whd_dst)) whd = "SYS:C/WHDLoad";
    log_msg("whdload: %s", whd[0] == 'S' ? whd_src : "z paczki gry");

    FILE *sf = fopen(seq, "w");
    if (!sf) { free(pack_txt); return 0; }
    fprintf(sf,
        "FailAt 21\n"
        "If EXISTS DH0:C\n"
        "  DH0:C/Assign C: DH0:C >NIL:\n"
        "  "
        "EndIf\n"
        "If EXISTS DH0:C/MakeDir\n"
        "  If NOT EXISTS RAM:T\n"
        "    DH0:C/MakeDir RAM:T >NIL:\n"
        "  EndIf\n"
        "  If NOT EXISTS RAM:ENV\n"
        "    DH0:C/MakeDir RAM:ENV >NIL:\n"
        "  EndIf\n"
        "EndIf\n"
        "If EXISTS RAM:ENV\n"
        "  DH0:C/Assign ENV: RAM:ENV >NIL:\n"
        "Else\n"
        "  DH0:C/Assign ENV: RAM: >NIL:\n"
        "EndIf\n"
        "If EXISTS RAM:T\n"
        "  DH0:C/Assign T: RAM:T >NIL:\n"
        "Else\n"
        "  DH0:C/Assign T: RAM: >NIL:\n"
        "EndIf\n"
        "If EXISTS DH0:System\n"
        "  DH0:C/Path DH0:System ADD >NIL:\n"
        "EndIf\n"
        "If EXISTS DH0:Libs\n"
        "  DH0:C/Assign LIBS: DH0:Libs >NIL:\n"
        "EndIf\n"
        "If EXISTS DH0:Devs\n"
        "  DH0:C/Assign DEVS: DH0:Devs >NIL:\n"
        "EndIf\n"
        "If EXISTS DH0:L\n"
        "  DH0:C/Assign L: DH0:L >NIL:\n"
        "EndIf\n"
        "CD \"%s\"\n",
        slave_dir);
    if (*slave_name) {
        fprintf(sf,
            "If EXISTS \"%s\"\n"
            "  %s \"%s\" Preload\n"
            "Else\n"
            "  DH0:C/List PAT=\"#?.slave\" FILES LFORMAT=\"%s *\"%%n*\" Preload\" >RAM:run_slv.sh\n"
            "  DH0:C/Execute RAM:run_slv.sh\n"
            "EndIf\n",
            slave_name, whd, slave_name, whd);
    } else {
        fprintf(sf,
            "DH0:C/List PAT=\"#?.slave\" FILES LFORMAT=\"%s *\"%%n*\" Preload\" >RAM:run_slv.sh\n"
            "DH0:C/Execute RAM:run_slv.sh\n", whd);
    }
    fclose(sf);

    /* Zapisz game.cfg: tylko czyste dyski paczki (bez duplikatow chipset/RAM/ntsc) */
    int has_chip = 0, has_fast = 0, has_cpu = 0, pack_z3 = 0;
    char pack_fpu[32] = "";
    FILE *cf = fopen(out_cfg, "w");
    if (!cf) { free(pack_txt); return 0; }
    /* CPU z ustawien paczki tylko dla demek i 060: paczka (np. AMiNIMiga) ma 68040 dla wlasnego systemu,
       a gry startuja z naszego HBOOT i chodza na zwyklym A1200 */
    int keep_cpu = it->cat == C_DEMO || (it->name && strcasestr(it->name, "060")) ||
                   (it->slave && strcasestr(it->slave, "060"));
    for (char *ln = strtok(pack_txt, "\r\n"); ln; ln = strtok(NULL, "\r\n")) {
        if (!strncmp(ln, "hardfile2=", 10) || !strncmp(ln, "filesystem2=", 12)) {
            fprintf(cf, "%s\n", ln);
        } else if (!strncmp(ln, "cpu_model=", 10)) {
            if (keep_cpu) { fprintf(cf, "%s\n", ln); has_cpu = 1; }
        } else if (keep_cpu && !strncmp(ln, "fpu_model=", 10)) {
            snprintf(pack_fpu, sizeof pack_fpu, "%s", ln);
        } else if (!strncmp(ln, "chipmem_size=", 13)) {
            int v = atoi(ln + 13);
            fprintf(cf, "chipmem_size=%d\n", (v < 4 || v > 8) ? 4 : v); has_chip = 1;
        } else if (!strncmp(ln, "fastmem_size=", 13)) {
            int v = atoi(ln + 13);
            fprintf(cf, "fastmem_size=%d\n", v < 8 ? 8 : v); has_fast = 1;
        } else if (!strncmp(ln, "z3mem_size=", 11)) {
            int v = atoi(ln + 11);
            if (v > pack_z3) pack_z3 = v;
        }
    }
    int is_060 = (it->name && strcasestr(it->name, "060")) ||
                 (it->slave && strcasestr(it->slave, "060"));
    int is_demo_ce = (it->cat == C_DEMO && !is_060 && it->name &&
                      (strcasestr(it->name, "StateOfTheArt") || strcasestr(it->name, "State Of The Art") ||
                       strcasestr(it->name, "DesertDream") || strcasestr(it->name, "Desert Dream") ||
                       strcasestr(it->name, "Hardwired") || strcasestr(it->name, "Arte") ||
                       strcasestr(it->name, "Enigma") || strcasestr(it->name, "JesusOnEs") ||
                       strcasestr(it->name, "Jesus On Es")));
    if (is_060) fprintf(cf, "cpu_model=68040\ncpu_compatible=false\n");
    else if (!has_cpu) fprintf(cf, "cpu_model=68020\n");
    if (!has_chip) fprintf(cf, "chipmem_size=4\n");
    if (!has_fast) fprintf(cf, "fastmem_size=8\n");
    if (*pack_fpu) fprintf(cf, "%s\n", pack_fpu);

    /* Wybierz pewny, istniejacy Kickstart (CD32 / kick40068.A1200) */
    int is_cd32 = (it->name && strcasestr(it->name, "CD32")) ||
                  (it->slave && strcasestr(it->slave, "CD32")) ||
                  (it->arch && !strcasecmp(it->arch, "CD32"));
    char kick_ext[512] = "";
    char kick_path[512] = "/usr/share/amiberry/kickstarts/kick40068.A1200";
    if (is_cd32) {
        /* najpierw Kickstarty konsoli, potem wlasne z pendrive */
        const char *kd[2] = { "/usr/share/amiberry/kickstarts", NULL };
        char usbd[512]; snprintf(usbd, sizeof usbd, "%s/THEA1200/Kickstarts", g_usb); kd[1] = usbd;
        for (int k = 1; k >= 0; k--) { /* konsola nadpisuje pendrive */
            char p[600];
            snprintf(p, sizeof p, "%s/kick40060.CD32", kd[k]);
            if (!access(p, R_OK)) snprintf(kick_path, sizeof kick_path, "%s", p);
            snprintf(p, sizeof p, "%s/kick40060.CD32_EXT", kd[k]);
            if (!access(p, R_OK)) snprintf(kick_ext, sizeof kick_ext, "%s", p);
        }
    } else if (access(kick_path, R_OK)) {
        char usbk[512]; snprintf(usbk, sizeof usbk, "%s/THEA1200/Kickstarts/kick40068.A1200", g_usb);
        if (!access(usbk, R_OK)) snprintf(kick_path, sizeof kick_path, "%s", usbk);
    }
    /* Opcjonalnie odczytaj profil gry z whdload_db.xml (11 454 gier Amiberry) */
    char db_cs[16] = "", db_p0[16] = "", db_p1[16] = "", db_ntsc[16] = "", db_blit[16] = "", db_fc[16] = "";
    int db_z3 = 0, db_loaded = 0;
    char db_path[512];
    snprintf(db_path, sizeof db_path, "%s/THEA1200/whdboot/game-data/whdload_db.xml", g_usb);
    if (access(db_path, R_OK)) snprintf(db_path, sizeof db_path, "%s/HybridOS/whdload_db.xml.bak", g_usb);
    int db_cpu = 0, db_exact = 0, db_jit = 0;
    char *xml = read_file_alloc(db_path, 24 << 20, NULL);
    if (xml) {
        /* 1. po katalogu gry (<subpath>), 2. po nazwie archiwum (stare dopasowanie) */
        const char *dir = strrchr(slave_dir, '/');
        dir = dir ? dir + 1 : slave_dir;
        char tag[300];
        snprintf(tag, sizeof tag, "<subpath>%s</subpath>", dir);
        char *hit = strcasestr(xml, tag);
        if (!hit) {
            char want_k[64], want_kb[64];
            norm_key(it->name, want_k, sizeof want_k);
            norm_key_base(it->name, want_kb, sizeof want_kb);
            for (char *g = strstr(xml, "<game "); g && !hit; g = strstr(g + 6, "<game ")) {
                char *fp = strstr(g, "filename=\"");
                char *fe = fp ? strchr(fp + 10, '"') : NULL;
                if (!fe) break;
                char fn[160], fk[64], fkb[64];
                snprintf(fn, sizeof fn, "%.*s", (int)(fe - fp - 10), fp + 10);
                norm_key(fn, fk, sizeof fk);
                norm_key_base(fn, fkb, sizeof fkb);
                if ((want_k[0] && !strcmp(fk, want_k)) || (strlen(want_kb) >= 3 && !strcmp(fkb, want_kb))) hit = g;
            }
        }
        char *end = hit ? strstr(hit, "</game>") : NULL;
        char *hw = hit ? strstr(hit, "<hardware>") : NULL;
        char *he = hw ? strstr(hw, "</hardware>") : NULL;
        if (hw && he && end && he < end) {
            db_loaded = 1;
            *he = 0;
            for (char *line = strtok(hw, "\r\n"); line; line = strtok(NULL, "\r\n")) {
                char *eq = strchr(line, '=');
                if (!eq) continue;
                *eq = 0;
                char *k = line; while (*k == ' ' || *k == '\t') k++;
                char *v = eq + 1;
                if (!strcasecmp(k, "CHIPSET")) snprintf(db_cs, sizeof db_cs, "%s", v);
                else if (!strcasecmp(k, "PORT0")) snprintf(db_p0, sizeof db_p0, "%s", v);
                else if (!strcasecmp(k, "PORT1")) snprintf(db_p1, sizeof db_p1, "%s", v);
                else if (!strcasecmp(k, "NTSC")) snprintf(db_ntsc, sizeof db_ntsc, "%s", v);
                else if (!strcasecmp(k, "BLITTER")) snprintf(db_blit, sizeof db_blit, "%s", v);
                else if (!strcasecmp(k, "FAST_COPPER")) snprintf(db_fc, sizeof db_fc, "%s", v);
                else if (!strcasecmp(k, "Z3_RAM")) db_z3 = atoi(v);
                else if (!strcasecmp(k, "CPU")) db_cpu = atoi(v);
                else if (!strcasecmp(k, "JIT")) db_jit = !strncasecmp(v, "TRUE", 4);
                else if (!strcasecmp(k, "CPU_EXACT") || !strcasecmp(k, "CPU_COMPATIBLE")) db_exact |= !strncasecmp(v, "TRUE", 4);
            }
        }
        free(xml);
    }

    int z3_final = db_z3 > pack_z3 ? db_z3 : pack_z3;
    if (z3_final < 64) z3_final = 64;
    const char *cs_final = *db_cs ? db_cs : "aga";
    log_msg("launch slave %s (db=%d cs=%s p0=%s p1=%s kick=%s ram=4C+8F+%dZ3)",
            it->slave, db_loaded, cs_final, *db_p0 ? db_p0 : "-", *db_p1 ? db_p1 : "-", kick_path, z3_final);
    fprintf(cf, "kickstart_rom_file=%s\n", kick_path);
    if (*kick_ext) fprintf(cf, "kickstart_ext_rom_file=%s\n", kick_ext);
    fprintf(cf, "chipset=%s\nz3mem_size=%d\nz3mem_start=0x40000000\n",
            !strcasecmp(cs_final, "AGA") ? "aga" : !strcasecmp(cs_final, "ECS") ? "ecs_agnus" : "aga", z3_final);
    if (!strcasecmp(db_ntsc, "TRUE")) fprintf(cf, "ntsc=true\n");
    if (db_cpu >= 68000 && !is_060) fprintf(cf, "cpu_model=%d\n", db_cpu);
    if (db_exact && !is_060) fprintf(cf, "cpu_compatible=true\n");
    if (!strcasecmp(db_p0, "CD32")) fprintf(cf, "joyport0mode=cd32joy\n");
    if (!strcasecmp(db_p1, "CD32") || is_cd32) {
        fprintf(cf,
            "joyport1=joy0\n"
            "joyport1mode=cd32joy\n"
            "manhattan.joyport1_is_default=false\n"
            "joyport1_amiberry_custom_none_dpup=Joy2 Up\n"
            "joyport1_amiberry_custom_none_dpdown=Joy2 Down\n"
            "joyport1_amiberry_custom_none_dpleft=Joy2 Left\n"
            "joyport1_amiberry_custom_none_dpright=Joy2 Right\n"
            "joyport1_amiberry_custom_none_a=Joy2 CD32 Red\n"
            "joyport1_amiberry_custom_none_b=Joy2 CD32 Blue\n"
            "joyport1_amiberry_custom_none_x=Joy2 CD32 Green\n"
            "joyport1_amiberry_custom_none_y=Joy2 CD32 Yellow\n"
            "joyport1_amiberry_custom_none_leftshoulder=Joy2 CD32 RWD\n"
            "joyport1_amiberry_custom_none_rightshoulder=Joy2 CD32 FFW\n");
    } else if (!strcasecmp(db_p1, "JOY")) {
        fprintf(cf, "joyport1=joy0\njoyport1mode=djoy\n");
    }
    fprintf(cf,
        "cpu_speed=max\ncachesize=%d\namiberry.force_jit=%s\n"
        "%s"
        "blitter_cycle_exact=%s\nimmediate_blits=%s\nwaiting_blits=%s\nfast_copper=%s\n"
        "gfx_linemode=none\namiberry.gfx_auto_crop=true\namiberry.joyport_allow_quit=true\namiberry.open_gui=F10\n"
        "sound_output=normal\nsound_max_buff=16384\n"
        "filesystem2=ro,HBOOT0:HBOOT:%s,10\n",
        (is_060 || (db_jit && !db_exact)) ? 16384 : 0,
        (is_060 || (db_jit && !db_exact)) ? "true" : "false",
        is_demo_ce ? "cpu_compatible=true\n" : "",
        is_demo_ce ? "true" : "false",
        is_demo_ce ? "false" : (!strcasecmp(db_blit, "IMMEDIATE") ? "true" : "false"),
        is_demo_ce ? "automatic" : "disabled",
        is_demo_ce ? "false" : (!strcasecmp(db_fc, "TRUE") ? "true" : "false"),
        boot_dir);
    fclose(cf);
    free(pack_txt);
    (void)pack_dir;
    (void)kick_line;
    return 1;
}

/* STOCK (sprawdzone w emulatorze): nie ma rdzenia cycle-exact, wiec takie linie wywalaja emulator;
   Zorro III dziala tylko przy adresowaniu 32-bit, a od 64 MB konczy sie bledem - limit 32 MB.
   want_z3: uzytkownik sam wybral Zorro III w edytorze. */
static void stock_fix(const char *cfg, int want_z3) {
    char *txt = read_file_alloc(cfg, 256 << 10, NULL);
    FILE *f = txt ? fopen(cfg, "w") : NULL;
    if (!f) { free(txt); return; }
    int cpu = 68020, z3 = 0;
    for (char *ln = strtok(txt, "\r\n"); ln; ln = strtok(NULL, "\r\n")) {
        if (!strncmp(ln, "cycle_exact=true", 16) || !strncmp(ln, "cpu_cycle_exact=true", 20)) continue;
        if (!strncmp(ln, "cpu_model=", 10)) cpu = atoi(ln + 10);
        else if (!strncmp(ln, "z3mem_size=", 11)) z3 = atoi(ln + 11);
        fprintf(f, "%s\n", ln);
    }
    if (want_z3 && z3 > 0 && cpu >= 68020) fputs("cpu_24bit_addressing=false\n", f);
    if (z3 > 32) fputs("z3mem_size=32\n", f); /* kazde zrodlo: baza, paczka, .cfg przy grze, edytor */
    fclose(f);
    free(txt);
}

/* ---------- Uruchamianie Amiberry ---------- */
/* Amiberry/WinUAE: kazda linia cpu_model= zeruje FPU, wiec na koncu configu przywracamy je. */
static void keep_fpu(const char *cfg) {
    FILE *f = fopen(cfg, "r");
    if (!f) return;
    char ln[512]; int cpu = 0, fpu = 0;
    while (fgets(ln, sizeof ln, f)) {
        if (!strncmp(ln, "cpu_model=", 10)) cpu = atoi(ln + 10);
        else if (!strncmp(ln, "fpu_model=", 10)) fpu = atoi(ln + 10);
    }
    fclose(f);
    if (cpu >= 68040) fpu = cpu;
    else if (cpu < 68020) fpu = 0;
    if (!fpu || !(f = fopen(cfg, "a"))) return;
    fprintf(f, "\nfpu_model=%d\n", fpu);
    if (cpu >= 68040) fprintf(f, "cpu_no_unimplemented=false\nfpu_no_unimplemented=false\ncpu_24bit_addressing=false\n");
    fclose(f);
}

/* Demo z cpu_model=68060 (ostatnia linia wygrywa) idzie przez run060.sh: 64-bit Amiberry 8 */
static int cfg_wants_060(const char *cfg) {
    char *b = read_file_alloc(cfg, 256 << 10, NULL), *p;
    int w = 0;
    if (!b) return 0;
    for (p = b; p; p = strchr(p, '\n'), p = p ? p + 1 : NULL)
        if (!strncmp(p, "cpu_model=", 10)) w = !strncmp(p + 10, "68060", 5);
    free(b);
    return w;
}

static int lha_find_slave(const char *path, char *dir, size_t dcap, char *name, size_t ncap,
                          char *exe, size_t ecap);

/* Luzne .lha z samym .exe (bez .slave) - uruchamiane na 060; wynik ostatniego sprawdzenia */
static int lha_is_060(const Item *it) {
    static const char *last; static int res;
    if (it->type != T_WHD || it->slave || !it->path) return 0;
    if (it->path != last) {
        char d[256] = "", n[256] = "", e[300] = "";
        res = !lha_find_slave(it->path, d, sizeof d, n, sizeof n, e, sizeof e) && e[0];
        last = it->path;
    }
    return res;
}

/* Czy ten tytul naprawde ruszy na 68060 (HDF albo .lha z samym .exe) */
static int item_runs_060(const Item *it, const GameCfg *uc, int has_uc) {
    if (!it || !have_060()) return 0;
    if (it->type == T_WHD && lha_is_060(it)) return !(has_uc && uc->emu_ver == 1);
    if (it->type != T_HDF) return 0;
    if (has_uc && (uc->emu_ver == 1 || uc->emu_ver == 2) && uc->src_mode == 1 && find_game_cfg_idx(uc->key) >= 0) return 0;
    if (has_uc && (uc->cpu == 5 || (!uc->cpu && uc->profile == 6))) return 1;
    if (has_uc && (uc->cpu || uc->profile)) return 0;
    char p[600]; snprintf(p, sizeof p, "%s", it->path);
    char *dot = strrchr(p, '.');
    if (!dot) return 0;
    snprintf(dot, sizeof p - (size_t)(dot - p), ".cfg");
    return cfg_wants_060(p);
}

static int item_is_060(const Item *it) {
    if (strstr(it->name, "060")) return 1;
    if (it->type != T_HDF && !lha_is_060(it)) return 0;
    GameCfg c; int o = 0;
    int h = resolve_item_cfg(it, &c, &o);
    return item_runs_060(it, &c, h);
}

/* ---------- Wlasne filtry (HybridOS/filters.cfg) i wybor panelu ---------- */
static void save_my_filters(void) {
    if (!*g_usb) return;
    char p[512]; snprintf(p, sizeof p, "%s/HybridOS/filters.cfg", g_usb);
    FILE *f = atomic_open(p);
    if (!f) { show_toast("Nie moge zapisac filtrow"); return; }
    fprintf(f, "panel=%d\n", g_panel_text);
    for (int i = 0; i < g_npre; i++) fprintf(f, "%s\n", g_pre[i]);
    atomic_close(f, p);
}

static void load_my_filters(void) {
    g_npre = 0; g_pre_edit = -1; g_panel_text = 0;
    char p[512]; snprintf(p, sizeof p, "%s/HybridOS/filters.cfg", g_usb);
    FILE *f = *g_usb ? fopen(p, "r") : NULL;
    if (!f) { /* na start dwa przyklady */
        snprintf(g_pre[g_npre++], sizeof g_pre[0], "060");
        snprintf(g_pre[g_npre++], sizeof g_pre[0], "Demo,AGA");
        return;
    }
    char ln[200];
    while (fgets(ln, sizeof ln, f)) {
        ln[strcspn(ln, "\r\n")] = 0;
        if (!strncmp(ln, "panel=", 6)) g_panel_text = ln[6] == '1';
        else if (*ln && g_npre < PRE_N) snprintf(g_pre[g_npre++], sizeof g_pre[0], "%s", ln);
    }
    fclose(f);
}

static void preset_apply(int i) {
    char b[200]; snprintf(b, sizeof b, "%s", g_pre[i]);
    g_nfilters = 0;
    for (char *t = strtok(b, ","); t && g_nfilters < MAX_FILTERS; t = strtok(NULL, ","))
        snprintf(g_filters[g_nfilters++], sizeof g_filters[0], "%s", t);
    g_pre_edit = i;
}

static void preset_save(void) {
    if (!g_nfilters) { show_toast("Najpierw zaznacz filtry powyzej"); return; }
    int i = g_pre_edit;
    if (i < 0 || i >= g_npre) {
        if (g_npre >= PRE_N) { show_toast("Brak miejsca - usun ktorys filtr (X)"); return; }
        i = g_npre++;
    }
    size_t o = 0;
    g_pre[i][0] = 0;
    for (int k = 0; k < g_nfilters && o < sizeof g_pre[0] - 1; k++)
        o += (size_t)snprintf(g_pre[i] + o, sizeof g_pre[0] - o, "%s%s", k ? "," : "", g_filters[k]);
    g_pre_edit = i;
    save_my_filters();
    show_toast("Zapisano moj filtr nr %d", i + 1);
}

static void preset_delete(int i) {
    if (i >= g_npre) return;
    for (int k = i; k < g_npre - 1; k++) strcpy(g_pre[k], g_pre[k + 1]);
    g_npre--;
    g_pre_edit = -1;
    save_my_filters();
}

/* A na kafelku: wylaczony -> tylko takie -> bez takich -> wylaczony */
static void cycle_filter(const char *tag) {
    char neg[24]; snprintf(neg, sizeof neg, "-%s", tag);
    if (has_filter(tag)) { toggle_filter(tag); toggle_filter(neg); }
    else if (has_filter(neg)) toggle_filter(neg);
    else toggle_filter(tag);
}

static void filters_action(char act) {
    if (act == 'B' || act == 'M') g_page = PAGE_LIST;
    else if (act == 'L') g_fp_at = (g_fp_at + FT_N - 1) % FT_N;
    else if (act == 'R') g_fp_at = (g_fp_at + 1) % FT_N;
    else if (act == 'U') g_fp_at = (g_fp_at + FT_N - FP_COLS) % FT_N;
    else if (act == 'D') g_fp_at = (g_fp_at + FP_COLS) % FT_N;
    else if (act == 'Y') { g_nfilters = 0; g_pre_edit = -1; rebuild_view(); }
    else if (act == 'X') {
        if (g_fp_at >= FP_N && g_fp_at < FP_N + PRE_N) preset_delete(g_fp_at - FP_N);
        else { g_search[0] = 0; g_search_len = 0; g_page = PAGE_SEARCH; }
    } else if (act == 'A') {
        if (g_fp_at == FT_N - 1) preset_save();
        else if (g_fp_at >= FP_N) { if (g_fp_at - FP_N < g_npre) { preset_apply(g_fp_at - FP_N); rebuild_view(); } }
        else if (!strcmp(FP_TAGS[g_fp_at], "Clear")) { g_nfilters = 0; g_pre_edit = -1; rebuild_view(); }
        else if (!strcmp(FP_TAGS[g_fp_at], "Done")) g_page = PAGE_LIST;
        else { cycle_filter(FP_TAGS[g_fp_at]); rebuild_view(); }
    }
}

/* ---------- Zapisy gry jak w oryginale: 4 sloty na tytul (zapisuje menu HOME w FULL) ---------- */
#define SLOT_N 4
static const Item *g_slot_item;
static int g_slot_at, g_resume_slot; /* g_resume_slot 0 = od poczatku */

static void state_dir(const Item *it, char *out, size_t n) {
    char name[96]; size_t k = 0;
    for (const char *p = it->name ? it->name : "gra"; *p && k < sizeof name - 1; p++)
        name[k++] = (strchr("\\/:*?\"<>|", *p) || (unsigned char)*p < 32) ? '_' : *p;
    while (k && (name[k - 1] == ' ' || name[k - 1] == '.')) k--;
    name[k] = 0;
    snprintf(out, n, "%s/HybridOS/saves/%s_%d", g_usb, name, (int)it->type);
}

static int g_slot_full; /* czy okno zapisow dotyczy FULL czy stocka */

static int item_wants_full(const Item *it) {
    char emu[600]; GameCfg c; int orig = 0;
    snprintf(emu, sizeof emu, "%s/HybridOS/amiberry_lite_mali_armhf", g_usb);
    int want = g_use_full_emu;
    if (resolve_item_cfg(it, &c, &orig)) { if (c.emu_ver == 1) want = 0; else if (c.emu_ver == 2) want = 1; }
    if (it->type == T_WHD && !it->slave) return 0; /* .lha otwiera tylko stock */
    return want && !access(emu, R_OK);
}

static time_t slot_time(const Item *it, int slot) {
    char d[600], p[640]; struct stat st;
    state_dir(it, d, sizeof d);
    snprintf(p, sizeof p, "%s/slot%d%s.uss", d, slot, g_slot_full ? "" : ".stock");
    return stat(p, &st) == 0 && st.st_size > 0 ? st.st_mtime : 0;
}

/* Stock zapisuje stan przy wyjsciu (-ssoe) do /tmp/amiberry/restore.*, jak w oryginalnym menu */
static const char *const STK_EXT[3] = { "uss", "uae", "png" };
static long long stock_stamp(void) {
    struct stat st;
    if (stat("/tmp/amiberry/restore.uss", &st) || !st.st_size) return 0;
    return (long long)st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec;
}

/* Sciezka pierwszego *.slave w .lha (same naglowki, poziomy 0-2). Separator '/'. */
static int lha_find_slave(const char *path, char *dir, size_t dcap, char *name, size_t ncap,
                          char *exe, size_t ecap) {
    uint32_t exe_size = 0;
    exe[0] = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    long pos = 0; int found = 0;
    unsigned char h[300];
    for (int i = 0; i < 4000 && !found; i++) {
        if (fseek(f, pos, SEEK_SET)) break;
        size_t got = fread(h, 1, sizeof h, f);
        if (got < 24 || (!h[0] && !h[1])) break;
        int lvl = h[20];
        if (lvl > 2 || (lvl < 2 && !h[0])) break;
        uint32_t csize = h[7] | h[8] << 8 | h[9] << 16 | (uint32_t)h[10] << 24;
        char fn[256] = "", dn[256] = "";
        long hsize, ext = 0, extpos = 0;
        if (lvl < 2) {
            hsize = h[0] + 2;
            int n = h[21];
            if (22 + n > (int)got) break;
            memcpy(fn, h + 22, n); fn[n] = 0;
            if (lvl == 1 && hsize <= (long)got) { ext = h[hsize - 2] | h[hsize - 1] << 8; extpos = pos + hsize; }
        } else {
            hsize = h[0] | h[1] << 8;
            ext = h[24] | h[25] << 8; extpos = pos + 26;
        }
        for (int k = 0; ext >= 3 && k < 16; k++) {
            unsigned char x[260];
            if (fseek(f, extpos, SEEK_SET)) break;
            size_t want = ext < (long)sizeof x ? (size_t)ext : sizeof x;
            if (fread(x, 1, want, f) != want) break;
            if ((x[0] == 1 || x[0] == 2) && ext - 3 < 255) {
                char *d = x[0] == 1 ? fn : dn;
                memcpy(d, x + 1, ext - 3); d[ext - 3] = 0;
                for (long j = 0; j < ext - 3; j++) if ((unsigned char)d[j] == 0xFF) d[j] = '/';
            }
            unsigned char nx[2];
            if (fseek(f, extpos + ext - 2, SEEK_SET) || fread(nx, 1, 2, f) != 2) break;
            extpos += ext;
            ext = nx[0] | nx[1] << 8;
        }
        char full[600];
        size_t dl = strlen(dn);
        snprintf(full, sizeof full, "%s%s%s", dn, dl && dn[dl - 1] != '/' ? "/" : "", fn);
        for (char *c = full; *c; c++) if (*c == '\\') *c = '/';
        size_t l = strlen(full);
        uint32_t usize = h[11] | h[12] << 8 | h[13] << 16 | (uint32_t)h[14] << 24;
        if (l > 4 && !strcasecmp(full + l - 4, ".exe") && usize > exe_size && !strchr(full, '"')) {
            exe_size = usize; snprintf(exe, ecap, "%s", full); /* najwiekszy .exe */
        }
        if (l > 6 && !strcasecmp(full + l - 6, ".slave")) {
            char *sl = strrchr(full, '/');
            if (sl) *sl = 0;
            snprintf(dir, dcap, "%s", sl ? full : "");
            snprintf(name, ncap, "%s", sl ? sl + 1 : full);
            found = 1;
        }
        pos += hsize + (long)csize;
    }
    fclose(f);
    return found;
}

/* Czy WHDBooter zna ten plik (whdload_db.xml)? */
static int lha_in_db(const char *stem) {
    char p[600], key[400];
    snprintf(p, sizeof p, "%s/THEA1200/whdboot/game-data/whdload_db.xml", g_usb);
    char *x = read_file_alloc(p, 32 << 20, NULL);
    if (!x) return 0;
    snprintf(key, sizeof key, "filename=\"%s\"", stem);
    int found = strcasestr(x, key) != NULL;
    free(x);
    return found;
}

/* Demo z samym .exe w .lha: 68060 (run060.sh), start jak z wlasnego HDF (SetPatch + exe).
 * SetPatch, 68060.library i mmu.library to pliki uzytkownika w HybridOS/060/. */
static int prepare_lha060(const Item *it, const char *exe, const char *out_cfg) {
    static const char *const f060[3][2] = { {"SetPatch", "C"}, {"68060.library", "Libs"}, {"mmu.library", "Libs"} };
    char boot[600], a[700], b[700], cmd[1900];
    snprintf(a, sizeof a, "%s/HybridOS/run060.sh", g_usb);
    snprintf(b, sizeof b, "%s/HybridOS/thea_amiberry8_a53.sqxz", g_usb);
    if (access(a, R_OK) || access(b, R_OK)) { show_toast("Brak emulatora 060 na pendrive"); return 0; }
    snprintf(boot, sizeof boot, "%s/lhaboot", g_here);
    snprintf(cmd, sizeof cmd, "rm -rf '%s'; mkdir -p '%s/S' '%s/C' '%s/Libs'", boot, boot, boot, boot);
    (void)system(cmd);
    for (int i = 0; i < 3; i++) {
        snprintf(a, sizeof a, "%s/HybridOS/060/%s", g_usb, f060[i][0]);
        snprintf(b, sizeof b, "%s/%s/%s", boot, f060[i][1], f060[i][0]);
        if (!copy_state(a, b)) { show_toast("060: brak plikow w HybridOS/060"); return 0; }
    }
    char dir[300];
    snprintf(dir, sizeof dir, "%s", exe);
    char *sl = strrchr(dir, '/');
    const char *base = exe;
    if (sl) { *sl = 0; base = exe + (sl - dir) + 1; } else dir[0] = 0;
    char zpath[600];
    snprintf(zpath, sizeof zpath, "%s/THEA1200/whdboot/boot-data.zip", g_usb);
    int has_z = !access(zpath, R_OK);
    snprintf(b, sizeof b, "%s/S/Startup-Sequence", boot);
    FILE *q = fopen(b, "w");
    if (!q) return 0;
    fprintf(q, "FailAt 21\nC:SetPatch QUIET\n");
    if (has_z) fprintf(q, "DH2:C/Assign C: DH2:C ADD\nDH2:C/Assign Libs: DH2:Libs ADD\nDH2:C/Assign T: RAM:\n");
    fprintf(q, "CD \"DH1:%s\"\n\"DH1:%s\"\n", dir, exe);
    fclose(q);
    snprintf(a, sizeof a, "%s/game.lha", g_here);
    unlink(a);
    if (symlink(it->path, a)) return 0;
    FILE *f = fopen(out_cfg, "w");
    if (!f) return 0;
    fprintf(f, "cpu_model=68060\nfilesystem2=rw,DH0:HBOOT:%s,10\nfilesystem2=ro,DH1:Demo:%s,0\n", boot, a);
    if (has_z) fprintf(f, "filesystem2=ro,DH2:Sys:%s,-2\n", zpath);
    fclose(f);
    log_msg("lha: 060, exe %s", exe);
    return 3;
}

/* Luzne .lha. Z bazy: --autoload, jak w oryginalnej karuzeli (zwraca 2).
 * Spoza bazy WHDBooter konczy w DOS, wiec startujemy jak gry z paczek: wlasny dysk startowy,
 * archiwum zamontowane jako DH1:, polecenia C: z boot-data.zip (zwraca 1). */
static int prepare_lha(const Item *it, const char *out_cfg) {
    char src[700], dst[700], whdboot[600], saves[600], boot[600], cmd[1800];
    snprintf(whdboot, sizeof whdboot, "%s/THEA1200/whdboot", g_usb);
    snprintf(src, sizeof src, "%s/boot-data.zip", whdboot);
    if (access(src, R_OK)) { show_toast(".lha wymaga THEA1200 WHDLoad na USB"); return 0; }
    snprintf(saves, sizeof saves, "%s/HybridOS/saves", g_usb);
    mkdir(saves, 0755);
    snprintf(saves, sizeof saves, "%s/HybridOS/saves/whdload", g_usb);
    mkdir(saves, 0755);
    snprintf(dst, sizeof dst, "%s/Savegames", saves);
    mkdir(dst, 0755);

    char sdir[256] = "", sname[256] = "", exe[300] = "";
    int in_db = lha_in_db(it->name);
    int slave = !in_db && lha_find_slave(it->path, sdir, sizeof sdir, sname, sizeof sname, exe, sizeof exe);
    int own = slave;
    if (!in_db && !slave && exe[0]) return prepare_lha060(it, exe, out_cfg);
    /* WHDLoad: wlasny z HybridOS/ (np. nowszy), inaczej z paczki Retro Games */
    char whd[700];
    snprintf(whd, sizeof whd, "%s/HybridOS/WHDLoad", g_usb);
    if (access(whd, R_OK)) snprintf(whd, sizeof whd, "%s/WHDLoad", whdboot);
    log_msg("whdload: %s", whd);

    if (own) {
        log_msg("lha: wlasny start, slave %s/%s", sdir, sname);
        snprintf(boot, sizeof boot, "%s/lhaboot", g_here);
        snprintf(cmd, sizeof cmd,
            "rm -rf '%s'; mkdir -p '%s/S' '%s/C' '%s/Devs/Kickstarts'; cp -f '%s/THEA1200/Kickstarts/'* '%s/Devs/Kickstarts/'",
            boot, boot, boot, boot, g_usb, boot);
        (void)system(cmd);
        snprintf(dst, sizeof dst, "%s/C/WHDLoad", boot);
        if (!copy_state(whd, dst)) { show_toast("Brak WHDLoad"); return 0; }
        snprintf(dst, sizeof dst, "%s/S/Startup-Sequence", boot);
        FILE *q = fopen(dst, "w");
        if (!q) return 0;
        fprintf(q,
            "FailAt 21\n"
            "DH3:C/Assign C: DH3:C\n"
            "C:Assign ENV: RAM:\n"
            "C:Assign T: RAM:\n"
            "C:Assign LIBS: DH3:Libs\n"
            "CD \"DH1:%s\"\n"
            "SYS:C/WHDLoad \"%s\" PRELOAD SAVEPATH=DH2:Savegames/\n",
            sdir, sname);
        fclose(q);
        /* link o stalej nazwie: przecinek w nazwie pliku psulby wpis filesystem2 */
        char lnk[600];
        snprintf(lnk, sizeof lnk, "%s/game.lha", g_here);
        unlink(lnk);
        if (symlink(it->path, lnk)) return 0;
        char kick[700] = "/usr/share/amiberry/kickstarts/kick40068.A1200";
        if (access(kick, R_OK)) snprintf(kick, sizeof kick, "%s/THEA1200/Kickstarts/kick40068.A1200", g_usb);
        int is060 = it->name && strcasestr(it->name, "060") != NULL;
        FILE *f = fopen(out_cfg, "w");
        if (!f) return 0;
        fprintf(f,
            "kickstart_rom_file=%s\nchipset=aga\nchipmem_size=4\nfastmem_size=8\nz3mem_size=64\nz3mem_start=0x40000000\n"
            "cpu_model=%s\ncpu_speed=max\ncachesize=0\n"
            "gfx_linemode=none\namiberry.gfx_auto_crop=true\namiberry.joyport_allow_quit=true\n"
            "filesystem2=rw,DH0:HBOOT:%s,10\n"
            "filesystem2=ro,DH1:Games:%s,0\n"
            "filesystem2=rw,DH2:Saves:%s,-1\n"
            "filesystem2=ro,DH3:Sys:%s/boot-data.zip,-2\n",
            kick, is060 ? "68040" : "68020", boot, lnk, saves, whdboot);
        fclose(f);
        return 1;
    }

    /* --autoload: to samo przygotowanie, ktore robi przed nim oryginalna karuzela */
    (void)system("rm -rf /tmp/amiberry/c /tmp/amiberry/devs /tmp/amiberry/s; "
                 "mkdir -p /tmp/amiberry/c /tmp/amiberry/devs/Kickstarts /tmp/amiberry/devs/Keymaps");
    copy_state(whd, "/tmp/amiberry/c/WHDLoad");
    snprintf(src, sizeof src, "%s/AmiQuit", whdboot);
    copy_state(src, "/tmp/amiberry/c/AmiQuit");
    snprintf(cmd, sizeof cmd,
        "cp -f '%s/THEA1200/Kickstarts/'* /tmp/amiberry/devs/Kickstarts/; "
        "cp -rf '%s/keymaps/'* /tmp/amiberry/devs/Keymaps/", g_usb, whdboot);
    (void)system(cmd);
    setenv("WHDBOOT_SAVE_DATA", saves, 1); /* zapisy z gry musza przetrwac wylaczenie */
    snprintf(dst, sizeof dst, "%s/THEA1200", g_usb);
    setenv("SDCARD", dst, 1);
    setenv("EXTERNAL_FILES_DIR", "/usr/share/amiberry", 1);
    FILE *f = fopen(out_cfg, "w");
    if (!f) return 0;
    fputs("gfx_linemode=none\namiberry.gfx_auto_crop=true\namiberry.joyport_allow_quit=true\n", f);
    fclose(f);
    return 2;
}

static void launch_item(const Item *it) {
    if (!it || !it->path) return;
    char cfg[512];
    snprintf(cfg, sizeof cfg, "%s/game.cfg", g_here);
    mkdir(g_here, 0755);

    const char *model = (it->type == T_ADF && (!it->arch || strcasecmp(it->arch, "A1200"))) ? "A500R130" : "A1200R310";
    int lha_mode = 0;
    if (it->type == T_HDF) {
        size_t plen = strlen(it->path);
        char side[512];
        snprintf(side, sizeof side, "%.*s.cfg", (int)(plen > 4 ? plen - 4 : plen), it->path);
        char *txt = read_file_alloc(side, 256 << 10, NULL);
        if (txt) {
            int wants_040 = (strstr(txt, "manhattan.amiga_model=A4000") != NULL);
            int has_cpu = (strstr(txt, "cpu_model=") != NULL);
            int has_hf = (strstr(txt, "hardfile2=") != NULL);
            FILE *f = fopen(cfg, "w");
            if (f) {
                fputs(txt, f);
                if (wants_040 && !has_cpu) {
                    fputs("\ncpu_model=68040\ncpu_speed=max\ncachesize=16384\namiberry.force_jit=true\n", f);
                }
                if (!has_hf) {
                    int is_rdb = 0;
                    FILE *hf = fopen(it->path, "rb");
                    if (hf) {
                        unsigned char sig[4] = {0};
                        if (fread(sig, 1, 4, hf) == 4 && memcmp(sig, "RDSK", 4) == 0) is_rdb = 1;
                        fclose(hf);
                    }
                    fprintf(f, "\nhardfile2=rw,DH0:%s,%s,512,0,,uae0\n",
                            it->path, is_rdb ? "0,0,0" : "32,1,2");
                }
                fclose(f);
            }
            free(txt);
        } else {
            int is_rdb = 0;
            FILE *hf = fopen(it->path, "rb");
            if (hf) {
                unsigned char sig[4] = {0};
                if (fread(sig, 1, 4, hf) == 4 && memcmp(sig, "RDSK", 4) == 0) is_rdb = 1;
                fclose(hf);
            }
            char kick_hdf[512] = "/usr/share/amiberry/kickstarts/kick40068.A1200";
            if (access(kick_hdf, R_OK))
                snprintf(kick_hdf, sizeof kick_hdf, "%s/THEA1200/Kickstarts/kick40068.A1200", g_usb);
            FILE *f = fopen(cfg, "w");
            if (!f) return;
            fprintf(f,
                "kickstart_rom_file=%s\n"
                "chipset=aga\nchipmem_size=4\nfastmem_size=8\nz3mem_size=64\nz3mem_start=0x40000000\n"
                "cpu_model=68020\ncpu_speed=max\ncachesize=0\n"
                "immediate_blits=true\nwaiting_blits=disabled\nfast_copper=true\n"
                "gfx_linemode=none\namiberry.gfx_auto_crop=true\namiberry.joyport_allow_quit=true\n"
                "sound_output=normal\nsound_max_buff=16384\n"
                "hardfile2=rw,DH0:%s,%s,512,0,,uae0\n",
                kick_hdf, it->path, is_rdb ? "0,0,0" : "32,1,2");
            fclose(f);
        }
    } else if (it->type == T_ADF) {
        int adf_aga = (it->name && strcasestr(it->name, "AGA")) || (it->arch && !strcasecmp(it->arch, "A1200"));
        if (adf_aga) model = "A1200R310";
        FILE *f = fopen(cfg, "w");
        if (!f) return;
        fprintf(f,
            "floppy0=%s\nfloppy0type=0\n%s"
            "gfx_linemode=none\namiberry.gfx_auto_crop=true\n"
            "amiberry.joyport_allow_quit=true\nsound_output=normal\nsound_max_buff=8192\n",
            it->path, adf_aga ? "chipset=aga\nchipmem_size=4\nfastmem_size=8\n" : "");
        fclose(f);
    } else if (it->slave) {
        if (!prepare_pack_slave(it, cfg)) return;
    } else if (it->type == T_WHD) {
        lha_mode = prepare_lha(it, cfg);
        if (!lha_mode) return;
    } else {
        return;
    }
    int is_lha = it->type == T_WHD && !it->slave;

    char full_emu[512], full_lib[512], full_run[128] = "/tmp/hyb_amiberry_full", full_lib_run[128] = "/tmp/hyb_lib_armhf";
    snprintf(full_emu, sizeof full_emu, "%s/HybridOS/amiberry_lite_mali_armhf", g_usb);
    snprintf(full_lib, sizeof full_lib, "%s/HybridOS/lib_armhf", g_usb);
    GameCfg ucfg; int uorig = 0;
    int has_ucfg = resolve_item_cfg(it, &ucfg, &uorig);
    int want_full = g_use_full_emu;
    if (has_ucfg && ucfg.emu_ver == 1) want_full = 0;
    else if (has_ucfg && ucfg.emu_ver == 2) want_full = 1;
    int want_turbo = has_ucfg && ucfg.oc_mode == 2; /* 1800 MHz tylko na zyczenie */
    int stock_chosen = has_ucfg && uorig == 2 && ucfg.emu_ver == 1;
    if (lha_mode == 3 && !stock_chosen) has_ucfg = 0; /* demo 060 z .lha: staly zestaw, chyba ze wybrano STOCK */
    int use_full = want_full && !is_lha && !access(full_emu, R_OK);
    /* Domyslne formatu nie moga odebrac 060 demu, ktore ma je we wlasnym .cfg */
    if (has_ucfg && uorig == 1 && item_runs_060(it, &ucfg, 0)) { ucfg.cpu = 0; ucfg.profile = 0; }
    if (has_ucfg) apply_user_cfg_to_file(it, &ucfg, cfg, &model, use_full);
    int no060 = 0;
    char have060[2][512];
    snprintf(have060[0], sizeof have060[0], "%s/HybridOS/run060.sh", g_usb);
    snprintf(have060[1], sizeof have060[1], "%s/HybridOS/thea_amiberry8_a53.sqxz", g_usb);
    int can060 = !access(have060[0], R_OK) && !access(have060[1], R_OK);
    if (((it->type != T_HDF && lha_mode != 3) || !can060 || stock_chosen) && cfg_wants_060(cfg)) {
        FILE *f = fopen(cfg, "a");
        if (f) {
            if (lha_mode == 3 && stock_chosen && !ucfg.mem_preset && !ucfg.fast && !ucfg.z3)
                fprintf(f, "\nchipmem_size=4\nfastmem_size=8\nz3mem_size=32\ncpu_24bit_addressing=false\n");
            fprintf(f, "\ncpu_model=68040\n");
            fclose(f);
        }
        log_msg("060: %s - uruchamiam na 68040 (nie HDF albo brak plikow 060)", it->name);
        no060 = stock_chosen ? 0 : it->type != T_HDF ? 1 : 2;
    }
    keep_fpu(cfg);
    /* test: FULL wybrany wprost dla tytulu 060 - 32-bitowy JIT zamiast run060.sh */
    int full060 = use_full && has_ucfg && uorig == 2 && ucfg.emu_ver == 2 && cfg_wants_060(cfg);
    if (full060) {
        FILE *f = fopen(cfg, "a");
        if (f) {
            fputs("\ncpu_model=68060\nfpu_model=68060\ncpu_24bit_addressing=false\ncpu_compatible=false\n"
                  "cycle_exact=false\ncpu_speed=max\ncpu_no_unimplemented=true\nfpu_no_unimplemented=true\n"
                  "cachesize=16384\ncompfpu=true\namiberry.force_jit=true\n", f);
            fclose(f);
        }
    }
    if (use_full) {
        struct stat st_src;
        int need_cp = access(full_run, X_OK) != 0;
        char stamp_cur[128] = "", stamp_old[128] = "";
        const char *ver_path = "/tmp/hyb_amiberry_full.ver";
        if (stat(full_emu, &st_src) == 0) {
            snprintf(stamp_cur, sizeof stamp_cur, "%lld %lld\n", (long long)st_src.st_size, (long long)st_src.st_mtime);
            FILE *vf = fopen(ver_path, "r");
            if (vf) {
                if (!fgets(stamp_old, sizeof stamp_old, vf)) stamp_old[0] = 0;
                fclose(vf);
            }
            if (strcmp(stamp_cur, stamp_old) != 0) need_cp = 1;
        }
        if (need_cp) {
            long flen = 0;
            char *fbuf = read_file_alloc(full_emu, 16 << 20, &flen);
            if (fbuf && flen > 0) {
                FILE *ff = fopen(full_run, "wb");
                if (ff) {
                    fwrite(fbuf, 1, flen, ff);
                    fclose(ff);
                    chmod(full_run, 0755);
                    if (stamp_cur[0]) {
                        FILE *vf = fopen(ver_path, "w");
                        if (vf) { fputs(stamp_cur, vf); fclose(vf); }
                    }
                    log_msg("FULL: skopiowano %s -> %s (%ld B)", full_emu, full_run, flen);
                }
                free(fbuf);
            }
        }
        if (access(full_run, X_OK)) use_full = 0;
    }
    if (use_full && !access(full_lib, R_OK) && access("/tmp/hyb_lib_armhf/libhybvideo.so", R_OK)) {
        char lcmd[768];
        snprintf(lcmd, sizeof lcmd, "mkdir -p %s && cp -f %s/* %s/ && chmod 755 %s/*", full_lib_run, full_lib, full_lib_run, full_lib_run);
        (void)system(lcmd);
    }

    /* wznowienie od slotu; zapisy FULL nie pasuja do innych emulatorow */
    int resume = g_resume_slot; g_resume_slot = 0;
    char sdir[600]; state_dir(it, sdir, sizeof sdir);
    if (use_full) {
        char up[600]; snprintf(up, sizeof up, "%s/HybridOS/saves", g_usb);
        mkdir(up, 0755); mkdir(sdir, 0755);
    }
    int stock_restore = 0;
    if (resume && !use_full) {
        mkdir("/tmp/amiberry", 0755);
        stock_restore = 1;
        for (int i = 0; i < 2; i++) { /* uss i uae sa konieczne */
            char a[700], b[64];
            snprintf(a, sizeof a, "%s/slot%d.stock.%s", sdir, resume, STK_EXT[i]);
            snprintf(b, sizeof b, "/tmp/amiberry/restore.%s", STK_EXT[i]);
            if (!copy_state(a, b)) stock_restore = 0;
        }
        if (!stock_restore) show_toast("Nie udalo sie wczytac zapisu");
    }

    char *arg_stock[] = {
        "/usr/bin/amiberry", "-G", "-ssoe",
        "-controllerdb", "/usr/share/manhattan/data/gamecontrollerdb.txt",
        "-s", "amiberry.gfx_scale=dynamicfit",
        "-s", "amiberry.ignore_gui=yes",
        "--model", (char *)model,
        "--config-overlay", cfg,
        "-s", "amiberry.allow_escape_quit_reset=yes",
        "-s", "amiberry.quit_key_hold_time=0",
        "-s", "amiberry.joyport_allow_quit=yes",
        NULL, /* miejsce na -restore */
        NULL
    };
    if (lha_mode == 2) { /* WHDBooter sam dobiera maszyne z bazy, wiec bez --model */
        for (int n = 0; arg_stock[n]; n++)
            if (!strcmp(arg_stock[n], "--model")) { arg_stock[n] = "--autoload"; arg_stock[n + 1] = it->path; break; }
    }
    if (stock_restore) {
        int n = 0; while (arg_stock[n]) n++;
        arg_stock[n] = "-restore";
    }
    char cfg_full[512]; snprintf(cfg_full, sizeof cfg_full, "%s/game_full.uae", g_here);
    if (use_full) {
        /* Ten sam katalog co Amiberry stock; nieistniejaca sciezka = FULL konczy sie kodem 1 */
        char usbk[512]; snprintf(usbk, sizeof usbk, "%s/THEA1200/Kickstarts", g_usb);
        const char *kdir = !access("/usr/share/amiberry/kickstarts/kick40068.A1200", R_OK)
                           ? "/usr/share/amiberry/kickstarts" : usbk;
        /* FULL nie dostaje --model, wiec zawsze potrzebuje pelnej bazy maszyny (chipset, CPU, Kickstart).
           Baza idzie PRZED game.cfg, zeby ustawienia gry ja nadpisywaly. */
        char base[768] = "";
        if (!strncmp(model, "A500", 4))
            snprintf(base, sizeof base, "kickstart_rom_file=%s/kick34005.A500\nchipset=ocs\n"
                     "cpu_model=68000\ncpu_compatible=true\ncpu_speed=real\nchipmem_size=1\nbogomem_size=2\ncachesize=0\n", kdir);
        else
            snprintf(base, sizeof base, "kickstart_rom_file=%s/kick40068.A1200\nchipset=aga\n"
                     "cpu_model=68020\ncpu_speed=max\nchipmem_size=4\nfastmem_size=8\ncachesize=0\n", kdir);
        char fcmd[2560];
        snprintf(fcmd, sizeof fcmd,
            "mkdir -p /tmp/amiberry/conf && printf 'write_logfile=yes\n' > /tmp/amiberry/conf/amiberry.conf && "
            "{ printf '%%s' '%s'; sed 's|/usr/share/amiberry/kickstarts|%s|g; /joyport_allow_quit/d; /manhattan\\./d' '%s'; "
            "printf 'use_gui=no\namiberry.write_logfile=yes\namiberry.logfile_path=%s/HybridOS/amiberry_full_internal.log\namiberry.open_gui=F10\n'; } > '%s'",
            base, kdir, cfg, g_usb, cfg_full);
        (void)system(fcmd);
    }
    char *arg_full[] = {
        full_run, "--log", "-f", cfg_full, "-G",
        NULL
    };
    char **arg = use_full ? arg_full : arg_stock;
    char run060[512], img060[512];
    snprintf(run060, sizeof run060, "%s/HybridOS/run060.sh", g_usb);
    snprintf(img060, sizeof img060, "%s/HybridOS/thea_amiberry8_a53.sqxz", g_usb);
    char user060[512]; snprintf(user060, sizeof user060, "%s/user060.uae", g_here);
    char *arg_060[] = { "/bin/sh", run060, cfg, user060, NULL };
    int use_060 = !full060 && cfg_wants_060(cfg) && !access(run060, R_OK) && !access(img060, R_OK);
    if (use_060) {
        arg = arg_060; use_full = 0;
        /* same wybory z edytora - run060.sh dopisze je do swojego configu */
        FILE *u = fopen(user060, "w");
        if (u) fclose(u);
        const char *m = model;
        if (has_ucfg) apply_user_cfg_to_file(it, &ucfg, user060, &m, 0);
    }

    if (!use_full && !use_060) stock_fix(cfg, has_ucfg && (ucfg.z3 >= 2 || ucfg.mem_preset >= 4));

    /* Zapisz kopie game.cfg do diagnostyki na USB */
    {
        char gl[512]; snprintf(gl, sizeof gl, "%s/HybridOS/game_last.cfg", g_usb);
        char *gb = read_file_alloc(cfg, 256 << 10, NULL);
        if (gb) {
            FILE *gf = fopen(gl, "w");
            if (gf) { fputs(gb, gf); fclose(gf); }
            free(gb);
        }
    }
    log_msg("launch: %s | emu=%s | model=%s | cfg=%s", it->name, use_060 ? "060" : use_full ? "full_usb" : "stock", model, cfg);
    video_shutdown();

    sync();
    write_sysfs("/proc/sys/vm/drop_caches", "3\n");
    set_cpu_turbo(want_turbo ? 2 : 1);
    char alog[512]; snprintf(alog, sizeof alog, "%s/HybridOS/%s", g_usb, use_full ? "amiberry_full.log" : "amiberry_last.log");
    time_t t0 = time(NULL);
    long long stamp0 = stock_stamp();
    pid_t pid = fork();
    if (pid == 0) {
        int lfd = open(alog, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (lfd >= 0) { dup2(lfd, 1); dup2(lfd, 2); close(lfd); }
        if (use_full) {
            setenv("HOME", "/tmp", 1);
            setenv("XDG_CONFIG_HOME", "/tmp", 1);
            setenv("THEA_STATE", sdir, 1); /* wlacza wyjscie przyciskiem HOME */
        }
        if (use_full && !access(full_lib_run, R_OK)) {
            const char *old_ld = getenv("LD_LIBRARY_PATH");
            char nld[1024];
            if (old_ld && *old_ld) snprintf(nld, sizeof nld, "%s:%s", old_ld, full_lib_run);
            else snprintf(nld, sizeof nld, "%s", full_lib_run);
            setenv("LD_LIBRARY_PATH", nld, 1);
        }
        /* SDL konsoli nie ma OpenGL: obraz FULL rysuje libhybvideo prosto na Mali */
        if (use_full && g_is_mali && !access("/tmp/hyb_lib_armhf/libhybvideo.so", R_OK))
            setenv("LD_PRELOAD", "/tmp/hyb_lib_armhf/libhybvideo.so", 1);
        setpriority(PRIO_PROCESS, 0, -10);
        execv(arg[0], arg);
        _exit(127);
    }
    int st = 0;
    if (pid > 0) while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
    set_cpu_turbo(0);
    int rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    log_msg("amiberry rc=%d (raw=%d) for %s after %ld s", rc, st, it->name, (long)(time(NULL) - t0));
    if (!use_full && !use_060 && stock_stamp() && stock_stamp() != stamp0) {
        g_slot_item = it; g_slot_full = 0; g_slot_at = 0; g_page = PAGE_SAVE;
    }
    if (use_full || rc != 0) {
        char dlog[600]; snprintf(dlog, sizeof dlog, "%s/HybridOS/linux_diag.log", g_usb);
        FILE *df = fopen(dlog, "w");
        if (df) {
            fprintf(df, "=== %s emu=%s rc=%d raw=%d ===\n", it->name, use_060 ? "060" : use_full ? "full_usb" : "stock", rc, st);
            fclose(df);
        }
        char dcmd[1024];
        snprintf(dcmd, sizeof dcmd,
            "{ free -m 2>/dev/null; "
            "echo '--- mount ---'; mount 2>/dev/null | grep -E 'usb|tmp'; "
            "%s"
            "echo '--- dmesg ---'; dmesg 2>/dev/null | tail -n 25; } >>'%s/HybridOS/linux_diag.log' 2>&1",
            use_full ? "echo '--- ldd ---'; LD_LIBRARY_PATH=\"$LD_LIBRARY_PATH:/tmp/mnt/usb0/HybridOS/lib_armhf\" ldd /tmp/hyb_amiberry_full 2>&1; " : "",
            g_usb);
        (void)system(dcmd);
    }
    if (rc != 0) show_toast("Emulator zakonczony kodem %d", rc);
    else if (no060) show_toast(no060 == 1 ? "68060 tylko dla HDF - uzyto 68040" : "Brak plikow 060 na pendrivie - uzyto 68040");

    video_init();
}

/* ---------- Lekki natywny dekoder Amiga IFF/ILBM (1-8 bpp, ByteRun1, MIT) ---------- */
static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static uint16_t be16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t *decode_ilbm(const char *path, int *out_w, int *out_h) {
    long len = 0;
    uint8_t *data = (uint8_t *)read_file_alloc(path, 8 << 20, &len);
    if (!data || len < 20 || memcmp(data, "FORM", 4) || memcmp(data + 8, "ILBM", 4)) {
        free(data);
        return NULL;
    }
    int w = 0, h = 0, nplanes = 0, comp = 0;
    uint8_t pal[256][3];
    memset(pal, 0, sizeof pal);
    const uint8_t *body = NULL;
    uint32_t body_len = 0;
    long pos = 12;
    while (pos + 8 <= len) {
        const uint8_t *ck = data + pos;
        uint32_t csz = be32(ck + 4);
        pos += 8;
        if (pos + (long)csz > len) break;
        if (!memcmp(ck, "BMHD", 4) && csz >= 20) {
            w = be16(data + pos);
            h = be16(data + pos + 2);
            nplanes = data[pos + 8];
            comp = data[pos + 10];
        } else if (!memcmp(ck, "CMAP", 4)) {
            uint32_t nc = csz / 3;
            if (nc > 256) nc = 256;
            for (uint32_t i = 0; i < nc; i++) {
                pal[i][0] = data[pos + i * 3];
                pal[i][1] = data[pos + i * 3 + 1];
                pal[i][2] = data[pos + i * 3 + 2];
            }
        } else if (!memcmp(ck, "BODY", 4)) {
            body = data + pos;
            body_len = csz;
        }
        pos += (long)csz + (csz & 1);
    }
    if (!body || w <= 0 || h <= 0 || w > 1280 || h > 1024 || nplanes < 1 || nplanes > 8) {
        free(data);
        return NULL;
    }
    int row_bytes = ((w + 15) / 16) * 2;
    uint8_t *row_buf = malloc((size_t)row_bytes);
    uint32_t *px = malloc((size_t)w * (size_t)h * 4);
    if (!row_buf || !px) { free(row_buf); free(px); free(data); return NULL; }
    memset(px, 0, (size_t)w * (size_t)h * 4);

    uint32_t bp = 0;
    for (int y = 0; y < h; y++) {
        for (int p = 0; p < nplanes; p++) {
            int out = 0;
            if (comp == 0) {
                if (bp + (uint32_t)row_bytes <= body_len) {
                    memcpy(row_buf, body + bp, (size_t)row_bytes);
                    bp += (uint32_t)row_bytes;
                } else {
                    memset(row_buf, 0, (size_t)row_bytes);
                }
            } else if (comp == 1) {
                while (out < row_bytes && bp < body_len) {
                    int8_t n = (int8_t)body[bp++];
                    if (n >= 0) {
                        int cnt = n + 1;
                        while (cnt-- > 0 && out < row_bytes && bp < body_len) row_buf[out++] = body[bp++];
                    } else if (n > -128) {
                        int cnt = -n + 1;
                        uint8_t v = bp < body_len ? body[bp++] : 0;
                        while (cnt-- > 0 && out < row_bytes) row_buf[out++] = v;
                    }
                }
                while (out < row_bytes) row_buf[out++] = 0;
            }
            for (int x = 0; x < w; x++) {
                if (row_buf[x >> 3] & (0x80 >> (x & 7)))
                    px[y * w + x] |= (uint32_t)(1U << p);
            }
        }
    }
    for (int i = 0; i < w * h; i++) {
        uint8_t ci = (uint8_t)(px[i] & 0xFFU);
        px[i] = 0xFF000000U | ((uint32_t)pal[ci][0] << 16) | ((uint32_t)pal[ci][1] << 8) | pal[ci][2];
    }
    free(row_buf);
    free(data);
    *out_w = w;
    *out_h = h;
    return px;
}

/* ---------- Rysowanie ekranow ---------- */
/* ---------- Ring-cache 16 ostatnio zdekodowanych okladek w RAM (0 ms przy scrollu) ---------- */
enum { COV_CACHE_N = 16 };
static struct { const Item *it; uint32_t *px; } g_cov_cache[COV_CACHE_N];
static int g_cov_next;

static void clear_cover_cache(void) {
    for (int i = 0; i < COV_CACHE_N; i++) {
        free(g_cov_cache[i].px);
        g_cov_cache[i].px = NULL;
        g_cov_cache[i].it = NULL;
    }
    g_cov_next = 0;
    g_pic_item = NULL;
    g_pic_px = NULL;
    g_pic_w = g_pic_h = 0;
}

static void load_selected_cover(const Item *it) {
    if (g_pic_item == it) return;
    g_pic_item = it;
    g_pic_px = NULL;
    g_pic_w = g_pic_h = 0;
    if (!it || !it->cover) return;

    int dw = 384, dh = 240;
    /* Najpierw sprawdz ring-cache w RAM */
    for (int i = 0; i < COV_CACHE_N; i++) {
        if (g_cov_cache[i].it == it && g_cov_cache[i].px) {
            g_pic_px = g_cov_cache[i].px;
            g_pic_w = dw;
            g_pic_h = dh;
            return;
        }
    }

    uint32_t *out_px = NULL;
    char one[64];
    const char *cover = cover_file(it->cover, one, sizeof one);
    if (!cover) return;
    const char *ext = strrchr(cover, '.');
    if (ext && !strcasecmp(ext, ".iff")) {
        int w = 0, h = 0;
        uint32_t *im = decode_ilbm(cover, &w, &h);
        if (!im || w <= 0 || h <= 0) { free(im); return; }
        out_px = malloc((size_t)dw * (size_t)dh * 4);
        if (!out_px) { free(im); return; }
        for (int j = 0; j < dh; j++) {
            int sy = j * h / dh;
            for (int i = 0; i < dw; i++) out_px[j * dw + i] = im[sy * w + (i * w / dw)];
        }
        free(im);
    }
#ifdef HAVE_STB_IMAGE
    else {
        int w = 0, h = 0, n = 0;
        unsigned char *im = stbi_load(cover, &w, &h, &n, 4);
        if (!im || w <= 0 || h <= 0) { if (im) stbi_image_free(im); return; }
        out_px = malloc((size_t)dw * (size_t)dh * 4);
        if (!out_px) { stbi_image_free(im); return; }
        for (int j = 0; j < dh; j++) {
            int sy = j * h / dh;
            for (int i = 0; i < dw; i++) {
                int sx = i * w / dw;
                unsigned char *p = im + (sy * w + sx) * 4;
                out_px[j * dw + i] = 0xFF000000U | ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
            }
        }
        stbi_image_free(im);
    }
#endif
    if (!out_px) return;
    free(g_cov_cache[g_cov_next].px);
    g_cov_cache[g_cov_next].it = it;
    g_cov_cache[g_cov_next].px = out_px;
    g_cov_next = (g_cov_next + 1) % COV_CACHE_N;
    g_pic_px = out_px;
    g_pic_w = dw;
    g_pic_h = dh;
}

static int item_is_060(const Item *it);

/* Czytelna tabelka o produkcji w prawym panelu; rysuje od y do dolu (bottom) */
static void draw_info(int rx, int y, int bottom, const Item *cur) {
    draw_text(rx + 14, y, cur->name, 2, COL_WHITE, 380);
    y += 24;
    const char *typ = cur->cat == C_DEMO ? "Demo" : cur->cat == C_GAME ? "Gra" : "Program";
    const char *fmt = cur->type == T_WHD ? (cur->slave ? "WHDLoad" : "LHA, WHDLoad") : cur->type == T_HDF ? "HDF" : "ADF";
    char rok[16] = "?", paczka[64];
    if (cur->year > 0) snprintf(rok, sizeof rok, "%d", cur->year);
    snprintf(paczka, sizeof paczka, "%s, %s", cur->source ? cur->source : "USB", fmt);
    const char *cpu = "wg ustawien";
    if (item_is_060(cur)) cpu = cur->type == T_HDF || lha_is_060(cur) ? "68060" : "68040 (060: HDF)";
    else {
        GameCfg c; int o = 0;
        if (resolve_item_cfg(cur, &c, &o) && c.profile > 0) cpu = ED_PROFS[c.profile];
    }
    char typrok[32];
    if (cur->year > 0) snprintf(typrok, sizeof typrok, "%s, %s", typ, rok); else snprintf(typrok, sizeof typrok, "%s", typ);
    const char *rows[][2] = {
        {"Typ, rok", typrok}, {"Autor", cur->pub && *cur->pub ? cur->pub : "?"},
        {"Sprzet", cur->arch ? cur->arch : "?"}, {"Paczka", paczka},
        {"Gatunek", cur->genre && *cur->genre ? cur->genre : "?"}, {"Procesor", cpu} };
    for (int i = 0; i < 6; i++, y += 23) {
        fill_rect(rx + 10, y, 388, 22, (i & 1) ? COL_PANEL : COL_PANEL2);
        draw_text(rx + 16, y + 4, rows[i][0], 2, COL_MUTED, 112);
        draw_text(rx + 134, y + 4, rows[i][1], 2, COL_TEXT, 262);
    }
    static const char *const tags[] = { "Demo", "Game", "App", "060", "AGA", "CD32", "80s", "90s",
                                        "2000s", "2010s", "2020s", "Ulubione" };
    int fx = rx + 14, lines = 1;
    y += 3;
    for (int i = 0; i < (int)(sizeof tags / sizeof tags[0]); i++) {
        if (!match_tag(cur, tags[i])) continue;
        int w = text_w(tags[i], 2) + 26;
        if (fx + w > rx + 402) { if (++lines > (bottom - y >= 90 ? 2 : 1)) break; fx = rx + 14; y += 30; }
        draw_badge(fx, y, tags[i], has_filter(tags[i]) ? COL_PICK_HI : COL_PICK, COL_WHITE, 2);
        fx += w;
    }
    y += 32;
    int n = (bottom - y) / 20;
    if (n > 0 && cur->about && *cur->about) draw_wrapped(rx + 14, y, cur->about, 2, COL_TEXT, 380, n);
}

static void draw_main(void) {
    draw_bg_gradient();
    /* Gorna belka w stylu dolnych pigulek pada */
    fill_rect(0, 0, SCR_W, 66, 0xFF0A1120U);
    fill_rect(0, 66, SCR_W, 2, COL_CYAN);
    int tx = 44;
    fill_rrect(tx, 19, 34, 28, 10, COL_PANEL2);
    draw_text(tx + 11, 26, g_kbd ? "Q" : "L", 2, COL_CYAN_HI, 0);
    tx += 46;
    for (int i = 0; i < TAB_N; i++) {
        int on = (i == (int)g_tab);
        int w = text_w(TAB_NAMES[i], 2);
        if (on) fill_rrect(tx - 10, 15, w + 20, 36, 14, COL_PICK_HI);
        draw_text(tx, 26, TAB_NAMES[i], 2, on ? COL_WHITE : COL_MUTED, 0);
        tx += w + 28;
    }
    fill_rrect(tx - 4, 19, 34, 28, 10, COL_PANEL2);
    draw_text(tx + 7, 26, g_kbd ? "E" : "R", 2, COL_CYAN_HI, 0);

    /* Po prawej: 2 czyste kapsuly — sortowanie i licznik */
    char cnt_s[32];
    snprintf(cnt_s, sizeof cnt_s, "%d/%d", g_nview ? g_sel + 1 : 0, g_nview);
    int cw = text_w(cnt_s, 2) + 22;
    int sw = text_w(SORT_NAMES[g_sort], 2) + 22;
    int cx = SCR_W - 44 - cw;
    fill_rrect(cx, 17, cw, 32, 14, COL_PANEL2);
    draw_text(cx + 11, 26, cnt_s, 2, COL_WHITE, 0);
    int sx = cx - 10 - sw;
    fill_rrect(sx, 17, sw, 32, 14, COL_PICK);
    draw_text(sx + 11, 26, SORT_NAMES[g_sort], 2, COL_WHITE, 0);
    draw_emu_badge(sx - 10 - draw_emu_badge(0, 0, g_use_full_emu, 0), 19, g_use_full_emu, 1);

    /* Pasek aktywnych filtrow */
    int fx = 48, fy = 82;
    if (g_nfilters) {
        draw_text(fx, fy + 6, "Filtry:", 2, COL_MUTED, 0); fx += 96;
        for (int i = 0; i < g_nfilters && fx < 1080; i++) {
            char lb[40], b[48]; snprintf(b, sizeof b, "%s x", filter_label(g_filters[i], lb, sizeof lb));
            draw_badge(fx, fy, b, COL_PICK_HI, COL_WHITE, 2);
            fx += text_w(b, 2) + 28;
        }
    } else {
        int hx = draw_pad_hint(fx, fy - 2, "X", COL_BTN_X, "Szukaj");
        hx = draw_pad_hint(hx, fy - 2, "MENU", COL_PICK, "Filtry");
        (void)hx;
    }

    /* Lista (zaokraglona karta) */
    fill_rrect(LIST_X - 10, LIST_Y - 10, LIST_W + 20, LIST_ROWS * ROW_H + 20, 14, COL_PANEL);
    int first = g_sel - LIST_ROWS / 2;
    if (first > g_nview - LIST_ROWS) first = g_nview - LIST_ROWS;
    if (first < 0) first = 0;
    for (int r = 0; r < LIST_ROWS && first + r < g_nview; r++) {
        int idx = first + r;
        const Item *it = g_view[idx];
        int y = LIST_Y + r * ROW_H;
        int on = (idx == g_sel);
        if (on) {
            fill_rrect(LIST_X, y + 1, LIST_W, ROW_H - 4, 10, COL_PICK);
            fill_rect(LIST_X + 2, y + 6, 4, ROW_H - 14, COL_CYAN_HI);
        }
        if (it->fav) draw_text(LIST_X + 12, y + 13, "*", 2, COL_WARN, 0);
        draw_text(LIST_X + 30, y + 13, it->name, 2, on ? COL_WHITE : COL_TEXT, 430);
        char mc[40] = "";
        if (it->year && it->arch) snprintf(mc, sizeof mc, "%d %s", it->year, it->arch);
        else if (it->year) snprintf(mc, sizeof mc, "%d", it->year);
        else if (it->arch) snprintf(mc, sizeof mc, "%s", it->arch);
        draw_text(LIST_X + 474, y + 13, mc, 2, on ? COL_WHITE : COL_CYAN_HI, 150);
        const char *pk = it->source ? it->source : "";
        const char *short_pk = !strcasecmp(pk, "AMiNIMiga") ? "AMM" :
                               !strcasecmp(pk, "AmigaVision") ? "AV" :
                               !strcasecmp(pk, "AGS") ? "AGS" :
                               it->type == T_HDF ? "HDF" : it->type == T_ADF ? "ADF" : it->slave ? "WHD" : "LHA";
        uint32_t pcol = !strcasecmp(pk, "AGS") ? COL_CYAN :
                        !strcasecmp(pk, "AmigaVision") ? COL_PURPLE :
                        !strcasecmp(pk, "AMiNIMiga") ? COL_TEAL :
                        it->type == T_HDF ? COL_AMBER : COL_PANEL2;
        draw_badge(LIST_X + LIST_W - 76, y + 6, short_pk, on ? COL_WHITE : pcol, on ? pcol : COL_WHITE, 2);
    }
    if (!g_nview) {
        draw_text(LIST_X + 120, LIST_Y + 170, "Brak wynikow / pusta lista paczek", 2, COL_WARN, 0);
        draw_text(LIST_X + 90,  LIST_Y + 210, g_kbd ? "Nacisnij M (menu):" : "Nacisnij MENU:", 2, COL_CYAN_HI, 0);
        draw_text(LIST_X + 90,  LIST_Y + 242, "-> Wyciagnij dane z paczek", 2, COL_WHITE, 0);
    }

    /* Prawy panel szczegolow (zaokraglona karta) */
    int rx = 824, rw = 408;
    fill_rrect(rx, LIST_Y - 10, rw, LIST_ROWS * ROW_H + 20, 14, COL_PANEL);
    if (g_nview > 0) {
        const Item *cur = g_view[g_sel];
        /* przy szybkim przewijaniu nie dekodujemy okladek - lista nie laguje */
        if (!g_panel_text && (!g_scrolling || g_pic_item == cur)) load_selected_cover(cur);
        if (!g_panel_text && g_pic_item == cur && g_pic_px && g_pic_w == 384 && g_pic_h == 240) {
            for (int j = 0; j < 240; j++) memcpy(g_fb + (LIST_Y + 4 + j) * SCR_W + rx + 12, g_pic_px + j * 384, 384 * 4);
            draw_info(rx, LIST_Y + 250, LIST_Y + 446, cur);
        } else draw_info(rx, LIST_Y + 2, LIST_Y + 446, cur);
        draw_card_cfg_badge(rx, cur);
    }

    if (g_msg_until > SDL_GetTicks()) {
        fill_rrect(240, 646, 800, 44, 12, COL_PANEL2);
        draw_text(270, 661, g_msg, 2, COL_WARN, 740);
    } else {
        int hx = 48, hy = 654;
        hx = draw_pad_hint(hx, hy, "A", COL_BTN_A, "Graj");
        hx = draw_pad_hint(hx, hy, "Y", COL_BTN_Y, "Ulubione");
        hx = draw_pad_hint(hx, hy, "X", COL_BTN_X, "Szukaj");
        hx = draw_pad_hint(hx, hy, "L/R", COL_PANEL2, "Zakladka");
        hx = draw_pad_hint(hx, hy, "MENU", COL_PICK, "Menu i pomoc");
        if (g_kbd) {
            hx = draw_pad_hint(hx, hy, "C", COL_PANEL2, "Ustawienia gry");
            hx = draw_pad_hint(hx, hy, "H", COL_AMBER, "Pomoc");
        }
        (void)hx;
    }
}

static void rescan_usb(void) {
    fill_rect(260, 290, 760, 120, COL_PANEL);
    draw_border(260, 290, 760, 120, 3, COL_CYAN);
    draw_text(320, 336, "Skanowanie USB i budowanie danych...", 2, COL_CYAN_HI, 0);
    if (g_tex && g_ren) {
        SDL_UpdateTexture(g_tex, NULL, g_fb, SCR_W * 4);
        SDL_RenderClear(g_ren);
        SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
        SDL_RenderPresent(g_ren);
    }
    free_loaded_data();
    find_usb_and_load();
    rebuild_view();
    show_toast("Odswiezono USB: %d pozycji, %d okladek", g_nall, g_ncov);
}

/* ---------- Offline ekstraktor danych i okladek z paczek na THEA1200 ---------- */
/* Maly przycisk pada (1 s), F10 albo F12 przerywa skan; pad czytany wprost z evdev, bo SDL jest wylaczony */
static int wait_or_cancel(pid_t pid, int max_s) {
    int fds[16], n = 0, held = 0, st = 0;
    unsigned small = 0;
    for (int i = 0; i < 16; i++) {
        char p[32]; snprintf(p, sizeof p, "/dev/input/event%d", i);
        int fd = open(p, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) fds[n++] = fd;
    }
    time_t t0 = time(NULL);
    int ok = 1;
    for (;;) {
        pid_t r = waitpid(pid, &st, WNOHANG);
        if (r == pid || (r < 0 && errno != EINTR)) break;
        int f12 = 0;
        for (int i = 0; i < n; i++) {
            struct input_event e;
            while (read(fds[i], &e, sizeof e) == (ssize_t)sizeof e) {
                if (e.type != EV_KEY) continue;
                int b = e.code - BTN_JOYSTICK;
                unsigned bit = (b >= 6 && b <= 12) ? 1u << b : (e.code >= BTN_SELECT && e.code <= BTN_MODE) ? 1u << 13 : 0;
                if (bit) small = e.value ? small | bit : small & ~bit;
                if ((e.code == KEY_F10 || e.code == KEY_F12) && e.value) f12 = 1;
            }
        }
        held = small ? held + 1 : 0;
        if (f12 || held >= 10 || time(NULL) - t0 > max_s) {
            log_msg("extractor przerwany (%s)", time(NULL) - t0 > max_s ? "limit czasu" : "pad/F12");
            kill(pid, SIGKILL);
            while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
            ok = 0;
            break;
        }
        usleep(100000);
    }
    for (int i = 0; i < n; i++) close(fds[i]);
    return ok;
}

/* Nowy indeks zastepuje stary tylko, gdy skrypt Amigi doszedl do konca */
static int commit_index(const char *pack) {
    char done[560], neu[560], idx[560], ln[600];
    snprintf(done, sizeof done, "%s/HybridOS/index/%s.done", g_usb, pack);
    snprintf(neu, sizeof neu, "%s/HybridOS/index/%s.idx.new", g_usb, pack);
    snprintf(idx, sizeof idx, "%s/HybridOS/index/%s.idx", g_usb, pack);
    int lines = 0;
    FILE *f = fopen(neu, "r");
    if (f) { while (lines < 2 && fgets(ln, sizeof ln, f)) lines++; fclose(f); }
    int ok = !access(done, F_OK) && lines >= 2 && !rename(neu, idx);
    (void)unlink(done);
    if (!ok) (void)unlink(neu);
    return ok;
}

static int run_pack_extractor(const char *pack_name, const char *cfg_rel, const char *amiga_script) {
    char cfg_src[512];
    snprintf(cfg_src, sizeof cfg_src, "%s/%s", g_usb, cfg_rel);
    if (access(cfg_src, R_OK)) return 0;

    char *pack_txt = read_file_alloc(cfg_src, 256 << 10, NULL);
    if (!pack_txt) return 0;

    char eboot[512], esdir[540], eseq[580], ecfg[512], idx_dir[512], cov_dir[512], ram_cov[128];
    snprintf(eboot, sizeof eboot, "%s/eboot", g_here);
    snprintf(esdir, sizeof esdir, "%s/S", eboot);
    snprintf(eseq, sizeof eseq, "%s/Startup-Sequence", esdir);
    snprintf(ecfg, sizeof ecfg, "%s/extract.cfg", g_here);
    snprintf(idx_dir, sizeof idx_dir, "%s/HybridOS/index", g_usb);
    snprintf(cov_dir, sizeof cov_dir, "%s/HybridOS/covers", g_usb);
    snprintf(ram_cov, sizeof ram_cov, "/tmp/hyb_cov_tmp");
    mkdir(g_here, 0755);
    mkdir(eboot, 0755);
    mkdir(esdir, 0755);
    mkdir(idx_dir, 0755);
    mkdir(cov_dir, 0755);
    mkdir(ram_cov, 0755);

    FILE *sf = fopen(eseq, "w");
    if (!sf) { free(pack_txt); return 0; }
    fputs(amiga_script, sf);
    fclose(sf);

    /* Skopiuj AmiQuit z THEA1200/whdboot/AmiQuit (76 B) do eboot/, zeby emulator sam sie zamknal! */
    char aq_src[512], aq_dst[580];
    snprintf(aq_src, sizeof aq_src, "%s/THEA1200/whdboot/AmiQuit", g_usb);
    snprintf(aq_dst, sizeof aq_dst, "%s/AmiQuit", eboot);
    long aq_len = 0;
    char *aq_buf = read_file_alloc(aq_src, 4096, &aq_len);
    if (aq_buf && aq_len > 0) {
        FILE *af = fopen(aq_dst, "wb");
        if (af) { fwrite(aq_buf, 1, (size_t)aq_len, af); fclose(af); }
    }
    free(aq_buf);

    FILE *cf = fopen(ecfg, "w");
    if (!cf) { free(pack_txt); return 0; }
    for (char *ln = strtok(pack_txt, "\r\n"); ln; ln = strtok(NULL, "\r\n")) {
        if (!strncmp(ln, "hardfile2=", 10) ||
            !strncmp(ln, "chipset=", 8) || !strncmp(ln, "chipmem_size=", 13) ||
            !strncmp(ln, "fastmem_size=", 13) || !strncmp(ln, "z3mem_size=", 11) ||
            !strncmp(ln, "cpu_model=", 10)) {
            fprintf(cf, "%s\n", ln);
        }
    }
    /* Wybierz pewny, istniejacy Kickstart (AmigaVision.rom lub systemowy/USB kick40068.A1200) */
    char kick_path[512] = "/usr/share/amiberry/kickstarts/kick40068.A1200";
    if (!strcasecmp(pack_name, "AmigaVision")) {
        char avk[512]; snprintf(avk, sizeof avk, "%s/AmigaVision/AmigaVision.rom", g_usb);
        if (!access(avk, R_OK)) snprintf(kick_path, sizeof kick_path, "%s", avk);
    } else if (access(kick_path, R_OK)) {
        char usbk[512]; snprintf(usbk, sizeof usbk, "%s/THEA1200/Kickstarts/kick40068.A1200", g_usb);
        if (!access(usbk, R_OK)) snprintf(kick_path, sizeof kick_path, "%s", usbk);
    }
    log_msg("extractor %s kickstart: %s", pack_name, kick_path);
    fprintf(cf,
        "kickstart_rom_file=%s\n"
        "cpu_speed=max\ncachesize=0\n"
        "filesystem2=ro,HBOOT0:HBOOT:%s,10\n"
        "filesystem2=rw,HOUT0:OUT:%s/HybridOS,0\n"
        "filesystem2=rw,HCOV0:COV:%s,0\n",
        kick_path, eboot, g_usb, ram_cov);
    fclose(cf);
    free(pack_txt);

    fill_rect(220, 290, 840, 120, COL_PANEL);
    draw_border(220, 290, 840, 120, 3, COL_CYAN);
    char msgbuf[128];
    snprintf(msgbuf, sizeof msgbuf, "Wyciaganie danych z paczki %s...", pack_name);
    draw_text(270, 336, msgbuf, 2, COL_CYAN_HI, 0);
    present_fb();

    char *arg[] = {
        "/usr/bin/amiberry", "-G", "-ssoe",
        "-s", "amiberry.ignore_gui=yes",
        "--model", "A1200R310",
        "--config-overlay", ecfg,
        NULL
    };
    video_shutdown();
    pid_t pid = fork();
    if (pid == 0) {
        execv("/usr/bin/amiberry", arg);
        _exit(127);
    }
    int ran = pid > 0 && wait_or_cancel(pid, 20 * 60);
    video_init();
    int ok = commit_index(pack_name);
    log_msg("extractor %s: %s", pack_name, ran && ok ? "OK" : "nieudany, zostaje stary indeks");
    return ran && ok;
}

static void count_idx_stats(const char *idx_path, int *out_g, int *out_d) {
    *out_g = 0; *out_d = 0;
    FILE *f = fopen(idx_path, "r");
    if (!f) return;
    char ln[512];
    while (fgets(ln, sizeof ln, f)) {
        char *t1 = strchr(ln, '\t'); if (!t1) continue;
        char *t2 = strchr(t1 + 1, '\t'); if (!t2) continue;
        char *t3 = strchr(t2 + 1, '\t'); if (!t3) continue;
        char c = t3[1];
        if (c == 'D' || c == 'd') (*out_d)++;
        else (*out_g)++;
    }
    fclose(f);
}

static int count_files_in_dir(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d))) if (e->d_name[0] != '.') n++;
    closedir(d);
    return n;
}

static void draw_extract_progress(int step, int total, const char *names[], int done_g[], int done_d[], int state[], int cov_n) {
    fill_rect(0, 0, SCR_W, SCR_H, COL_BG);
    fill_rect(120, 96, 1040, 528, COL_PANEL);
    draw_border(120, 96, 1040, 528, 3, COL_CYAN);
    int pct = total > 0 ? (step * 100) / total : 100;
    char hdr[96];
    snprintf(hdr, sizeof hdr, "EKSTRAKCJA PACZEK  (%d/%d)  %d%%", step, total, pct);
    draw_text(168, 134, hdr, 3, COL_WHITE, 0);

    /* Pasek postepu */
    fill_rect(168, 194, 944, 34, COL_PANEL2);
    draw_border(168, 194, 944, 34, 2, COL_BORDER);
    int bar_w = (936 * pct) / 100;
    if (bar_w > 0) fill_rect(172, 198, bar_w, 26, COL_CYAN_HI);

    for (int i = 0; i < total; i++) {
        int ry = 266 + i * 74;
        fill_rect(168, ry, 944, 58, state[i] == 1 ? COL_PICK : COL_PANEL2);
        const char *st_txt = state[i] == 2 ? "[OK]" : state[i] == 1 ? "[..]" : "[  ]";
        uint32_t st_col = state[i] == 2 ? 0xFF4ADE80U : state[i] == 1 ? COL_WARN : COL_DIM;
        draw_text(188, ry + 20, st_txt, 2, st_col, 0);
        draw_text(256, ry + 20, names[i], 2, COL_WHITE, 260);
        char info[120];
        if (state[i] == 2) snprintf(info, sizeof info, "%d gier, %d dem", done_g[i], done_d[i]);
        else if (state[i] == 1) snprintf(info, sizeof info, "Skanowanie przez Amiberry...");
        else snprintf(info, sizeof info, "Oczekuje");
        draw_text(520, ry + 20, info, 2, state[i] == 2 ? COL_CYAN_HI : COL_MUTED, 560);
    }

    char foot[128];
    snprintf(foot, sizeof foot, "Okladki w HybridOS/covers/: %d plikow  |  Wszystko offline na THEA1200", cov_n);
    draw_text(168, 558, foot, 2, COL_MUTED, 940);
    present_fb();
}

static int find_first_cfg(const char *usb, const char *pack_dir, char *out_rel, size_t cap);
static int extract_all_packs_offline(void) {
    if (!*g_usb) return 0;
    const char *pnames[3], *pcfgs[3], *pscripts[3];
    int total = 0;

    /* Generator szybkiego skryptu AGS: bez ALL, iteracja po literach 0..Z (sekundy zamiast minut!) */
    static char ags_script[16384];
    {
        size_t off = 0;
        const char *letters = "0ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        off += (size_t)snprintf(ags_script + off, sizeof ags_script - off,
            "FailAt 21\n"
            "DH0:C/Assign C: DH0:C >NIL:\n"
            ""
            "DH0:C/Assign T: RAM: >NIL:\n"
            "DH0:C/Assign ENV: RAM: >NIL:\n"
            "Echo \"[HybridOS] Szybki skan AGS (0..Z, bez ALL)...\"\n"
            "Echo \"# AGS.idx\" >OUT:index/AGS.idx.new\n");
        for (int i = 0; letters[i] && off < sizeof ags_script - 320; i++) {
            char ch = letters[i];
            off += (size_t)snprintf(ags_script + off, sizeof ags_script - off,
                "Echo \"[AGS] Litera %c...\"\n"
                "If EXISTS DH3:Game/%c\n"
                "  DH0:C/List DH3:Game/%c DIRS LFORMAT=\"%%n\tDH3:Game/%c/%%n\tAGS/Amiga Game Selector.cfg\tG\t%%n\" >>OUT:index/AGS.idx.new\n"
                "EndIf\n"
                "If EXISTS DH3:Demo/%c\n"
                "  DH0:C/List DH3:Demo/%c DIRS LFORMAT=\"%%n\tDH3:Demo/%c/%%n\tAGS/Amiga Game Selector.cfg\tD\t%%n\" >>OUT:index/AGS.idx.new\n"
                "EndIf\n",
                ch, ch, ch, ch, ch, ch, ch);
        }
        off += (size_t)snprintf(ags_script + off, sizeof ags_script - off,
            "Echo \"[HybridOS] Laduje Copy do RAM (10x szybciej)...\"\n"
            "Resident DH0:C/Copy PURE\n"
            "Echo \"[HybridOS] Szukam okladek dem AGS (-1.iff)...\"\n"
            "DH0:C/List \"DH2:AGS2/-  Demos - 0-Z.ags\" ALL FILES PAT=\"#?-1.iff\" LFORMAT=\"Copy *\"%%p%%n*\" COV: QUIET\" >RAM:cp_dem.sh\n"
            "Echo \"[HybridOS] Kopiuje okladki dem AGS do RAM...\"\n"
            "DH0:C/Execute RAM:cp_dem.sh\n"
            "Echo \"[HybridOS] Szukam okladek gier AGS (-1.iff)...\"\n"
            "DH0:C/List \"DH2:AGS2/+  Games - 0-Z.ags\" ALL FILES PAT=\"#?-1.iff\" LFORMAT=\"Copy *\"%%p%%n*\" COV: QUIET\" >RAM:cp_gam.sh\n"
            "Echo \"[HybridOS] Kopiuje okladki gier AGS do RAM...\"\n"
            "DH0:C/Execute RAM:cp_gam.sh\n"
            "Echo \"[HybridOS] [##########] 100%% AGS GOTOWE!\"\n"
            "Echo ok >OUT:index/AGS.done\n"
            "If EXISTS HBOOT0:AmiQuit\n"
            "  HBOOT0:AmiQuit\n"
            "EndIf\n");
    }

    static char rel_ags[256], rel_amm[256], rel_av[256];
    int has_ags = find_first_cfg(g_usb, "AGS", rel_ags, sizeof rel_ags) || find_first_cfg(g_usb, "MegaAGS", rel_ags, sizeof rel_ags);
    int has_amm = find_first_cfg(g_usb, "AMiNIMiga", rel_amm, sizeof rel_amm);
    int has_av  = find_first_cfg(g_usb, "AmigaVision", rel_av, sizeof rel_av);
    if (has_ags) {
        pnames[total] = "AGS";
        pcfgs[total] = rel_ags;
        pscripts[total] = ags_script;
        total++;
    }
    /* Generator szybkiego skryptu AMiNIMiga: iteracja po literach 0..Z */
    static char amm_script[16384];
    {
        size_t off = 0;
        const char *letters = "0ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        off += (size_t)snprintf(amm_script + off, sizeof amm_script - off,
            "FailAt 21\nDH0:C/Assign C: DH0:C >NIL:\nDH0:C/Assign T: RAM: >NIL:\nDH0:C/Assign ENV: RAM: >NIL:\n"
            "Echo \"[HybridOS] Szybki skan AMiNIMiga (0..Z)...\"\n"
            "Echo \"# AMiNIMiga.idx\" >OUT:index/AMiNIMiga.idx.new\n");
        for (int i = 0; letters[i] && off < sizeof amm_script - 420; i++) {
            char ch = letters[i];
            off += (size_t)snprintf(amm_script + off, sizeof amm_script - off,
                "Echo \"[AMiNIMiga] Litera %c...\"\n"
                "If EXISTS DH4:AGames/%c\n"
                "  DH0:C/List DH4:AGames/%c DIRS LFORMAT=\"%%n\tDH4:AGames/%c/%%n\tAMiNIMiga/AMiNIMiga-v212FH(TheA1200).cfg\tG\t%%n\" >>OUT:index/AMiNIMiga.idx.new\n"
                "EndIf\n"
                "If EXISTS WHD1:Demo/%c\n"
                "  DH0:C/List WHD1:Demo/%c DIRS LFORMAT=\"%%n\tWHD1:Demo/%c/%%n\tAMiNIMiga/AMiNIMiga-v212FH(TheA1200).cfg\tD\t%%n\" >>OUT:index/AMiNIMiga.idx.new\n"
                "EndIf\n"
                "If EXISTS DH5:Game/%c\n"
                "  DH0:C/List DH5:Game/%c DIRS LFORMAT=\"%%n\tDH5:Game/%c/%%n\tAMiNIMiga/AMiNIMiga-v212FH(TheA1200).cfg\tG\t%%n\" >>OUT:index/AMiNIMiga.idx.new\n"
                "EndIf\n",
                ch, ch, ch, ch, ch, ch, ch, ch, ch, ch);
        }
        off += (size_t)snprintf(amm_script + off, sizeof amm_script - off,
            "Echo \"[HybridOS] [##########] 100%% AMiNIMiga GOTOWE!\"\n"
            "Echo ok >OUT:index/AMiNIMiga.done\n"
            "If EXISTS HBOOT0:AmiQuit\n  HBOOT0:AmiQuit\nEndIf\n");
    }

    /* Generator szybkiego skryptu AmigaVision: iteracja po literach 0..Z */
    static char av_script[16384];
    {
        size_t off = 0;
        const char *letters = "0ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        off += (size_t)snprintf(av_script + off, sizeof av_script - off,
            "FailAt 21\nDH0:C/Assign C: DH0:C >NIL:\nDH0:C/Assign T: RAM: >NIL:\nDH0:C/Assign ENV: RAM: >NIL:\n"
            "Echo \"[HybridOS] Szybki skan AmigaVision (0..Z)...\"\n"
            "Echo \"# AmigaVision.idx\" >OUT:index/AmigaVision.idx.new\n");
        for (int i = 0; letters[i] && off < sizeof av_script - 320; i++) {
            char ch = letters[i];
            off += (size_t)snprintf(av_script + off, sizeof av_script - off,
                "Echo \"[AmigaVision] Litera %c...\"\n"
                "If EXISTS DH1:WHD/G/%c\n"
                "  DH0:C/List DH1:WHD/G/%c DIRS LFORMAT=\"%%n\tDH1:WHD/G/%c/%%n\tAmigaVision/AmigaVision.cfg\tG\t%%n\" >>OUT:index/AmigaVision.idx.new\n"
                "EndIf\n"
                "If EXISTS DH1:WHD/D/%c\n"
                "  DH0:C/List DH1:WHD/D/%c DIRS LFORMAT=\"%%n\tDH1:WHD/D/%c/%%n\tAmigaVision/AmigaVision.cfg\tD\t%%n\" >>OUT:index/AmigaVision.idx.new\n"
                "EndIf\n",
                ch, ch, ch, ch, ch, ch, ch);
        }
        off += (size_t)snprintf(av_script + off, sizeof av_script - off,
            "Echo \"[HybridOS] [##########] 100%% AmigaVision GOTOWE!\"\n"
            "Echo ok >OUT:index/AmigaVision.done\n"
            "If EXISTS HBOOT0:AmiQuit\n  HBOOT0:AmiQuit\nEndIf\n");
    }

    if (has_amm) {
        pnames[total] = "AMiNIMiga";
        pcfgs[total] = rel_amm;
        pscripts[total] = amm_script;
        total++;
    }
    if (has_av) {
        pnames[total] = "AmigaVision";
        pcfgs[total] = rel_av;
        pscripts[total] = av_script;
        total++;
    }

    if (!total) { show_toast("Nie znaleziono paczek AGS/AMiNIMiga/AmigaVision"); return 0; }

    int done_g[3] = {0}, done_d[3] = {0}, state[3] = {0};
    char cov_dir[512];
    snprintf(cov_dir, sizeof cov_dir, "%s/HybridOS/covers", g_usb);

    int good = 0, ags_ok = 0;
    (void)system("rm -rf /tmp/hyb_cov_tmp");
    for (int i = 0; i < total; i++) {
        state[i] = 1;
        draw_extract_progress(i, total, pnames, done_g, done_d, state, count_files_in_dir("/tmp/hyb_cov_tmp"));
        SDL_Delay(600);
        if (run_pack_extractor(pnames[i], pcfgs[i], pscripts[i])) {
            good++;
            if (!strcmp(pnames[i], "AGS")) ags_ok = 1;
        }
        char idxp[512];
        snprintf(idxp, sizeof idxp, "%s/HybridOS/index/%s.idx", g_usb, pnames[i]);
        count_idx_stats(idxp, &done_g[i], &done_d[i]);
        state[i] = 2;
        draw_extract_progress(i + 1, total, pnames, done_g, done_d, state, count_files_in_dir("/tmp/hyb_cov_tmp"));
        SDL_Delay(700);
    }

    /* Pakuj okladki z RAM (/tmp/hyb_cov_tmp) JEDNYM ciaglym zapisem do covers_ags.tar */
    int cov_ram = count_files_in_dir("/tmp/hyb_cov_tmp");
    if (cov_ram > 0 && ags_ok) {
        fill_rect(168, 548, 944, 48, COL_PICK);
        char pmsg[128];
        snprintf(pmsg, sizeof pmsg, "Pakowanie %d okladek do covers_ags.tar (prosze czekac)...", cov_ram);
        draw_text(188, 564, pmsg, 2, COL_WHITE, 900);
        present_fb();

        char tcmd[640];
        snprintf(tcmd, sizeof tcmd, "tar -cf - -C /tmp/hyb_cov_tmp . 2>/dev/null | dd obs=1M of=\"%s/HybridOS/covers_ags.tar.tmp\" 2>/dev/null && "
                 "mv -f \"%s/HybridOS/covers_ags.tar.tmp\" \"%s/HybridOS/covers_ags.tar\"", g_usb, g_usb, g_usb);
        log_msg("pakowanie %d okladek do covers_ags.tar...", cov_ram);
        int rc = system(tcmd); (void)rc;
        log_msg("covers_ags.tar rc=%d", rc);
    }

    (void)system("rm -rf /tmp/hyb_cov_tmp"); /* okladki nie moga zostac w RAM */
    draw_extract_progress(total, total, pnames, done_g, done_d, state, cov_ram);
    fill_rect(168, 548, 944, 48, 0xFF0F766EU);
    draw_text(188, 564, good == total ? "GOTOWE! Wczytywanie listy gier i okladek..." : "Czesc paczek nieudana - zostaja stare listy", 2, COL_WHITE, 900);
    present_fb();
    SDL_Delay(1200);
    rescan_usb();
    show_toast("Paczki: %d z %d OK. Razem: %d pozycji, %d okladek", good, total, g_nall, g_ncov);
    return good == total;
}

static void ask(int what);
static void editor_save(void);
#include "hybridos_edit_ui.inc"
/* ---------- Jedno okno potwierdzenia dla calej karuzeli: A = tak, B = nie ---------- */
static void ask(int what) { g_cfm = what; g_page = PAGE_CONFIRM; }

static void draw_confirm_overlay(void) {
    static const char *const q[][2] = {
        {"", ""},
        {"Wyciagnac dane z paczek?", "To dlugo trwa i konsola bedzie w tym czasie zajeta."},
        {"Przejsc do pulpitu Linux?", "Karuzela wroci po wyjsciu z pulpitu."},
        {"Wyjsc z Hybrid OS?", "Wrocisz do menu THEA1200."},
        {"Zapisac zmiany w ustawieniach?", "NIE = ustawienia zostana takie jak przed edycja."},
        {"Przywrocic ustawienia z bazy?", "Twoje wlasne ustawienia tej gry zostana usuniete."} };
    int x = 220, y = 230, w = 840, h = 240;
    fill_rrect(x - 4, y - 4, w + 8, h + 8, 20, COL_CYAN);
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 40, y + 40, q[g_cfm][0], 3, COL_WHITE, w - 60);
    draw_text(x + 40, y + 100, q[g_cfm][1], 2, COL_MUTED, w - 60);
    int hx = draw_pad_hint(x + 40, y + 170, "A", COL_BTN_A, "TAK");
    hx = draw_pad_hint(hx + 30, y + 170, "B", COL_BTN_B, "NIE");
    if (g_cfm == CFM_SAVE) draw_pad_hint(hx + 30, y + 170, "X", COL_BTN_X, "Wroc do edycji");
}

/* Okno przy starcie, gdy gra ma zapisy: od poczatku albo ktorys slot */
static int slot_rows(int *slots) {
    int n = 0;
    slots[n++] = 0;
    for (int i = 1; i <= SLOT_N; i++) if (slot_time(g_slot_item, i)) slots[n++] = i;
    return n;
}

static void start_item(const Item *it) {
    g_slot_item = it; g_slot_at = 0; g_resume_slot = 0;
    g_slot_full = item_wants_full(it);
    int slots[SLOT_N + 1];
    if (!g_slot_full && slot_rows(slots) > 1) g_page = PAGE_SLOTS;
    else launch_item(it);
}

static void draw_slots_overlay(void) {
    int slots[SLOT_N + 1], n = slot_rows(slots);
    int x = 300, y = 150, w = 680, h = 420;
    fill_rrect(x - 4, y - 4, w + 8, h + 8, 20, COL_CYAN);
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 40, y + 30, "ZAPISANE GRY", 3, COL_WHITE, w - 60);
    draw_text(x + 40, y + 72, g_slot_item->name, 2, COL_MUTED, w - 80);
    for (int i = 0; i < n; i++) {
        char line[64] = "GRAJ OD POCZATKU";
        if (slots[i]) {
            time_t t = slot_time(g_slot_item, slots[i]); struct tm tm;
            localtime_r(&t, &tm);
            snprintf(line, sizeof line, "SLOT %d    %02d.%02d.%d  %02d:%02d", slots[i],
                     tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, tm.tm_hour, tm.tm_min);
        }
        int ry = y + 110 + i * 46;
        if (i == g_slot_at) fill_rrect(x + 30, ry, w - 60, 40, 10, COL_PICK);
        draw_text(x + 50, ry + 12, line, 2, i == g_slot_at ? COL_WHITE : COL_TEXT, w - 100);
    }
    int hx = draw_pad_hint(x + 40, y + h - 50, "A", COL_BTN_A, "URUCHOM");
    draw_pad_hint(hx + 30, y + h - 50, "B", COL_BTN_B, "WSTECZ");
}

static void slots_action(char act) {
    int slots[SLOT_N + 1], n = slot_rows(slots);
    if (act == 'U') g_slot_at = (g_slot_at + n - 1) % n;
    else if (act == 'D') g_slot_at = (g_slot_at + 1) % n;
    else if (act == 'B') g_page = PAGE_LIST;
    else if (act == 'A') { g_page = PAGE_LIST; g_resume_slot = slots[g_slot_at]; launch_item(g_slot_item); }
}

/* Po wyjsciu ze stocka: do ktorego slotu zapisac */
static void draw_save_overlay(void) {
    int x = 300, y = 150, w = 680, h = 420;
    fill_rrect(x - 4, y - 4, w + 8, h + 8, 20, COL_CYAN);
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 40, y + 30, "ZAPISAC GRE?", 3, COL_WHITE, w - 60);
    draw_text(x + 40, y + 72, g_slot_item->name, 2, COL_MUTED, w - 80);
    for (int i = 0; i <= SLOT_N; i++) {
        char line[64] = "NIE ZAPISUJ";
        if (i) {
            time_t t = slot_time(g_slot_item, i); struct tm tm;
            if (t) { localtime_r(&t, &tm); snprintf(line, sizeof line, "SLOT %d    %02d.%02d.%d  %02d:%02d  (nadpisz)", i,
                     tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, tm.tm_hour, tm.tm_min); }
            else snprintf(line, sizeof line, "SLOT %d    PUSTY", i);
        }
        int ry = y + 110 + i * 46;
        if (i == g_slot_at) fill_rrect(x + 30, ry, w - 60, 40, 10, COL_PICK);
        draw_text(x + 50, ry + 12, line, 2, i == g_slot_at ? COL_WHITE : COL_TEXT, w - 100);
    }
    int hx = draw_pad_hint(x + 40, y + h - 50, "A", COL_BTN_A, "WYBIERZ");
    draw_pad_hint(hx + 30, y + h - 50, "B", COL_BTN_B, "NIE ZAPISUJ");
}

static void save_action(char act) {
    if (act == 'U') g_slot_at = (g_slot_at + SLOT_N) % (SLOT_N + 1);
    else if (act == 'D') g_slot_at = (g_slot_at + 1) % (SLOT_N + 1);
    else if (act == 'B' || (act == 'A' && !g_slot_at)) g_page = PAGE_LIST;
    else if (act == 'A') {
        char d[600], up[600]; int ok = 1;
        state_dir(g_slot_item, d, sizeof d);
        snprintf(up, sizeof up, "%s/HybridOS/saves", g_usb);
        mkdir(up, 0755); mkdir(d, 0755);
        for (int i = 0; i < 3; i++) {
            char a[64], b[700];
            snprintf(a, sizeof a, "/tmp/amiberry/restore.%s", STK_EXT[i]);
            snprintf(b, sizeof b, "%s/slot%d.stock.%s", d, g_slot_at, STK_EXT[i]);
            if (!copy_state(a, b) && i < 2) ok = 0;
        }
        sync();
        show_toast(ok ? "Zapisano" : "Blad zapisu na pendrive");
        g_page = PAGE_LIST;
    }
}

static void confirm_action(char act) {
    if (g_cfm == CFM_SAVE && act == 'X') { g_page = PAGE_EDIT; return; }
    if (act != 'A' && act != 'B') return;
    int yes = (act == 'A'), what = g_cfm;
    g_page = (!yes && what == CFM_RESTORE) ? PAGE_EDIT : PAGE_LIST;
    if (!yes) return;
    if (what == CFM_EXTRACT) extract_all_packs_offline();
    else if (what == CFM_LINUX) { g_exit_code = 77; g_quit = 1; }
    else if (what == CFM_EXIT) { g_exit_code = 0; g_quit = 1; }
    else editor_save();
}

/* ---------- Ekran pomocy (pad lub klawiatura, zaleznie od tego, czego uzyto) ---------- */
static void draw_help_overlay(void) {
    typedef struct { const char *btn; uint32_t col; const char *what; } Row;
    const Row pad[] = {
        {"+|", COL_PANEL2, "poprzednia / nastepna gra"}, {"+-", COL_PANEL2, "skok o cala strone"},
        {"L/R", COL_PANEL2, "zakladki u gory"}, {"A", COL_BTN_A, "uruchom gre"},
        {"Y", COL_BTN_Y, "dodaj / usun z ulubionych"}, {"X", COL_BTN_X, "szukaj (klawiatura na ekranie)"},
        {"MENU", COL_PICK, "menu: ustawienia gry, filtry, emulator"}, {"B", COL_BTN_B, "wstecz (w oknach)"} };
    const Row kbd[] = {
        {"GORA/DOL", COL_PANEL2, "poprzednia / nastepna gra"}, {"LEWO/PRAWO", COL_PANEL2, "skok o cala strone"},
        {"Q/E", COL_PANEL2, "zakladki u gory"}, {"ENTER", COL_BTN_A, "uruchom gre"},
        {"F", COL_BTN_Y, "dodaj / usun z ulubionych"}, {"X", COL_BTN_X, "szukaj"}, {"M", COL_PICK, "menu"},
        {"C", COL_PANEL2, "ustawienia tej gry"}, {"F4/F8", COL_PANEL2, "sortowanie / filtry"},
        {"ESC", COL_RED, "wstecz (w oknach)"}, {"H", COL_AMBER, "ta pomoc"} };
    const Row *rows = g_kbd ? kbd : pad;
    int n = g_kbd ? 11 : 8, x = 160, y = 40, w = 960, h = 640, step = g_kbd ? 33 : 40;
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 36, y + 24, g_kbd ? "POMOC - KLAWIATURA" : "POMOC - PAD THEA1200", 3, COL_WHITE, 0);
    fill_rect(x + 36, y + 62, w - 72, 2, COL_CYAN);
    for (int i = 0; i < n; i++) {
        int ry = y + 76 + i * step;
        draw_pad_hint(x + 48, ry, rows[i].btn, rows[i].col, "");
        draw_text(x + 250, ry + 7, rows[i].what, 2, COL_TEXT, 660);
    }
    static const char *const notes[] = {
        "",
        "HOME w grze: stock wychodzi i pyta o zapis; FULL: wychodzi od razu, bez zapisu.",
        "Pendrive musi miec paczke THEA1200 WHDLoad od Retro Games.",
        "Gra nie dziala? W jej ustawieniach zmien profil lub emulator." };
    for (int i = 1; i < 4; i++) draw_text(x + 48, y + 452 + i * 28, notes[i], 2, COL_MUTED, 860);
    int bx = x + 48;
    static const char *const emu_what[] = { "z konsoli", "z pendrive", "demka HDF" };
    for (int k = 0; k < 3; k++) {
        bx += draw_emu_badge(bx, y + 438, k, 1) + 10;
        draw_text(bx, y + 445, emu_what[k], 2, COL_TEXT, 0);
        bx += text_w(emu_what[k], 2) + 30;
    }
    draw_pad_hint(x + 36, y + h - 44, "B", COL_BTN_B, "Zamknij pomoc");
}

/* Menu w dwoch poziomach: codzienne rzeczy na wierzchu, reszta w "Wiecej" */
enum { MI_HELP, MI_GAME, MI_SEARCH, MI_FILTERS, MI_SORT, MI_EMU, MI_PANEL, MI_MORE, MI_EXTRACT, MI_REFRESH, MI_LINUX, MI_EXIT, MI_BACK };
static const int MENU_MAIN[] = { MI_HELP, MI_GAME, MI_SEARCH, MI_FILTERS, MI_SORT, MI_EMU, MI_PANEL, MI_MORE };
static const int MENU_MORE[] = { MI_EXTRACT, MI_REFRESH, MI_LINUX, MI_EXIT, MI_BACK };
static int menu_n(void) { return g_menu_sub ? 5 : 8; }
static int menu_id(void) { return g_menu_sub ? MENU_MORE[g_menu_at] : MENU_MAIN[g_menu_at]; }

static void draw_menu_overlay(void) {
    static const char *const label[] = {
        "Pomoc", "Ustawienia tej gry", "Szukaj gry", "Filtry", "Sortowanie", "Emulator", "Panel po prawej", "Wiecej...",
        "Wyciagnij dane z paczek", "Odswiez pendrive", "Pulpit Linux", "Wyjdz do menu THEA1200", "Wroc" };
    static const char *const about[] = {
        "Co robi ktory przycisk.", "Amiga, pamiec, emulator zaznaczonej gry.", "Znajdz gre po nazwie.",
        "Pokaz np. tylko dema albo tylko AGA.", "Lewo/prawo zmienia kolejnosc listy.",
        "Lewo/prawo: STOCK (z konsoli) albo FULL (z pendrive).", "Okladka z tabelka albo sama tabelka z dluzszym opisem.", "Paczki, odswiezanie, Linux, wyjscie.",
        "Czyta gry i okladki z paczek. Dlugo trwa.", "Wczytaj liste od nowa po dograniu plikow.",
        "Osobny system 64-bit.", "Zamyka Hybrid OS.", "Wraca do glownego menu." };
    int n = menu_n(), x = 300, w = 680, h = 190 + n * 54, y = (SCR_H - h) / 2;
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 36, y + 22, g_menu_sub ? "WIECEJ" : "MENU", 3, COL_WHITE, 0);
    draw_text(x + w - 160, y + 30, "v" HYB_VERSION, 2, COL_MUTED, 0);
    fill_rect(x + 36, y + 56, w - 72, 2, COL_CYAN);
    for (int i = 0; i < n; i++) {
        int id = g_menu_sub ? MENU_MORE[i] : MENU_MAIN[i];
        int ry = y + 68 + i * 54;
        int on = (i == g_menu_at);
        if (on) {
            fill_rrect(x + 24, ry, w - 48, 48, 10, COL_PICK);
            fill_rect(x + 26, ry + 8, 4, 32, COL_CYAN_HI);
        }
        draw_text(x + 42, ry + 17, label[id], 2, on ? COL_WHITE : COL_TEXT, 0);
        if (id == MI_SORT) draw_badge(x + w - 150, ry + 11, SORT_NAMES[g_sort], COL_PANEL2, COL_CYAN_HI, 2);
        if (id == MI_EMU) draw_emu_badge(x + w - 150, ry + 10, g_use_full_emu, 1);
        if (id == MI_PANEL) draw_badge(x + w - 170, ry + 11, g_panel_text ? "OPIS" : "OKLADKA", COL_PANEL2, COL_CYAN_HI, 2);
        if (id == MI_FILTERS && g_nfilters) {
            char b[24]; snprintf(b, sizeof b, "%d wlacz.", g_nfilters);
            draw_badge(x + w - 170, ry + 11, b, COL_PICK_HI, COL_WHITE, 2);
        }
    }
    draw_text(x + 36, y + h - 98, about[menu_id()], 2, COL_WARN, w - 72);
    int hx = draw_pad_hint(x + 36, y + h - 48, "A", COL_BTN_A, "Wybierz");
    draw_pad_hint(hx, y + h - 48, "B", COL_BTN_B, "Wstecz");
}

static void toggle_emulator(void) {
    if (!g_use_full_emu && !have_full()) { show_toast("Brak emulatora FULL na pendrivie"); return; }
    g_use_full_emu = !g_use_full_emu;
    if (*g_usb) {
        char em[512]; snprintf(em, sizeof em, "%s/HybridOS/emu_mode.txt", g_usb);
        FILE *ef = fopen(em, "w"); if (ef) { fprintf(ef, "%s\n", g_use_full_emu ? "full" : "stock"); fclose(ef); }
    }
    show_toast("Emulator: %s", g_use_full_emu ? "FULL (z pendrive)" : "STOCK (z konsoli)");
}

static void menu_action(char act) {
    int n = menu_n(), id = menu_id();
    if (act == 'U') g_menu_at = (g_menu_at + n - 1) % n;
    else if (act == 'D') g_menu_at = (g_menu_at + 1) % n;
    else if (act == 'M') g_page = PAGE_LIST;
    else if (act == 'B') {
        if (g_menu_sub) { g_menu_sub = 0; g_menu_at = 7; } else g_page = PAGE_LIST;
    } else if ((act == 'L' || act == 'R') && id == MI_SORT) {
        g_sort = (SortMode)((g_sort + (act == 'L' ? SORT_N - 1 : 1)) % SORT_N); rebuild_view();
    } else if ((act == 'L' || act == 'R') && id == MI_EMU) toggle_emulator();
    else if ((act == 'L' || act == 'R' || act == 'A') && id == MI_PANEL) { g_panel_text = !g_panel_text; save_my_filters(); }
    else if (act == 'A') switch (id) {
        case MI_HELP: g_page = PAGE_HELP; break;
        case MI_GAME: if (g_nview > 0) open_item_editor(g_view[g_sel]); break;
        case MI_SEARCH: g_search[0] = 0; g_search_len = 0; g_page = PAGE_SEARCH; break;
        case MI_FILTERS: g_page = PAGE_FILTERS; break;
        case MI_SORT: g_sort = (SortMode)((g_sort + 1) % SORT_N); rebuild_view(); break;
        case MI_EMU: toggle_emulator(); break;
        case MI_MORE: g_menu_sub = 1; g_menu_at = 0; break;
        case MI_EXTRACT: ask(CFM_EXTRACT); break;
        case MI_REFRESH: rescan_usb(); g_page = PAGE_LIST; break;
        case MI_LINUX: {
            char lp[600]; snprintf(lp, sizeof lp, "%s/HybridOS/run_fb_launcher.sh", g_usb);
            if (access(lp, R_OK)) show_toast("Brak Linuxa na pendrivie"); else ask(CFM_LINUX);
            break;
        }
        case MI_EXIT: ask(CFM_EXIT); break;
        case MI_BACK: g_menu_sub = 0; g_menu_at = 7; break;
    }
}

static void draw_filters_overlay(void) {
    int x = 140, y = 40, w = 1000, h = 642;
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 36, y + 26, "FILTRY  (A: tylko / bez / wylacz)", 2, COL_CYAN_HI, 0);
    char cnt[48]; snprintf(cnt, sizeof cnt, "Wynikow: %d", g_nview);
    int cw_cnt = text_w(cnt, 2) + 22;
    fill_rrect(x + w - 36 - cw_cnt, y + 19, cw_cnt, 32, 14, COL_PANEL2);
    draw_text(x + w - 36 - cw_cnt + 11, y + 28, cnt, 2, COL_WHITE, 0);

    /* Pasek aktywnych filtrow */
    int fx = x + 36, fy = y + 60;
    if (g_nfilters) {
        draw_text(fx, fy + 6, "Aktywne:", 2, COL_MUTED, 0); fx += 108;
        for (int i = 0; i < g_nfilters && fx < x + w - 120; i++) {
            char lb[40], b[48]; snprintf(b, sizeof b, "%s x", filter_label(g_filters[i], lb, sizeof lb));
            draw_badge(fx, fy, b, COL_PICK_HI, COL_WHITE, 2);
            fx += text_w(b, 2) + 28;
        }
    } else {
        draw_text(fx, fy + 6, "Wybierz tagi ponizej albo nacisnij X, aby wpisac wlasny filtr", 2, COL_DIM, w - 80);
    }

    int cw = 148, ch = 64, gx = x + 32, gy = y + 112, gap = 12;
    for (int i = 0; i < FP_N; i++) {
        int col = i % FP_COLS, row = i / FP_COLS;
        int tx = gx + col * (cw + gap), ty = gy + row * (ch + gap);
        int is_clear = !strcasecmp(FP_TAGS[i], "Clear");
        int is_done = !strcasecmp(FP_TAGS[i], "Done");
        char neg[24]; snprintf(neg, sizeof neg, "-%s", FP_TAGS[i]);
        int active = !is_clear && !is_done && has_filter(FP_TAGS[i]);
        int without = !is_clear && !is_done && has_filter(neg);
        uint32_t bg = is_clear ? COL_RED : is_done ? COL_OK : active ? COL_PICK_HI : without ? 0xFF8A2A2AU : COL_PANEL2;
        if (i == g_fp_at) fill_rrect(tx - 3, ty - 3, cw + 6, ch + 6, 12, COL_WHITE);
        fill_rrect(tx, ty, cw, ch, 10, bg);
        const char *lbl = is_clear ? "WYCZYSC" : is_done ? "GOTOWE" : FP_TAGS[i];
        draw_text(tx + (cw - text_w(lbl, 2)) / 2, ty + (without ? 34 : 24), lbl, 2, COL_WHITE, 0);
        if (without) draw_text(tx + (cw - text_w("bez", 2)) / 2, ty + 10, "bez", 2, COL_WARN, 0);
    }
    int py = gy + 4 * (ch + gap) + 30;
    draw_text(gx, py - 22, "MOJE FILTRY  (A: wlacz i edytuj, X: usun)", 2, COL_CYAN_HI, 0);
    for (int i = 0; i <= PRE_N; i++) {
        int tx = gx + i * (cw + gap), save = (i == PRE_N);
        if (g_fp_at == FP_N + i) fill_rrect(tx - 3, py - 3, cw + 6, ch + 20, 12, COL_WHITE);
        fill_rrect(tx, py, cw, ch + 14, 10, save ? COL_OK : i == g_pre_edit ? COL_PICK_HI : COL_PANEL2);
        if (save) {
            char b[24];
            if (g_pre_edit >= 0) snprintf(b, sizeof b, "NADPISZ %d", g_pre_edit + 1); else snprintf(b, sizeof b, "+ ZAPISZ");
            draw_text(tx + (cw - text_w(b, 2)) / 2, py + 32, b, 2, COL_WHITE, 0);
        } else if (i < g_npre) {
            char t[200], lb[40]; snprintf(t, sizeof t, "%s", g_pre[i]);
            int ln = 0;
            for (char *k = strtok(t, ","); k && ln < 3; k = strtok(NULL, ","), ln++)
                draw_text(tx + 10, py + 8 + ln * 23, filter_label(k, lb, sizeof lb), 2, COL_WHITE, cw - 16);
        } else draw_text(tx + 62, py + 32, "pusty", 1, COL_DIM, 0);
    }
    int hx = x + 36, hy = y + h - 44;
    hx = draw_pad_hint(hx, hy, "A", COL_BTN_A, "Wybierz");
    hx = draw_pad_hint(hx, hy, "Y", COL_BTN_Y, "Wyczysc");
    hx = draw_pad_hint(hx, hy, "X", COL_BTN_X, "Szukaj / usun");
    hx = draw_pad_hint(hx, hy, "B", COL_BTN_B, "Gotowe");
    (void)hx;
}

static void mark_setup_done(void) {
    if (!*g_usb) return;
    char p[512];
    snprintf(p, sizeof p, "%s/HybridOS/setup_done.txt", g_usb);
    FILE *f = fopen(p, "w");
    if (f) { fprintf(f, "ok\n"); fclose(f); }
}

static int is_first_run(void) {
    if (!*g_usb) return 0;
    char p[512];
    snprintf(p, sizeof p, "%s/HybridOS/setup_done.txt", g_usb);
    return access(p, F_OK) != 0;
}

/* Szuka pierwszego pliku *.cfg w katalogu paczki (obsluguje rozne wersje AGS/MegaAGS/AMiNIMiga/AmigaVision) */
static int find_first_cfg(const char *usb, const char *pack_dir, char *out_rel, size_t cap) {
    char full[512];
    snprintf(full, sizeof full, "%s/%s", usb, pack_dir);
    DIR *d = opendir(full);
    if (!d) return 0;
    struct dirent *e;
    int found = 0;
    while ((e = readdir(d))) {
        size_t n = strlen(e->d_name);
        if (n > 4 && !strcasecmp(e->d_name + n - 4, ".cfg")) {
            snprintf(out_rel, cap, "%s/%s", pack_dir, e->d_name);
            found = 1;
            break;
        }
    }
    closedir(d);
    return found;
}

static void draw_welcome_overlay(void) {
    draw_bg_gradient();
    fill_rrect(100, 64, 1080, 592, 18, COL_PANEL);
    draw_text(148, 102, "THEA1200 HYBRID OS v" HYB_VERSION, 3, COL_WHITE, 0);
    draw_text(148, 144, "Pierwsze uruchomienie - wykryte paczki na USB:", 2, COL_CYAN_HI, 0);
    fill_rect(148, 174, 984, 2, COL_CYAN);

    char p[512];
    char cfg_ags[256] = "", cfg_amm[256] = "", cfg_av[256] = "";
    int h_ags = find_first_cfg(g_usb, "AGS", cfg_ags, sizeof cfg_ags) || find_first_cfg(g_usb, "MegaAGS", cfg_ags, sizeof cfg_ags);
    int h_amm = find_first_cfg(g_usb, "AMiNIMiga", cfg_amm, sizeof cfg_amm);
    int h_av  = find_first_cfg(g_usb, "AmigaVision", cfg_av, sizeof cfg_av);
    snprintf(p, sizeof p, "%s/THEA1200/whdboot/boot-data.zip", g_usb); int h_whd = !access(p, R_OK);

    const char *pnames[4] = { "AGS (Amiga Game Selector)", "AMiNIMiga", "AmigaVision", "THEA1200 WHDLoad (wymagane)" };
    int pfound[4] = { h_ags, h_amm, h_av, h_whd };
    for (int i = 0; i < 4; i++) {
        int ry = 190 + i * 40;
        draw_text(168, ry, pfound[i] ? "[OK]" : "[--]", 2, pfound[i] ? 0xFF4ADE80U : COL_DIM, 0);
        draw_text(244, ry, pnames[i], 2, pfound[i] ? COL_WHITE : COL_MUTED, 520);
        draw_text(780, ry, pfound[i] ? "wykryto" : "brak", 2, pfound[i] ? COL_CYAN_HI : COL_DIM, 200);
    }

    char loose[128];
    snprintf(loose, sizeof loose, "Pozycje na USB: %d  |  Okladki: %d  |  Metadata: %d", g_nall, g_ncov, g_nmeta);
    draw_text(148, 366, loose, 2, COL_MUTED, 980);

    static const char *const btns[3] = {
        "Wyciagnij dane i okladki z paczek (offline)",
        "Odswiez USB i bazy danych",
        "Przejdz do karuzeli (pomin teraz)"
    };
    for (int i = 0; i < 3; i++) {
        int by = 418 + i * 58;
        int on = (i == g_wel_at);
        if (on) fill_rrect(145, by - 3, 990, 54, 12, COL_WHITE);
        fill_rrect(148, by, 984, 48, 10, on ? COL_PICK : COL_PANEL2);
        draw_text(180, by + 16, btns[i], 2, on ? COL_WHITE : COL_TEXT, 920);
    }
    int hx = 148, hy = 598;
    hx = draw_pad_hint(hx, hy, "A", COL_BTN_A, "Zatwierdz");
    draw_pad_hint(hx, hy, "+|", COL_PANEL2, "Wybor");
    (void)hx;
}

static void draw_search_overlay(void) {
    int x = 160, y = 70, w = 960, h = 580;
    fill_rrect(x, y, w, h, 18, COL_PANEL);
    draw_text(x + 36, y + 22, g_kbd ? "SZUKAJ - pisz na klawiaturze" : "SZUKAJ - wybieraj litery krzyzakiem", 2, COL_CYAN_HI, 0);
    char cnt[48]; snprintf(cnt, sizeof cnt, "Wynikow: %d", g_nview);
    draw_text(x + w - 36 - text_w(cnt, 2), y + 22, cnt, 2, COL_WHITE, 0);

    /* Pasek aktywnych filtrow zintegrowany z oknem SZUKAJ (nawigacja padem: U nad klawiatura, A usuwa chip) */
    int fx = x + 36, fy = y + 54;
    if (g_nfilters) {
        draw_text(fx, fy + 6, "Aktywne:", 2, COL_MUTED, 0); fx += 108;
        for (int i = 0; i < g_nfilters && fx < x + w - 120; i++) {
            int on_chip = (g_osk_at == -(i + 1));
            char lb[40], b[48]; snprintf(b, sizeof b, "%s x", filter_label(g_filters[i], lb, sizeof lb));
            int cw = text_w(b, 2) + 18;
            if (on_chip) fill_rrect(fx - 3, fy - 3, cw + 6, 30 + 6, 10, COL_WHITE);
            draw_badge(fx, fy, b, on_chip ? COL_RED : COL_PICK_HI, COL_WHITE, 2);
            fx += cw + 10;
        }
    } else {
        draw_text(fx, fy + 6, "Aktywne: brak  (wpisz np. DEMO 2024 lub [PL] i zatwierdz)", 2, COL_DIM, w - 80);
    }

    /* Pole wpisywanego tekstu */
    fill_rrect(x + 36, y + 96, w - 72, 54, 12, COL_PANEL2);
    char shown[40]; snprintf(shown, sizeof shown, "%s_", g_search);
    draw_text(x + 56, y + 114, shown, 3, COL_WHITE, w - 110);

    /* Klawiatura ekranowa QWERTY + cyfry */
    int kw = 80, kh = 56, gx = x + 36, gy = y + 170, gap = 9;
    for (int i = 0; i < OSK_ALPHA; i++) {
        int col = i % OSK_COLS, row = i / OSK_COLS;
        int kx = gx + col * (kw + gap), ky = gy + row * (kh + gap);
        int on = (i == g_osk_at);
        if (on) fill_rrect(kx - 3, ky - 3, kw + 6, kh + 6, 12, COL_WHITE);
        fill_rrect(kx, ky, kw, kh, 10, on ? COL_PICK_HI : COL_PANEL2);
        const char *lbl = OSK_KEYS[i][0] == ' ' ? "SPC" : OSK_KEYS[i];
        draw_text(kx + (kw - text_w(lbl, 2)) / 2, ky + 21, lbl, 2, COL_WHITE, 0);
    }
    /* Dolny rzad przyciskow akcji: USUN | CZYSC | ANULUJ | SZUKAJ */
    int ay = gy + OSK_ROWS * (kh + gap) + 8;
    int bw = 212, bgap = 12;
    uint32_t bcols[4] = { COL_BTN_Y, COL_RED, COL_PANEL2, COL_OK };
    for (int j = 0; j < 4; j++) {
        int idx = OSK_ALPHA + j;
        int bx = gx + j * (bw + bgap);
        int on = (idx == g_osk_at);
        if (on) fill_rrect(bx - 3, ay - 3, bw + 6, kh + 6, 12, COL_WHITE);
        fill_rrect(bx, ay, bw, kh, 10, on ? COL_PICK_HI : bcols[j]);
        const char *lbl = OSK_KEYS[idx];
        draw_text(bx + (bw - text_w(lbl, 2)) / 2, ay + 21, lbl, 2, COL_WHITE, 0);
    }

    int hx = x + 36, hy = y + h - 44;
    if (g_kbd) {
        hx = draw_pad_hint(hx, hy, "ENTER", COL_BTN_A, "Szukaj");
        hx = draw_pad_hint(hx, hy, "BACKSPACE", COL_BTN_Y, "Usun znak");
        hx = draw_pad_hint(hx, hy, "ESC", COL_RED, "Anuluj");
    } else {
        hx = draw_pad_hint(hx, hy, "A", COL_BTN_A, "Wpisz litere");
        hx = draw_pad_hint(hx, hy, "Y", COL_BTN_Y, "Usun znak");
        hx = draw_pad_hint(hx, hy, "MENU", COL_PICK, "Gotowe");
        hx = draw_pad_hint(hx, hy, "B", COL_BTN_B, "Wstecz");
    }
    (void)hx;
}

/* Przytrzymany kierunek: D-pad THEGamepad to osie, wiec powtarzanie robimy sami dla osi, krzyzaka i przyciskow */
static void held_start(char act) {
    g_held_act = act;
    g_held_since = SDL_GetTicks();
    g_held_next = g_held_since + 300;
}
static void held_axis(int dir, char neg, char pos) {
    if (dir) held_start(dir < 0 ? neg : pos);
    else if (g_held_act == neg || g_held_act == pos) g_held_act = 0;
}
/* Ile pozycji przeskoczyc i za ile ms kolejny krok: im dluzej trzymasz, tym szybciej (ms = czas trzymania) */
static int held_step(char act, uint32_t ms, int *wait) {
    if (act == 'L' || act == 'R') {
        *wait = ms < 1500 ? 110 : 60;
        return LIST_ROWS * (ms < 1500 ? 1 : ms < 4000 ? 5 : 20);
    }
    *wait = ms < 1200 ? 70 : ms < 2500 ? 35 : 45;
    return ms < 2500 ? 1 : ms < 4500 ? 5 : ms < 7000 ? 25 : 100;
}
static void held_repeat(uint32_t now) {
    int wait = 130;
    if (g_page == PAGE_LIST) {
        int step = held_step(g_held_act, now - g_held_since, &wait);
        int to = g_sel + (g_held_act == 'U' || g_held_act == 'L' ? -step : step);
        g_sel = to >= g_nview ? g_nview - 1 : to;
        if (g_sel < 0) g_sel = 0;
        g_scrolling = 1;
    }
    g_held_next = now + wait;
}

static void handle_action(char act) {
    if (g_page == PAGE_LIST) {
        if (act == 'U' && g_sel > 0) g_sel--;
        else if (act == 'D' && g_sel + 1 < g_nview) g_sel++;
        else if (act == 'L') g_sel = g_sel > LIST_ROWS ? g_sel - LIST_ROWS : 0;
        else if (act == 'R') g_sel = g_sel + LIST_ROWS < g_nview ? g_sel + LIST_ROWS : (g_nview ? g_nview - 1 : 0);
        else if (act == '[') { g_tab = (Tab)((g_tab + TAB_N - 1) % TAB_N); rebuild_view(); }
        else if (act == ']') { g_tab = (Tab)((g_tab + 1) % TAB_N); rebuild_view(); }
        else if (act == 'Y' && g_nview > 0) { g_view[g_sel]->fav = !g_view[g_sel]->fav; save_favourites(); rebuild_view(); }
        else if (act == 'X') { g_search[0] = 0; g_search_len = 0; g_page = PAGE_SEARCH; }
        else if (act == 'F') g_page = PAGE_FILTERS;
        else if (act == 'S') { g_sort = (SortMode)((g_sort + 1) % SORT_N); rebuild_view(); }
        else if (act == 'M') { g_menu_sub = 0; g_menu_at = 0; g_page = PAGE_MENU; }
        else if (act == 'H') g_page = PAGE_HELP;
        else if (act == 'C' && g_nview > 0) open_item_editor(g_view[g_sel]);
        else if (act == 'A' && g_nview > 0) start_item(g_view[g_sel]);
    } else if (g_page == PAGE_MENU) {
        menu_action(act);
    } else if (g_page == PAGE_HELP) {
        if (act == 'A' || act == 'B' || act == 'M' || act == 'H') g_page = PAGE_LIST;
    } else if (g_page == PAGE_CONFIRM) {
        confirm_action(act);
    } else if (g_page == PAGE_SLOTS) {
        slots_action(act);
    } else if (g_page == PAGE_SAVE) {
        save_action(act);
    } else if (g_page == PAGE_EDIT) {
        handle_edit_action(act);
    } else if (g_page == PAGE_WELCOME) {
        if (act == 'U') g_wel_at = (g_wel_at + 2) % 3;
        else if (act == 'D') g_wel_at = (g_wel_at + 1) % 3;
        else if (act == 'B') { mark_setup_done(); g_page = PAGE_LIST; }
        else if (act == 'A') {
            if (g_wel_at == 0) { if (extract_all_packs_offline()) mark_setup_done(); g_page = PAGE_LIST; }
            else if (g_wel_at == 1) { rescan_usb(); mark_setup_done(); g_page = PAGE_LIST; }
            else { mark_setup_done(); g_page = PAGE_LIST; }
        }
    } else if (g_page == PAGE_SEARCH) {
        if (act == 'B') { g_search[0] = 0; g_search_len = 0; g_page = PAGE_LIST; rebuild_view(); }
        else if (act == 'M') {
            if (g_search[0]) add_search_tokens(g_search);
            g_search[0] = 0; g_search_len = 0;
            g_page = PAGE_LIST;
            rebuild_view();
        }
        else if (act == 'Y') {
            if (g_search_len > 0) g_search[--g_search_len] = 0;
            else if (g_nfilters > 0) g_nfilters--;
            rebuild_view();
        }
        else if (act == 'L') {
            if (g_osk_at < 0) {
                int ci = -g_osk_at - 1;
                ci = (ci + g_nfilters - 1) % g_nfilters;
                g_osk_at = -(ci + 1);
            } else if (g_osk_at < OSK_ALPHA) {
                int r = g_osk_at / OSK_COLS, c = g_osk_at % OSK_COLS;
                g_osk_at = r * OSK_COLS + (c + OSK_COLS - 1) % OSK_COLS;
            } else {
                g_osk_at = OSK_ALPHA + ((g_osk_at - OSK_ALPHA) + 3) % 4;
            }
        } else if (act == 'R') {
            if (g_osk_at < 0) {
                int ci = -g_osk_at - 1;
                ci = (ci + 1) % g_nfilters;
                g_osk_at = -(ci + 1);
            } else if (g_osk_at < OSK_ALPHA) {
                int r = g_osk_at / OSK_COLS, c = g_osk_at % OSK_COLS;
                g_osk_at = r * OSK_COLS + (c + 1) % OSK_COLS;
            } else {
                g_osk_at = OSK_ALPHA + ((g_osk_at - OSK_ALPHA) + 1) % 4;
            }
        } else if (act == 'U') {
            if (g_osk_at < 0) g_osk_at = OSK_ALPHA + 3;
            else if (g_osk_at >= OSK_ALPHA) g_osk_at = (OSK_ROWS - 1) * OSK_COLS + (g_osk_at - OSK_ALPHA) * 2 + 1;
            else if (g_osk_at >= OSK_COLS) g_osk_at -= OSK_COLS;
            else if (g_nfilters > 0) g_osk_at = -1;
            else g_osk_at = OSK_ALPHA + 3;
        } else if (act == 'D') {
            if (g_osk_at < 0) g_osk_at = 0;
            else if (g_osk_at >= OSK_ALPHA) g_osk_at = (g_osk_at - OSK_ALPHA) * 2;
            else if (g_osk_at + OSK_COLS < OSK_ALPHA) g_osk_at += OSK_COLS;
            else g_osk_at = OSK_ALPHA + ((g_osk_at % OSK_COLS) * 4) / OSK_COLS;
        } else if (act == 'A') {
            if (g_osk_at < 0) {
                int ci = -g_osk_at - 1;
                if (ci >= 0 && ci < g_nfilters) {
                    for (int k = ci; k < g_nfilters - 1; k++)
                        strcpy(g_filters[k], g_filters[k + 1]);
                    g_nfilters--;
                    if (g_nfilters == 0) g_osk_at = 0;
                    else if (ci >= g_nfilters) g_osk_at = -g_nfilters;
                    rebuild_view();
                } else {
                    g_osk_at = 0;
                }
            } else if (g_osk_at < OSK_ALPHA) {
                if (g_search_len + 1 < (int)sizeof g_search) {
                    g_search[g_search_len++] = OSK_KEYS[g_osk_at][0];
                    g_search[g_search_len] = 0;
                    rebuild_view();
                }
            } else if (g_osk_at == OSK_ALPHA + 0) {
                if (g_search_len > 0) g_search[--g_search_len] = 0;
                else if (g_nfilters > 0) g_nfilters--;
                rebuild_view();
            }
            else if (g_osk_at == OSK_ALPHA + 1) {
                if (g_search_len > 0) { g_search[0] = 0; g_search_len = 0; }
                else g_nfilters = 0;
                rebuild_view();
            }
            else if (g_osk_at == OSK_ALPHA + 2) { g_search[0] = 0; g_search_len = 0; g_page = PAGE_LIST; rebuild_view(); }
            else if (g_osk_at == OSK_ALPHA + 3) { add_search_tokens(g_search); g_search[0] = 0; g_search_len = 0; g_page = PAGE_LIST; rebuild_view(); }
        }
    } else if (g_page == PAGE_FILTERS) {
        filters_action(act);
    }
}

int main(int argc, char **argv) {
    for (int i = 1; i + 1 < argc; i++) {
        if (!strcmp(argv[i], "--here")) g_here = argv[++i];
        else if (!strcmp(argv[i], "--mnt")) g_mnt = argv[++i];
    }
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    if (SDL_Init(SDL_INIT_TIMER | SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) {
        log_msg("SDL_Init(TIMER) blad: %s", SDL_GetError());
        return 1;
    }
    log_msg("THEA1200 Hybrid OS v" HYB_VERSION " (MIT) start");
    if (!video_init()) return 1;

    find_usb_and_load();
    rebuild_view();
    if (is_first_run()) { g_wel_at = 0; g_page = PAGE_WELCOME; }

    int dirty = 1, toast_on = 0;
    while (!g_quit) {
        SDL_Event e;
        int got = SDL_WaitEventTimeout(&e, g_held_act ? 15 : (g_msg_until > SDL_GetTicks() ? 50 : 120));
        while (got) {
            char act = 0;
            if (e.type == SDL_QUIT) g_quit = 1;
            else if (e.type == SDL_CONTROLLERDEVICEADDED && !g_pad) g_pad = SDL_GameControllerOpen(e.cdevice.which);
            else if (e.type == SDL_TEXTINPUT && g_page == PAGE_SEARCH) {
                for (const char *s = e.text.text; *s && g_search_len + 1 < (int)sizeof g_search; s++) {
                    if (*s >= 32 && *s <= 126) g_search[g_search_len++] = *s;
                }
                g_search[g_search_len] = 0;
                dirty = 1;
            } else if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (!g_kbd) { g_kbd = 1; dirty = 1; }
                if (g_page == PAGE_SEARCH) {
                    if (k == SDLK_ESCAPE) g_page = PAGE_LIST;
                    else if (k == SDLK_BACKSPACE && g_search_len > 0) g_search[--g_search_len] = 0;
                    else if (k == SDLK_RETURN) { add_search_tokens(g_search); rebuild_view(); g_page = PAGE_LIST; }
                    dirty = 1;
                } else {
                    if (k == SDLK_UP) act = 'U';
                    else if (k == SDLK_DOWN) act = 'D';
                    else if (k == SDLK_LEFT || k == SDLK_PAGEUP) act = 'L';
                    else if (k == SDLK_RIGHT || k == SDLK_PAGEDOWN) act = 'R';
                    else if (k == SDLK_RETURN || k == SDLK_SPACE) act = 'A';
                    else if (k == SDLK_ESCAPE) act = 'B';
                    else if (k == SDLK_TAB) act = (e.key.keysym.mod & KMOD_SHIFT) ? '[' : ']';
                    else if (k == SDLK_F1 || k == SDLK_h) act = 'H';
                    else if (k == SDLK_F2) act = 'X';
                    else if (k == SDLK_F4) act = 'S';
                    else if (k == SDLK_F5) { rescan_usb(); dirty = 1; }
                    else if (k == SDLK_F8) act = 'F';
                    else if (k == SDLK_F10) { if (g_page == PAGE_LIST) ask(CFM_EXTRACT); dirty = 1; }
                    else if (k == SDLK_F9) { if (g_nfilters) g_nfilters--; rebuild_view(); dirty = 1; }
                    else if (k == SDLK_m) act = 'M';
                    else if (k == SDLK_f || k == SDLK_y) act = 'Y';
                    else if (k == SDLK_x || k == SDLK_SLASH) act = 'X';
                    else if (k == SDLK_q) act = '[';
                    else if (k == SDLK_e) act = ']';
                    else if (k == SDLK_c || k == SDLK_F3) act = 'C';
                }
            } else if (e.type == SDL_MOUSEWHEEL) {
                if (e.wheel.y > 0) act = 'U';
                else if (e.wheel.y < 0) act = 'D';
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                if (e.button.button == SDL_BUTTON_RIGHT) act = 'B';
                else if (e.button.button == SDL_BUTTON_LEFT) {
                    if (e.button.y < 68) act = (e.button.x < SCR_W / 2) ? '[' : ']';
                    else if (g_page == PAGE_LIST && g_nview > 0 && e.button.x < 700 && e.button.y >= 118 && e.button.y < SCR_H - 54) {
                        int row = (e.button.y - 118) / 36;
                        int first = g_sel - 6; if (first < 0) first = 0;
                        int idx = first + row;
                        if (idx >= 0 && idx < g_nview) {
                            if (idx == g_sel || e.button.clicks >= 2) act = 'A';
                            else { g_sel = idx; dirty = 1; }
                        }
                    } else act = 'A';
                }
            } else if (e.type == SDL_CONTROLLERBUTTONUP) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_UP ||
                    e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN ||
                    e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_LEFT ||
                    e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) {
                    g_held_act = 0;
                    if (g_scrolling) { g_scrolling = 0; dirty = 1; }
                }
            } else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP: act = 'U'; held_start(act); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: act = 'D'; held_start(act); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: act = 'L'; held_start(act); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: act = 'R'; held_start(act); break;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: act = '['; break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: act = ']'; break;
                    case SDL_CONTROLLER_BUTTON_A: act = 'A'; break;
                    case SDL_CONTROLLER_BUTTON_B: act = 'B'; break;
                    case SDL_CONTROLLER_BUTTON_Y: act = 'Y'; break;
                    case SDL_CONTROLLER_BUTTON_X: act = 'X'; break;
                    case SDL_CONTROLLER_BUTTON_START:
                    case SDL_CONTROLLER_BUTTON_BACK:
                    case SDL_CONTROLLER_BUTTON_GUIDE: act = 'M'; break;
                    default: break;
                }
            } else if (e.type == SDL_CONTROLLERAXISMOTION) {
                static int last_ax_x, last_ax_y;
                if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) {
                    int nx = e.caxis.value < -16000 ? -1 : e.caxis.value > 16000 ? 1 : 0;
                    if (nx != last_ax_x) { last_ax_x = nx; held_axis(nx, 'L', 'R'); if (nx < 0) act = 'L'; else if (nx > 0) act = 'R'; }
                } else if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
                    int ny = e.caxis.value < -16000 ? -1 : e.caxis.value > 16000 ? 1 : 0;
                    if (ny != last_ax_y) { last_ax_y = ny; held_axis(ny, 'U', 'D'); if (ny < 0) act = 'U'; else if (ny > 0) act = 'D'; }
                }
            } else if (e.type == SDL_JOYHATMOTION) {
                static uint8_t last_hat;
                uint8_t h = e.jhat.value;
                if (h != last_hat) {
                    last_hat = h;
                    if (h & SDL_HAT_UP) act = 'U';
                    else if (h & SDL_HAT_DOWN) act = 'D';
                    else if (h & SDL_HAT_LEFT) act = 'L';
                    else if (h & SDL_HAT_RIGHT) act = 'R';
                    if (act) held_start(act); else g_held_act = 0;
                }
            } else if (e.type == SDL_JOYAXISMOTION && !g_pad) {
                static int last_jx, last_jy;
                if (e.jaxis.axis == 0) {
                    int nx = e.jaxis.value < -16000 ? -1 : e.jaxis.value > 16000 ? 1 : 0;
                    if (nx != last_jx) { last_jx = nx; held_axis(nx, 'L', 'R'); if (nx < 0) act = 'L'; else if (nx > 0) act = 'R'; }
                } else if (e.jaxis.axis == 1) {
                    int ny = e.jaxis.value < -16000 ? -1 : e.jaxis.value > 16000 ? 1 : 0;
                    if (ny != last_jy) { last_jy = ny; held_axis(ny, 'U', 'D'); if (ny < 0) act = 'U'; else if (ny > 0) act = 'D'; }
                }
            } else if (e.type == SDL_JOYBUTTONDOWN && g_pad && e.jbutton.button >= 6) {
                log_msg("pad: przycisk %d", e.jbutton.button); /* ktory to HOME */
                if (e.jbutton.button >= 8) act = 'M'; /* 6 i 7 przychodza tez jako START/BACK */
            } else if (e.type == SDL_JOYBUTTONDOWN && !g_pad) {
                if (e.jbutton.button == 0) act = 'A';
                else if (e.jbutton.button == 1) act = 'B';
                else if (e.jbutton.button == 2) act = 'X';
                else if (e.jbutton.button == 3) act = 'Y';
                else if (e.jbutton.button == 4) act = '[';
                else if (e.jbutton.button == 5) act = ']';
                else if (e.jbutton.button >= 6 && e.jbutton.button <= 9) act = 'M';
            }
            /* Dowolny przycisk lub galka pada przywraca opisy pada */
            if (g_kbd && (e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_JOYBUTTONDOWN ||
                          (e.type == SDL_JOYHATMOTION && e.jhat.value) ||
                          (act && (e.type == SDL_CONTROLLERAXISMOTION || e.type == SDL_JOYAXISMOTION)))) { g_kbd = 0; dirty = 1; }
            if (act) {
                if (!strchr("UDLR", act)) g_held_act = 0; /* A, B itd. koncza przewijanie */
                handle_action(act); dirty = 1;
            }
            got = SDL_PollEvent(&e);
        }
        /* w menu powtarzamy tylko gora/dol; lewo/prawo przelaczaloby tam opcje w kolko */
        if (g_held_act && SDL_GetTicks() >= g_held_next && (g_page == PAGE_LIST || g_held_act == 'U' || g_held_act == 'D')) {
            uint32_t now = SDL_GetTicks();
            if (g_page == PAGE_LIST) held_repeat(now);
            else { handle_action(g_held_act); g_held_next = now + 130; }
            dirty = 1;
        }
        if (!g_held_act && g_scrolling) { g_scrolling = 0; dirty = 1; }
        /* komunikat rysujemy gdy sie pojawia i gdy znika, nie co 50 ms */
        int toast_now = g_msg_until > SDL_GetTicks();
        if (toast_now != toast_on) { toast_on = toast_now; dirty = 1; }
        if (dirty) {
            if (g_page == PAGE_WELCOME) draw_welcome_overlay();
            else {
                draw_main();
                if (g_page == PAGE_MENU) draw_menu_overlay();
                else if (g_page == PAGE_FILTERS) draw_filters_overlay();
                else if (g_page == PAGE_SEARCH) draw_search_overlay();
                else if (g_page == PAGE_EDIT) draw_edit_overlay();
                else if (g_page == PAGE_HELP) draw_help_overlay();
                else if (g_page == PAGE_CONFIRM) draw_confirm_overlay();
                else if (g_page == PAGE_SLOTS) draw_slots_overlay();
                else if (g_page == PAGE_SAVE) draw_save_overlay();
            }
            present_fb();
            dirty = 0;
        }
    }

    video_shutdown();
    SDL_Quit();
    return g_exit_code;
}
