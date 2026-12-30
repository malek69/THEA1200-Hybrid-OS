#!/bin/sh
# ============================================================================
# run_fb_launcher.sh - Uruchamia graficzny launcher /dev/fb0 w pętli akcji
# ============================================================================
# Działa bez problemu z partycji exFAT (noexec): kopiuje binarkę do RAM (/tmp)
# i obsługuje akcje zwracane przez thea_fb_launcher (THEA1200_ACTION=...).

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SRC_BIN="$SCRIPT_DIR/thea_fb_launcher_aarch64"
[ -f "$SRC_BIN" ] || SRC_BIN="$SCRIPT_DIR/thea_fb_launcher"
RUN_BIN="/tmp/thea_fb_launcher"

if [ ! -f "$SRC_BIN" ] || [ ! -e /dev/fb0 ]; then
    echo "INFO: brak binarki lub /dev/fb0 — uruchamiam launcher tekstowy."
    exec sh "$SCRIPT_DIR/hybrid_launcher.sh"
fi

cp -f "$SRC_BIN" "$RUN_BIN"
chmod 755 "$RUN_BIN"

while true; do
    OUT="$("$RUN_BIN" 2>/tmp/thea_fb_launcher.log || true)"
    LAUNCH="$(printf '%s\n' "$OUT" | awk -F= '/^THEA1200_LAUNCH=/ {print $2; exit}')"
    if [ -n "$LAUNCH" ]; then
        if [ -f "$SCRIPT_DIR/smart_amiga_launch.sh" ]; then
            sh "$SCRIPT_DIR/smart_amiga_launch.sh" "$LAUNCH"
        else
            echo "Wybrano: $LAUNCH (brak smart_amiga_launch.sh)"
        fi
        printf "\nNacisnij Enter..."
        read -r _dummy || true
        continue
    fi
    ACTION="$(printf '%s\n' "$OUT" | awk -F= '/^THEA1200_ACTION=/ {print $2; exit}')"
    case "$ACTION" in
        tools)
            sh "$SCRIPT_DIR/linux_tools.sh"
            ;;
        cpu)
            sh "$SCRIPT_DIR/cpu_profile.sh" status
            printf "\nWpisz 'safe' (1488), 'turbo' (1800) lub Enter aby wrocic: "
            read -r mode || mode=""
            case "$mode" in
                safe|turbo) sh "$SCRIPT_DIR/cpu_profile.sh" "$mode" ;;
            esac
            printf "\nNacisnij Enter..."
            read -r _dummy || true
            ;;
        diag)
            clear 2>/dev/null || true
            echo "=== DIAGNOSTYKA THEA1200 (read-only) ==="
            free -m 2>/dev/null || head -n 8 /proc/meminfo
            echo "--- SquashFS ---"
            mount 2>/dev/null | grep squashfs || echo "(brak)"
            echo "--- Temperatury ---"
            for tz in /sys/class/thermal/thermal_zone*/temp; do
                [ -r "$tz" ] && echo "$tz = $(cat "$tz" 2>/dev/null)"
            done
            printf "\nNacisnij Enter..."
            read -r _dummy || true
            ;;
        apps)
            sh "$SCRIPT_DIR/hybrid_launcher.sh"
            ;;
        *)
            exit 0
            ;;
    esac
done
