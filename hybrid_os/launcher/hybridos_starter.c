/* ============================================================================
 * hybridos_starter.c — minimalny boot-starter THEA1200 Hybrid OS v3 (m68k, MIT)
 * ============================================================================
 * 100% autorski kod na licencji MIT (zero kodu AGM / zero GPLv3).
 * Zadanie: odczytac z USB0:/USB1: pliki HybridOS/boot/{run.sh,start.sh,busybox}
 * do /tmp/hybridos/ po stronie hosta (poprzez uae_fs / AmigaDOS).
 *
 * W wariancie standardowym THEA1200_Hybrid_OS.adf moze rowniez uzywac
 * czystego skryptu AmigaDOS S/Startup-Sequence bez kompilacji m68k.
 */

#include <stdint.h>

#define MODE_OLDFILE 1005L
#define MODE_NEWFILE 1006L
#define BUF_BYTES    4096

/* Prosta funkcja wywolania biblioteki AmigaDOS z rejestrow (LVO) */
static inline int32_t dos_call(uint32_t base, int32_t lvo, int32_t d1, int32_t d2, int32_t d3) {
    register int32_t rd0 __asm__("d0");
    register int32_t rd1 __asm__("d1") = d1;
    register int32_t rd2 __asm__("d2") = d2;
    register int32_t rd3 __asm__("d3") = d3;
    register uint32_t ra6 __asm__("a6") = base;
    __asm__ volatile(
        "jsr 0(%%a6,%1:w)"
        : "=d"(rd0), "+d"(rd1)
        : "r"(lvo), "d"(rd2), "d"(rd3), "a"(ra6)
        : "cc", "memory"
    );
    return rd0;
}

static inline uint32_t exec_open_lib(uint32_t exec_base, const char *name, uint32_t ver) {
    register uint32_t rd0 __asm__("d0") = ver;
    register const char *ra1 __asm__("a1") = name;
    register uint32_t ra6 __asm__("a6") = exec_base;
    __asm__ volatile(
        "jsr -552(%%a6)"
        : "=d"(rd0)
        : "d"(rd0), "a"(ra1), "a"(ra6)
        : "cc", "memory"
    );
    return rd0;
}

static inline void exec_close_lib(uint32_t exec_base, uint32_t lib) {
    register uint32_t ra1 __asm__("a1") = lib;
    register uint32_t ra6 __asm__("a6") = exec_base;
    __asm__ volatile(
        "jsr -414(%%a6)"
        :
        : "a"(ra1), "a"(ra6)
        : "d0", "d1", "cc", "memory"
    );
}

static int copy_file(uint32_t dos, const char *src, const char *dst, uint8_t *buf) {
    int32_t fin = dos_call(dos, -30, (int32_t)(uintptr_t)src, MODE_OLDFILE, 0);
    if (!fin) return 0;
    int32_t fout = dos_call(dos, -30, (int32_t)(uintptr_t)dst, MODE_NEWFILE, 0);
    if (!fout) { dos_call(dos, -36, fin, 0, 0); return 0; }
    int32_t n;
    while ((n = dos_call(dos, -42, fin, (int32_t)(uintptr_t)buf, BUF_BYTES)) > 0) {
        dos_call(dos, -48, fout, (int32_t)(uintptr_t)buf, n);
    }
    dos_call(dos, -36, fout, 0, 0);
    dos_call(dos, -36, fin, 0, 0);
    return 1;
}

int _start(void) {
    uint32_t exec_base = *(volatile uint32_t *)4UL;
    uint32_t dos = exec_open_lib(exec_base, "dos.library", 36);
    if (!dos) return 20;

    uint8_t buf[BUF_BYTES];
    int ok = 0;
    if (copy_file(dos, "USB0:HybridOS/boot/run.sh", "RAM:hybridos_run.sh", buf)) {
        copy_file(dos, "USB0:HybridOS/boot/start.sh", "RAM:hybridos_start.sh", buf);
        ok = 1;
    } else if (copy_file(dos, "USB1:HybridOS/boot/run.sh", "RAM:hybridos_run.sh", buf)) {
        copy_file(dos, "USB1:HybridOS/boot/start.sh", "RAM:hybridos_start.sh", buf);
        ok = 1;
    }

    exec_close_lib(exec_base, dos);
    return ok ? 0 : 10;
}
