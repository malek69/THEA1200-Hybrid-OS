#!/bin/sh
# ============================================================================
# cpu_bench_turbo.sh - Bezpieczny benchmark CPU 1488 MHz vs 1800 MHz
# ============================================================================
# 100% TimeMachine: zapisuje oryginalny scaling_max_freq i scaling_governor
# i ZAWSZE przywraca je przy wyjściu (trap EXIT/INT/TERM).
# Twardy bezpiecznik termiczny: 85°C (85000 m°C).

set -u

MAX_FREQ_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq"
CUR_FREQ_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"
GOV_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"
THERMAL_LIMIT_MC=85000

ORIG_MAX=""
ORIG_GOV=""

# Wykryj pendrive USB do zapisu raportu
OUT_DIR=""
for candidate in /run/media/usb /tmp/mnt/usb1 /tmp/mnt/usb0 /tmp/mnt/usb2; do
    if [ -d "$candidate" ] && [ -w "$candidate" ]; then
        OUT_DIR="$candidate"
        break
    fi
done
[ -n "$OUT_DIR" ] || OUT_DIR="/tmp"
REPORT="$OUT_DIR/thea1200_bench.txt"

read_temp_mc() {
    BEST=0
    for tz in /sys/class/thermal/thermal_zone*/temp; do
        if [ -r "$tz" ]; then
            VAL="$(cat "$tz" 2>/dev/null || echo 0)"
            case "$VAL" in ''|*[!0-9]*) VAL=0 ;; esac
            [ "$VAL" -gt "$BEST" ] && BEST="$VAL"
        fi
    done
    echo "$BEST"
}

restore_cpu() {
    if [ -n "$ORIG_MAX" ] && [ -w "$MAX_FREQ_PATH" ]; then
        echo "$ORIG_MAX" > "$MAX_FREQ_PATH" 2>/dev/null || true
    fi
    if [ -n "$ORIG_GOV" ]; then
        for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
            [ -w "$g" ] && echo "$ORIG_GOV" > "$g" 2>/dev/null || true
        done
    fi
    echo "[TIMEMACHINE] Przywrócono scaling_max_freq=${ORIG_MAX:-?} governor=${ORIG_GOV:-?}"
    sync 2>/dev/null || true
}
trap restore_cpu EXIT INT TERM

if [ -r "$MAX_FREQ_PATH" ]; then ORIG_MAX="$(cat "$MAX_FREQ_PATH" 2>/dev/null || true)"; fi
if [ -r "$GOV_PATH" ]; then ORIG_GOV="$(cat "$GOV_PATH" 2>/dev/null || true)"; fi

run_workload() {
    # Proste, deterministyczne obciążenie niezależne od zewnętrznych narzędzi
    # (działa na każdym BusyBox ash/sh i bash)
    i=0
    acc=1
    while [ "$i" -lt 60000 ]; do
        acc=$(( (acc * 1103515245 + 12345) & 2147483647 ))
        i=$((i + 1))
    done
    echo "$acc" >/dev/null
}

bench_at_freq() {
    TARGET="$1"
    TEMP_BEFORE="$(read_temp_mc)"
    if [ "$TEMP_BEFORE" -ge "$THERMAL_LIMIT_MC" ]; then
        echo "STOP: temperatura ${TEMP_BEFORE} mC >= limit ${THERMAL_LIMIT_MC} mC!" | tee -a "$REPORT"
        return 1
    fi

    if [ -w "$MAX_FREQ_PATH" ]; then
        echo "$TARGET" > "$MAX_FREQ_PATH" 2>/dev/null || true
    fi
    for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
        [ -w "$g" ] && echo performance > "$g" 2>/dev/null || true
    done
    sleep 1

    ACTUAL_CUR="$(cat "$CUR_FREQ_PATH" 2>/dev/null || echo '?')"
    ACTUAL_MAX="$(cat "$MAX_FREQ_PATH" 2>/dev/null || echo '?')"

    START_TS="$(date +%s)"
    run_workload
    END_TS="$(date +%s)"
    ELAPSED=$((END_TS - START_TS))
    TEMP_AFTER="$(read_temp_mc)"

    echo "Cel: ${TARGET} kHz | Max: ${ACTUAL_MAX} kHz | Cur: ${ACTUAL_CUR} kHz | Czas: ${ELAPSED}s | Temp: ${TEMP_BEFORE} -> ${TEMP_AFTER} mC" | tee -a "$REPORT"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Benchmark CPU (TimeMachine)"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "Oryginalny max_freq: ${ORIG_MAX:-?} | governor: ${ORIG_GOV:-?}"
    echo "================================================================"
} > "$REPORT"

echo "Start benchmarku (raport: $REPORT)..."
bench_at_freq 1488000
sleep 2
bench_at_freq 1800000

echo "Gotowe! Raport zapisany w: $REPORT"
