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
LOG_FILE="/tmp/thea1200_hybrid_boot.log"

save_and_set_turbo_cpu() {
    GOV_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"
    if [ -r "$GOV_PATH" ] && [ -w "$GOV_PATH" ]; then
        cat "$GOV_PATH" > "$ORIG_GOV_FILE" 2>/dev/null || true
        for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
            echo performance > "$g" 2>/dev/null || true
        done
        echo "[TURBO] cpufreq governor ustawiony na: performance" >> "$LOG_FILE"
    else
        echo "[INFO] Brak zapisu do cpufreq — pomijam tuning CPU" >> "$LOG_FILE"
    fi
}

restore_timemachine() {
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
