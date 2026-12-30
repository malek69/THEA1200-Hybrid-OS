#!/bin/sh
# ============================================================================
# full_hw_bench.sh - Kompleksowy benchmark podzespolow THEA1200 (Allwinner H6)
# ============================================================================
# Testuje:
#   - CPU: 1488 MHz vs 1800 MHz (1 rdzen + 4 rdzenie, temp przed/po, bezpiecznik 80 C)
#   - RAM (tmpfs 64 MB zapis/odczyt) + stan zram0/SwapTotal
#   - USB (HYBRIDOS FAT32 32 MB fsync zapis + odczyt)
#   - GPU/FB0 (/dev/fb0 parametry), ALSA, Input, Kernel
# Raport: HYBRIDOS/HybridOS/hw_bench_report.txt

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
REP="$USB/HybridOS/hw_bench_report.txt"
CPUFREQ="/sys/devices/system/cpu/cpu0/cpufreq"

read_temp() {
    v="$(cat "/sys/class/thermal/thermal_zone${1:-0}/temp" 2>/dev/null || echo 0)"
    [ "$v" -gt 1000 ] 2>/dev/null && v=$((v / 1000))
    echo "$v"
}

set_freq() {
    f="$1"
    [ -w "$CPUFREQ/scaling_max_freq" ] || return 0
    for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do
        [ -d "$c" ] || continue
        echo "performance" > "$c/scaling_governor" 2>/dev/null || true
        echo "$f" > "$c/scaling_max_freq" 2>/dev/null || true
        echo "$f" > "$c/scaling_min_freq" 2>/dev/null || true
    done
    sleep 1
}

cpu_test() {
    LABEL="$1"
    T0="$(read_temp 0)"
    FREQ="$(cat "$CPUFREQ/scaling_cur_freq" 2>/dev/null || echo 0)"
    echo "--- CPU test: $LABEL (cur=${FREQ} kHz, T0=${T0} C) ---" | tee -a "$REP"
    if [ "$T0" -ge 80 ] 2>/dev/null; then
        echo "  [STOP] Temperatura >= 80 C, pomijam dla bezpieczenstwa!" | tee -a "$REP"
        return 0
    fi
    # Test 1 rdzen: dd 16 MB przez sha256sum (realne obciazenie integer/crypto)
    S1=$(date +%s 2>/dev/null || echo 0)
    if command -v sha256sum >/dev/null 2>&1; then
        dd if=/dev/zero bs=1M count=24 2>/dev/null | sha256sum >/dev/null 2>&1
    else
        dd if=/dev/zero of=/dev/null bs=1M count=512 2>/dev/null
    fi
    E1=$(date +%s 2>/dev/null || echo 0)
    T1="$(read_temp 0)"
    echo "  1 rdzen (24 MB sha256): $((E1 - S1))s | T=${T0}->${T1} C" | tee -a "$REP"

    # Test 4 rdzenie rownolegle
    S4=$(date +%s 2>/dev/null || echo 0)
    for _ in 1 2 3 4; do
        (
            if command -v sha256sum >/dev/null 2>&1; then
                dd if=/dev/zero bs=1M count=24 2>/dev/null | sha256sum >/dev/null 2>&1
            else
                dd if=/dev/zero of=/dev/null bs=1M count=512 2>/dev/null
            fi
        ) &
    done
    wait
    E4=$(date +%s 2>/dev/null || echo 0)
    T2="$(read_temp 0)"
    echo "  4 rdzenie (4x24 MB sha256): $((E4 - S4))s | T=${T1}->${T2} C" | tee -a "$REP"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Pelny Benchmark Sprzetu"
    echo "Data: $(date 2>/dev/null || echo brak)"
    echo "Kernel: $(uname -a 2>/dev/null || echo brak)"
    echo "================================================================"
    echo "Dostepne zegary CPU: $(cat "$CPUFREQ/scaling_available_frequencies" 2>/dev/null || echo brak)"
    echo "RAM / Swap:"
    grep -E '^(MemTotal|MemFree|MemAvailable|Cached|SwapTotal|SwapFree):' /proc/meminfo 2>/dev/null || true
    echo "zram0 disksize: $(cat /sys/block/zram0/disksize 2>/dev/null || echo brak)"
    echo "FB0 virtual_size: $(cat /sys/class/graphics/fb0/virtual_size 2>/dev/null || echo brak)"
    echo "FB0 bpp: $(cat /sys/class/graphics/fb0/bits_per_pixel 2>/dev/null || echo brak)"
    echo "ALSA cards:"
    cat /proc/asound/cards 2>/dev/null || true
    echo "Input devices:"
    grep -E '^(N: Name=)' /proc/bus/input/devices 2>/dev/null || true
    echo ""
} > "$REP"

# 1. CPU 1488 MHz
set_freq 1488000
cpu_test "SAFE_1488MHz"

# 2. CPU 1800 MHz (jesli dostepne)
if grep -q "1800000" "$CPUFREQ/scaling_available_frequencies" 2>/dev/null; then
    set_freq 1800000
    cpu_test "TURBO_1800MHz"
    set_freq 1488000
fi

# 3. RAM tmpfs 64 MB
echo "--- RAM (tmpfs 64 MB) ---" | tee -a "$REP"
dd if=/dev/zero of=/tmp/bench_ram.bin bs=1M count=64 2>&1 | tail -n 1 | tee -a "$REP"
dd if=/tmp/bench_ram.bin of=/dev/null bs=1M count=64 2>&1 | tail -n 1 | tee -a "$REP"
rm -f /tmp/bench_ram.bin

# 4. USB FAT32 32 MB
echo "--- USB FAT32 (HYBRIDOS 32 MB) ---" | tee -a "$REP"
dd if=/dev/zero of="$USB/HybridOS/.bench_usb.bin" bs=1M count=32 conv=fsync 2>&1 | tail -n 1 | tee -a "$REP"
dd if="$USB/HybridOS/.bench_usb.bin" of=/dev/null bs=1M count=32 2>&1 | tail -n 1 | tee -a "$REP"
rm -f "$USB/HybridOS/.bench_usb.bin"

echo "" | tee -a "$REP"
echo "Temperatura koncowa: $(read_temp 0) C" | tee -a "$REP"
sync
echo "GOTOWE! Raport zapisany w: $REP"
