#!/bin/sh
# ============================================================================
# autostart.sh - Główny punkt startu THEA1200 Hybrid OS (TimeMachine)
# ============================================================================
# Uruchamia lekki launcher Workbench w konsoli aarch64.
# Nie modyfikuje eMMC — wszystkie zmiany tymczasowe żyją w RAM (/tmp, /run).

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
FB_RUNNER="$SCRIPT_DIR/run_fb_launcher.sh"
LAUNCHER_SH="$SCRIPT_DIR/hybrid_launcher.sh"
LAUNCHER_PY="$SCRIPT_DIR/hybrid_launcher.py"
LOG_FILE="$SCRIPT_DIR/hybrid_boot.log"

echo "=== Start THEA1200 Hybrid OS ($(date 2>/dev/null || echo 'brak')) ===" > "$LOG_FILE" 2>/dev/null || true

if [ -e /dev/fb0 ] && [ -f "$FB_RUNNER" ] && [ -f "$SCRIPT_DIR/thea_fb_launcher_aarch64" ]; then
    exec sh "$FB_RUNNER"
elif [ -f "$LAUNCHER_SH" ]; then
    exec sh "$LAUNCHER_SH"
elif command -v python3 >/dev/null 2>&1 && [ -f "$LAUNCHER_PY" ]; then
    exec python3 "$LAUNCHER_PY"
else
    echo "INFO: brak launchera w $SCRIPT_DIR — uruchamiam powłokę diagnostyczną."
    exec /bin/sh
fi
