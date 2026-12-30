#!/bin/sh
# ============================================================================
# init_hybrid.sh - Lekki runtime THEA1200 Hybrid OS (SquashFS ro + tmpfs)
# ============================================================================
# Cel: oszczędność 471 MB RAM — w przeciwieństwie do Pandory (24x loop mount),
# montuje wyłącznie jedną wybraną aplikację naraz i odmontowuje ją po wyjściu.

set -eu

RUNTIME_ROOT="/run/thea1200-hybrid"
APP_MOUNT="$RUNTIME_ROOT/active-app"
APP_LOOP=""
ORIG_GOV=""
ORIG_MAX=""
LOG_FILE="/tmp/thea1200_hybrid.log"

cleanup() {
    status=$?
    if [ -n "${APP_MOUNT:-}" ] && mountpoint -q "$APP_MOUNT" 2>/dev/null; then
        umount "$APP_MOUNT" 2>/dev/null || true
    fi
    if [ -n "${APP_LOOP:-}" ]; then
        losetup -d "$APP_LOOP" 2>/dev/null || true
    fi
    if [ -n "$ORIG_MAX" ] && [ -w /sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq ]; then
        echo "$ORIG_MAX" > /sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq 2>/dev/null || true
    fi
    if [ -n "$ORIG_GOV" ]; then
        for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
            [ -w "$g" ] && echo "$ORIG_GOV" > "$g" 2>/dev/null || true
        done
    fi
    echo "[TIMEMACHINE] Sprzątanie zakończone (status=$status)" >> "$LOG_FILE"
    exit "$status"
}
trap cleanup EXIT INT TERM

echo "=== THEA1200 Hybrid OS runtime (aarch64, TimeMachine) ===" > "$LOG_FILE"

# Opcjonalne uruchomienie pojedynczej paczki .app / .sqxz
if [ "${1:-}" != "" ]; then
    APP_IMG="$1"
    shift
    if [ ! -f "$APP_IMG" ]; then
        echo "BLAD: brak pliku aplikacji: $APP_IMG" >&2
        exit 1
    fi
    mkdir -p "$APP_MOUNT"
    APP_LOOP="$(losetup -f)"
    losetup -r "$APP_LOOP" "$APP_IMG"
    mount -t squashfs -o ro "$APP_LOOP" "$APP_MOUNT"
    echo "[MOUNT] $APP_IMG -> $APP_MOUNT ($APP_LOOP, ro)" >> "$LOG_FILE"

    if [ -x "$APP_MOUNT/run.sh" ]; then
        "$APP_MOUNT/run.sh" "$@"
    else
        echo "BLAD: paczka $APP_IMG nie zawiera wykonywalnego run.sh" >&2
        exit 1
    fi
else
    echo "Użycie: sh init_hybrid.sh <sciezka_do_aplikacji.app|sqxz> [argumenty...]"
fi
