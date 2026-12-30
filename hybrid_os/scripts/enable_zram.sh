#!/bin/sh
# ============================================================================
# enable_zram.sh - Wlacza 256 MB skompresowanego swapu w RAM (/dev/zram0)
# ============================================================================
# Zero zapisow na eMMC i USB! Znika calkowicie po restarcie konsoli.
# Swietne dla: Desktop+Media (mpv, netsurf, geany), DEV/CLI, Amiberry 8.6.1.

set -u

ZDEV="/dev/zram0"
ZSYS="/sys/block/zram0"
SIZE_BYTES=$((256 * 1024 * 1024))

echo "=== Stan przed ==="
grep -E '^(MemTotal|MemFree|SwapTotal|SwapFree):' /proc/meminfo 2>/dev/null || true

if [ ! -b "$ZDEV" ] || [ ! -d "$ZSYS" ]; then
    echo "BLAD: kernel nie udostepnia $ZDEV"
    exit 1
fi

if grep -q "$ZDEV" /proc/swaps 2>/dev/null; then
    echo "[OK] $ZDEV jest juz aktywny!"
    cat /proc/swaps
    exit 0
fi

if [ -w "$ZSYS/reset" ]; then
    echo 1 > "$ZSYS/reset" 2>/dev/null || true
fi
echo "$SIZE_BYTES" > "$ZSYS/disksize" 2>/dev/null || {
    echo "BLAD: nie mozna ustawic disksize na $ZSYS"
    exit 1
}

if command -v mkswap >/dev/null 2>&1 && command -v swapon >/dev/null 2>&1; then
    mkswap "$ZDEV" && swapon -p 100 "$ZDEV"
else
    USB="/run/media/usb"
    [ -d "$USB" ] || USB="/tmp/mnt/usb0"
    if [ -x "$USB/HybridOS/busybox_aarch64" ]; then
        "$USB/HybridOS/busybox_aarch64" mkswap "$ZDEV" && "$USB/HybridOS/busybox_aarch64" swapon -p 100 "$ZDEV"
    else
        echo "BLAD: brak mkswap/swapon"
        exit 1
    fi
fi

echo ""
echo "=== Stan po ==="
grep -E '^(MemTotal|MemFree|SwapTotal|SwapFree):' /proc/meminfo 2>/dev/null || true
cat /proc/swaps 2>/dev/null || true
