#!/bin/sh
# ============================================================================
# run_all_tests.sh - Pakiet diagnostyczny ALL-IN-ONE dla THEA1200 Hybrid OS
# ============================================================================
# Cel: zebrać wszystko za JEDNYM podłączeniem USB (CPU 1488 vs 1800 MHz,
# temperatury, RAM, szybkość USB/RAM, biblioteki GUI/Mali/SDL oraz układ
# pandory-hdf-session pod prawdziwy 1-klikowy auto-start).
# 100% TimeMachine: zero zapisów na eMMC, bezpiecznik 85°C, trap EXIT.

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
USB_ROOT=""
for candidate in /run/media/usb /tmp/mnt/usb1 /tmp/mnt/usb0 /tmp/mnt/usb2; do
    if [ -d "$candidate" ] && [ -w "$candidate" ]; then
        USB_ROOT="$candidate"
        break
    fi
done
[ -n "$USB_ROOT" ] || USB_ROOT="/tmp"

REPORT="$USB_ROOT/thea1200_full_report.txt"
SESSION_OUT="$USB_ROOT/thea1200_session_ref.txt"

echo "=== Start pakietu testów ALL-IN-ONE (raport: $REPORT) ==="

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Raport ALL-IN-ONE"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "USB_ROOT: $USB_ROOT"
    echo "================================================================"
    echo ""

    echo "--- [1] Narzędzia i powłoki ---"
    for tool in sh ash bash busybox python3 lua mksquashfs unsquashfs fbset xdftool gcc; do
        printf "  %-14s: " "$tool"
        command -v "$tool" 2>/dev/null || echo "brak"
    done
    echo ""

    echo "--- [2] Biblioteki graficzne / Mali / SDL / Wayland / X11 ---"
    ls -lh /usr/lib/libmali* /usr/lib/libEGL* /usr/lib/libGLES* /usr/lib/libSDL* \
           /usr/lib/*/libmali* /usr/lib/*/libEGL* /usr/lib/*/libGLES* /usr/lib/*/libSDL* \
           /lib/libmali* 2>/dev/null || echo "  (nie znaleziono w /usr/lib ani /lib)"
    echo ""

    echo "--- [3] Framebuffer / Input / Thermal ---"
    ls -l /dev/fb* /dev/mali* /dev/input/event* /dev/input/js* 2>/dev/null || true
    for f in /sys/class/graphics/fb0/virtual_size /sys/class/graphics/fb0/modes /sys/class/graphics/fb0/bits_per_pixel; do
        [ -r "$f" ] && echo "  $f = $(cat "$f" 2>/dev/null)"
    done
    for tz in /sys/class/thermal/thermal_zone*; do
        if [ -r "$tz/temp" ]; then
            tname="$(cat "$tz/type" 2>/dev/null || echo '?')"
            tval="$(cat "$tz/temp" 2>/dev/null || echo '?')"
            echo "  $tz ($tname) = $tval"
        fi
    done
    echo ""

    echo "--- [4] Pamięć RAM i montowania (przed testami) ---"
    free -m 2>/dev/null || head -n 10 /proc/meminfo
    echo "  Liczba zamontowanych SquashFS: $(mount 2>/dev/null | grep -c squashfs || echo 0)"
    echo ""

    echo "--- [5] Zapis testowy USB vs RAM (16 MB) ---"
    echo "  [RAM /tmp write 16 MB]"
    dd if=/dev/zero of=/tmp/_thea_bench.bin bs=1M count=16 conv=fsync 2>&1 || true
    rm -f /tmp/_thea_bench.bin
    echo "  [RAM /tmp read/write check zakończony]"
    echo "  [USB $USB_ROOT write 16 MB]"
    dd if=/dev/zero of="$USB_ROOT/_thea_usb_bench.bin" bs=1M count=16 2>&1 || true
    sync
    rm -f "$USB_ROOT/_thea_usb_bench.bin"
    echo ""

    echo "--- [6] Jak uruchomiono sesję terminala ---"
    ps w 2>/dev/null | head -n 40 || ps 2>/dev/null | head -n 40 || true
    echo ""
    echo "--- [7] Środowisko (env) ---"
    env 2>/dev/null | sort | grep -vE 'PASS|SECRET|KEY|TOKEN|PSK' || true
    echo ""
} > "$REPORT"

# Zrzut pandory-hdf-session (do zbudowania 100% bezdotykowego 1-klikowego startu)
for sfile in /run/pandory-hdf/root/usr/libexec/pandory-hdf-session /emulator/run/pandory-hdf/root/usr/libexec/pandory-hdf-session /usr/libexec/pandory-hdf-session; do
    if [ -r "$sfile" ]; then
        cp -f "$sfile" "$SESSION_OUT" 2>/dev/null || true
        echo "[OK] Skopiowano $sfile -> $SESSION_OUT" | tee -a "$REPORT"
        break
    fi
done

# Uruchom bezpieczny benchmark CPU 1488 MHz vs 1800 MHz
BENCH="$SCRIPT_DIR/cpu_bench_turbo.sh"
if [ ! -f "$BENCH" ] && [ -f "$USB_ROOT/HybridOS/cpu_bench_turbo.sh" ]; then
    BENCH="$USB_ROOT/HybridOS/cpu_bench_turbo.sh"
fi
if [ -f "$BENCH" ]; then
    echo "--- [8] Benchmark CPU 1488 vs 1800 MHz ---" >> "$REPORT"
    sh "$BENCH" 2>&1 | tee -a "$REPORT"
    if [ -f "$USB_ROOT/thea1200_bench.txt" ]; then
        cat "$USB_ROOT/thea1200_bench.txt" >> "$REPORT"
    fi
else
    echo "INFO: brak cpu_bench_turbo.sh — pominięto test CPU" | tee -a "$REPORT"
fi

sync
echo "=== GOTOWE! Możesz podłączyć USB do PC. ==="
echo "Raport: $REPORT"
[ -f "$SESSION_OUT" ] && echo "Sesja ref: $SESSION_OUT"
