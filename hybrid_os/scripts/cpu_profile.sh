#!/bin/sh
# ============================================================================
# cpu_profile.sh - Bezpieczny profil CPU THEA1200 (domyślnie 1488 MHz)
# ============================================================================
# Użycie:
#   sh cpu_profile.sh status   - tylko podgląd (domyślne)
#   sh cpu_profile.sh safe     - bezpieczne 1488 MHz
#   sh cpu_profile.sh turbo    - opcjonalne 1800 MHz (bezpiecznik 85°C!)

set -u

MAX_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq"
CUR_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"
GOV_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"
SAFE_FREQ=1488000
TURBO_FREQ=1800000
THERMAL_LIMIT_MC=85000

read_temp_c() {
    BEST=0
    for tz in /sys/class/thermal/thermal_zone*/temp; do
        if [ -r "$tz" ]; then
            VAL="$(cat "$tz" 2>/dev/null || echo 0)"
            case "$VAL" in ''|*[!0-9]*) VAL=0 ;; esac
            [ "$VAL" -gt 1000 ] && VAL=$((VAL / 1000))
            [ "$VAL" -gt "$BEST" ] && BEST="$VAL"
        fi
    done
    echo "$BEST"
}

show_status() {
    echo "CPU cur : $(cat "$CUR_PATH" 2>/dev/null || echo '?') kHz"
    echo "CPU max : $(cat "$MAX_PATH" 2>/dev/null || echo '?') kHz"
    echo "Governor: $(cat "$GOV_PATH" 2>/dev/null || echo '?')"
    echo "Temp    : $(read_temp_c) C"
}

MODE="${1:-status}"
case "$MODE" in
    status)
        show_status
        ;;
    safe)
        [ -w "$MAX_PATH" ] && echo "$SAFE_FREQ" > "$MAX_PATH" 2>/dev/null || true
        echo "[OK] Ustawiono bezpieczny profil 1488 MHz"
        show_status
        ;;
    turbo)
        TEMP="$(read_temp_c)"
        if [ "$TEMP" -ge 85 ]; then
            echo "BLAD: temperatura ${TEMP} C >= 85 C — odmawiam trybu Turbo!" >&2
            exit 1
        fi
        [ -w "$MAX_PATH" ] && echo "$TURBO_FREQ" > "$MAX_PATH" 2>/dev/null || true
        echo "[UWAGA] Ustawiono opcjonalny profil 1800 MHz (limit 85 C)"
        show_status
        ;;
    *)
        echo "Użycie: $0 {status|safe|turbo}" >&2
        exit 1
        ;;
esac
