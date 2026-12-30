#!/bin/sh
# ============================================================================
# turbo_boot.sh - Bezpieczny szkielet startu THEA1200 Hybrid OS (TimeMachine)
# ============================================================================
# Zasady:
#   - 100% działania w RAM (/tmp, /run) + read-only SquashFS z USB
#   - Zero zapisów do pamięci wewnętrznej eMMC
#   - Przed zmianą governora CPU zapisuje stan i przywraca go w trap EXIT

set -u

ORIG_GOV_FILE="/tmp/thea1200_orig_governor"
ORIG_MAX_FILE="/tmp/thea1200_orig_max_freq"
LOG_FILE="/tmp/thea1200_hybrid_boot.log"

# Domyślnie bezpieczne 1488000 (1.488 GHz). Ustaw THEA1200_TURBO_FREQ=1800000
# wyłącznie do świadomych testów z kontrolą temperatury.
TARGET_MAX_FREQ="${THEA1200_TURBO_FREQ:-1488000}"

save_and_set_turbo_cpu() {
    GOV_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"
    MAX_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq"

    if [ -r "$GOV_PATH" ] && [ -w "$GOV_PATH" ]; then
        cat "$GOV_PATH" > "$ORIG_GOV_FILE" 2>/dev/null || true
        for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
            echo performance > "$g" 2>/dev/null || true
        done
        echo "[TURBO] cpufreq governor ustawiony na: performance" >> "$LOG_FILE"
    else
        echo "[INFO] Brak zapisu do scaling_governor — pomijam" >> "$LOG_FILE"
    fi

    if [ -r "$MAX_PATH" ] && [ -w "$MAX_PATH" ]; then
        cat "$MAX_PATH" > "$ORIG_MAX_FILE" 2>/dev/null || true
        echo "$TARGET_MAX_FREQ" > "$MAX_PATH" 2>/dev/null || true
        echo "[TURBO] scaling_max_freq ustawiony na: $(cat "$MAX_PATH" 2>/dev/null)" >> "$LOG_FILE"
    fi
}

restore_timemachine() {
    if [ -r "$ORIG_MAX_FILE" ]; then
        OLD_MAX="$(cat "$ORIG_MAX_FILE")"
        MAX_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq"
        if [ -w "$MAX_PATH" ]; then
            echo "$OLD_MAX" > "$MAX_PATH" 2>/dev/null || true
            echo "[TIMEMACHINE] Przywrócono scaling_max_freq: $OLD_MAX" >> "$LOG_FILE"
        fi
    fi
    if [ -r "$ORIG_GOV_FILE" ]; then
        OLD_GOV="$(cat "$ORIG_GOV_FILE")"
        for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
            echo "$OLD_GOV" > "$g" 2>/dev/null || true
        done
        echo "[TIMEMACHINE] Przywrócono governor: $OLD_GOV" >> "$LOG_FILE"
    fi
}

trap restore_timemachine EXIT

echo "=== Start THEA1200 Hybrid OS ($(date 2>/dev/null || echo 'brak')) ===" > "$LOG_FILE"
save_and_set_turbo_cpu

# Tu w Etapie 2 zostanie podpięty:
#   1. montaż read-only thea1200_os.sqxz z USB (/run/thea1200-os/root)
#   2. uruchomienie amigowo-linuxowego launchera (SDL3 / Mali GLES, 1280x720@50)
#   3. obsługa opcjonalnego USB Wi-Fi / Bluetooth / SSH (jeśli wykryto dongle)
exit 0
