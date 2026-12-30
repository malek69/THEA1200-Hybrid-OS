#!/bin/sh
# ============================================================================
# autostart.sh - Główny punkt startu THEA1200 Hybrid OS (TimeMachine)
# ============================================================================
# Uruchamia lekki launcher Workbench w konsoli aarch64.
# Nie modyfikuje eMMC — wszystkie zmiany tymczasowe żyją w RAM (/tmp, /run).

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LAUNCHER="$SCRIPT_DIR/hybrid_launcher.py"
LOG_FILE="$SCRIPT_DIR/hybrid_boot.log"

echo "=== Start THEA1200 Hybrid OS ($(date 2>/dev/null || echo 'brak')) ===" > "$LOG_FILE" 2>/dev/null || true

if command -v python3 >/dev/null 2>&1 && [ -f "$LAUNCHER" ]; then
    exec python3 "$LAUNCHER"
else
    echo "INFO: brak python3 lub $LAUNCHER — uruchamiam powłokę diagnostyczną."
    echo "Uruchom ręcznie: python3 $LAUNCHER"
    exec /bin/sh
fi
