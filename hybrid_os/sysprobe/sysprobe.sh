#!/bin/sh
# ============================================================================
# sysprobe.sh - Bezpieczna diagnostyka THEA1200 (100% READ-ONLY + zapis na USB)
# ============================================================================
# NIE modyfikuje pamięci flash (eMMC), ustawień CPU ani plików systemowych.
# Zapisuje wyłącznie raport thea1200_sysinfo.txt na wykrytym pendrive USB.

set -u

OUT_DIR=""
# 1. Priorytet: ten sam pendrive, na którym leży THEA1200_SysProbe.hdf lub sysprobe.sh
for candidate in /tmp/mnt/usb1 /tmp/mnt/usb0 /tmp/mnt/usb2 /run/media/usb /mnt/usb1 /mnt/usb0; do
    if [ -f "$candidate/THEA1200_SysProbe.hdf" ] || [ -f "$candidate/sysprobe.sh" ]; then
        if [ -w "$candidate" ]; then
            OUT_DIR="$candidate"
            break
        fi
    fi
done

# 2. Fallback: pierwszy zapisywalny punkt montowania USB
if [ -z "$OUT_DIR" ]; then
    for candidate in /tmp/mnt/usb1 /tmp/mnt/usb0 /tmp/mnt/usb2 /run/media/usb /mnt/usb1 /mnt/usb0; do
        if [ -d "$candidate" ] && [ -w "$candidate" ]; then
            OUT_DIR="$candidate"
            break
        fi
    done
fi

if [ -z "$OUT_DIR" ]; then
    echo "BLAD: nie znaleziono zapisywalnego pendrive'a USB" >&2
    exit 1
fi

OUT_FILE="$OUT_DIR/thea1200_sysinfo.txt"
LOG_FILE="$OUT_DIR/thea1200_sysprobe.log"

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Raport diagnostyczny (read-only)"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "================================================================"
    echo ""
    echo "--- [1] Kernel i architektura ---"
    uname -a 2>&1 || true
    uname -m 2>&1 || true
    echo ""
    echo "--- [2] CPU (/proc/cpuinfo) ---"
    cat /proc/cpuinfo 2>&1 || true
    echo ""
    echo "--- [3] cpufreq (dostępne zegary i aktualny governor) ---"
    for f in /sys/devices/system/cpu/cpu0/cpufreq/scaling_available_governors \
             /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor \
             /sys/devices/system/cpu/cpu0/cpufreq/scaling_available_frequencies \
             /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq \
             /sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq; do
        if [ -r "$f" ]; then
            echo "$f = $(cat "$f" 2>/dev/null)"
        fi
    done
    echo ""
    echo "--- [4] Pamięć RAM (/proc/meminfo, pierwsze 12 linii) ---"
    head -n 12 /proc/meminfo 2>&1 || true
    echo ""
    echo "--- [5] Biblioteka C (ldd / libc) ---"
    ldd --version 2>&1 | head -n 2 || true
    ls -l /lib/libc.so* /lib/*/libc.so* /usr/lib/libc.so* 2>/dev/null || true
    echo ""
    echo "--- [6] Urządzenia graficzne i GPU (/dev/mali*, /dev/dri*, /dev/fb*) ---"
    ls -l /dev/mali* /dev/dri/* /dev/fb* 2>/dev/null || true
    echo ""
    echo "--- [7] Załadowane moduły jądra (lsmod) ---"
    lsmod 2>&1 || cat /proc/modules 2>&1 || true
    echo ""
    echo "--- [8] Urządzenia USB (pod Wi-Fi / Bluetooth / pady) ---"
    lsusb 2>&1 || cat /sys/kernel/debug/usb/devices 2>&1 | grep -E '^(P:|S:)' || true
    echo ""
    echo "--- [9] Interfejsy sieciowe ---"
    ip link show 2>&1 || ifconfig -a 2>&1 || true
    echo ""
    echo "--- [10] Audio (ALSA) ---"
    cat /proc/asound/cards 2>&1 || true
    echo ""
    echo "--- [11] Punkty montowania (tylko podgląd) ---"
    mount 2>&1 || true
} > "$OUT_FILE"

echo "OK: zapisano $OUT_FILE (wykryty slot: $OUT_DIR)" > "$LOG_FILE" 2>/dev/null || true
sync
# Kod 1 zapobiega próbie zapisania snapshota emulatora przez Manhattan
exit 1
