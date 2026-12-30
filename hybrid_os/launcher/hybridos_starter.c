/* ============================================================================
 * hybridos_starter.c - Wlasny starter THEA1200 Hybrid OS (m68k, GPLv3)
 * ============================================================================
 * Pochodzi z open-source GPLv3 starter.c (Alan-Mason/Amiga_Game_Manager).
 * Zmieniony tak, aby byl w 100% oddzielony od AGM:
 *   - szuka katalogu:  USB0:HybridOS/boot/  (lub USB1:HybridOS/boot/)
 *   - kopiuje tylko:   busybox (64-bit aarch64), run.sh, start.sh
 *   - zero plikow:     launcher, text.ttf, bold.ttf, AGM Data
 */
typedef unsigned long U; typedef long L;

asm(".section .text.first,\"ax\"\n jmp %pc@(realstart)\n");

static inline L call3(L base, L off, L a, L b, L c) {
    register L d0 asm("d0");
    register L d1 asm("d1") = a; register L d2 asm("d2") = b; register L d3 asm("d3") = c;
    register L a0 asm("a0") = off; register L a1 asm("a1") = base;
    asm volatile("movel %%a6,%%sp@-\n\tmoveal %%a1,%%a6\n\tjsr %%a6@(0,%%a0:l)\n\tmoveal %%sp@+,%%a6"
        : "=d"(d0), "+d"(d1), "+a"(a0), "+a"(a1) : "d"(d2), "d"(d3) : "cc", "memory");
    return d0;
}
static inline L exec_a1(L base, L off, L a, L ver) {
    register L d0 asm("d0") = ver; register L a0 asm("a0") = off; register L a1 asm("a1") = a;
    register L d1 asm("d1") = base;
    asm volatile("movel %%a6,%%sp@-\n\tmoveal %%d1,%%a6\n\tjsr %%a6@(0,%%a0:l)\n\tmoveal %%sp@+,%%a6"
        : "+d"(d0), "+a"(a0), "+a"(a1), "+d"(d1) : : "cc", "memory");
    return d0;
}
#define Open(n,m)     call3(dos,-30,(L)(n),m,0)
#define Close(f)      call3(dos,-36,f,0,0)
#define Read(f,b,n)   call3(dos,-42,f,(L)(b),n)
#define Write(f,b,n)  call3(dos,-48,f,(L)(b),n)
#define Output()      call3(dos,-60,0,0,0)
#define Lock(n)       call3(dos,-84,(L)(n),-2,0)
#define UnLock(l)     call3(dos,-90,l,0,0)
#define CreateDir(n)  call3(dos,-120,(L)(n),0,0)
#define Protect(n)    call3(dos,-186,(L)(n),0,0)
#define Delay(t)      call3(dos,-198,t,0,0)

static int len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void say(L dos, const char *s) { Write(Output(), s, len(s)); }
static void join(char *d, const char *a, const char *b) {
    while (*a) *d++ = *a++; while (*b) *d++ = *b++; *d = 0;
}
static int have(L dos, const char *n) { L l = Lock(n); if (l) UnLock(l); return l != 0; }
static char buf[8192] __attribute__((section(".data"))) = { 1 };
static int copy(L dos, const char *from, const char *to) {
    L in = Open(from, 1005), out, n = -1;
    if (!in) return 0;
    out = Open(to, 1006);
    if (out) { while ((n = Read(in, buf, sizeof buf)) > 0) if (Write(out, buf, n) != n) { n = -1; break; } Close(out); }
    Close(in);
    return n == 0;
}
static int put(L dos, const char *file, const char *text) {
    L f = Open(file, 1005), n; if (!f) return 0;
    n = Write(f, text, len(text)); Close(f); return n > 0;
}
static const char files[] = "busybox\0run.sh\0start.sh\0";

int realstart(void) {
    L sys = *(volatile L *)4, dos, i, ok; char a[80], b[80]; const char *f, *src;
    volatile L *task;
    if (!(dos = exec_a1(sys, -552, (L)"dos.library", 36))) return 20;
    task = (volatile L *)exec_a1(sys, -294, 0, 0);
    task[0xb8 / 4] = -1;
    say(dos, "\nTHEA1200 Hybrid OS (64-bit)\n\nLoading\n");
    src = 0;
    for (i = 0; i < 8 && !src; i++) {
        if (have(dos, "USB0:HybridOS/boot/run.sh")) src = "USB0:HybridOS/boot/";
        else if (have(dos, "USB1:HybridOS/boot/run.sh")) src = "USB1:HybridOS/boot/";
        else if (have(dos, "US0:HybridOS/boot/run.sh")) src = "US0:HybridOS/boot/";
        else if (have(dos, "US1:HybridOS/boot/run.sh")) src = "US1:HybridOS/boot/";
        else Delay(25);
    }
    if (!src) {
        say(dos, "  Problem 1: HybridOS/boot not found on USB.\n");
        say(dos, have(dos, "USB0:") ? "  [OK] USB0:\n" : "  [NO] USB0:\n");
        say(dos, have(dos, "USB0:HybridOS") ? "  [OK] USB0:HybridOS\n" : "  [NO] USB0:HybridOS\n");
        say(dos, have(dos, "USB0:HybridOS/boot") ? "  [OK] USB0:HybridOS/boot\n" : "  [NO] USB0:HybridOS/boot\n");
        say(dos, have(dos, "USB1:") ? "  [OK] USB1:\n" : "  [NO] USB1:\n");
        say(dos, have(dos, "US0:") ? "  [OK] US0:\n" : "  [NO] US0:\n");
        goto wait;
    }
    if (have(dos, "LINUXTMP:whdcar/started")) { say(dos, "  Problem 5: Hybrid OS is already running.\n"); goto wait; }
    if (!have(dos, "LINUXTMP:whdcar")) { L l = CreateDir("LINUXTMP:whdcar"); if (l) UnLock(l); }
    for (f = files; *f; f += len(f) + 1) {
        join(a, src, f); join(b, "LINUXTMP:whdcar/", f);
        if (!copy(dos, a, b)) { say(dos, "  Problem 2: could not copy "); say(dos, f); say(dos, "\n"); goto wait; }
        Protect(b);
    }
    for (ok = i = 0; i < 12; i++) {
        ok = put(dos, "LINUXSYS:kernel/uevent_helper", "/tmp/whdcar/start.sh") & put(dos, "LINUXSYS:class/net/lo/uevent", "add");
        Delay(100);
        if (have(dos, "LINUXTMP:whdcar/started")) {
            say(dos, "  Ready\n"); Delay(50);
            if (*(volatile L *)0xf0ff60) ((void (*)(L))0xf0ff60)(13);
            goto wait;
        }
    }
    put(dos, "LINUXSYS:kernel/uevent_helper", "\n");
    say(dos, ok ? "  Problem 4: Linux did not start Hybrid OS.\n" : "  Problem 3: could not reach Linux system files.\n");
wait:
    Delay(1500);
    return 0;
}
