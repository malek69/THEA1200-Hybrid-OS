#!/bin/sh
# ============================================================================
# compare_amiberry.sh - Test A/B Aura3D na obu wersjach Amiberry-Lite
# ============================================================================
# 1. Twój build: amiberry-lite-a53 (5.9.7, Cortex-A53 -O3 + LTO)
# 2. Build Pandory: Amiberry.app (5.9.6)
# Robi zrzuty ekranu BMP z /dev/fb0 po 8s i zapisuje compare_amiberry.log.

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
DEMO="$USB/Demos/Aura3D_Battle_AGA_THEA1200.hdf"
CFG="$USB/Demos/Aura3D_Battle_AGA_THEA1200.cfg"
LOG="$USB/HybridOS/compare_amiberry.log"
FBSHOT="/tmp/fbshot"
A53_BIN="/tmp/amiberry-lite-a53"

[ -f "$DEMO" ] || { echo "BLAD: brak $DEMO" >&2; exit 1; }

cp -f "$USB/HybridOS/fbshot_aarch64" "$FBSHOT" && chmod 755 "$FBSHOT"
cp -f "$USB/HybridOS/amiberry-lite-a53" "$A53_BIN" && chmod 755 "$A53_BIN"

read_temp() {
    v="$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo 0)"
    [ "$v" -gt 1000 ] 2>/dev/null && v=$((v / 1000))
    echo "$v"
}

run_one() {
    LABEL="$1"
    BIN="$2"
    SHOT="$3"
    echo "=== TEST: $LABEL ===" | tee -a "$LOG"
    T0="$(read_temp)"
    echo "Temp start: ${T0} C | Binary: $BIN" | tee -a "$LOG"

    if [ -f "$CFG" ]; then
        "$BIN" -f "$CFG" >/tmp/ami_"$LABEL".log 2>&1 &
    else
        "$BIN" -0 "$DEMO" >/tmp/ami_"$LABEL".log 2>&1 &
    fi
    PID=$!
    sleep 8
    "$FBSHOT" "$SHOT" 2>/dev/null && echo "[OK] Zrzut: $SHOT" | tee -a "$LOG" || echo "[WARN] Nie udalo sie zrobic zrzutu" | tee -a "$LOG"
    T1="$(read_temp)"
    echo "Temp po 8s: ${T1} C" | tee -a "$LOG"
    sleep 4
    kill -TERM "$PID" 2>/dev/null || true
    sleep 1
    kill -KILL "$PID" 2>/dev/null || true
    wait "$PID" 2>/dev/null || true
    tail -n 5 /tmp/ami_"$LABEL".log >> "$LOG" 2>/dev/null || true
    echo "" | tee -a "$LOG"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Porownanie Amiberry-Lite A/B (Aura3D)"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "================================================================"
} > "$LOG"

run_one "A53_5.9.7" "$A53_BIN" "$USB/HybridOS/cmp_a53.bmp"

# Próba znalezienia binarki Amiberry z Pandory (jeśli jest zamontowana)
PANDORY_BIN=""
for p in /run/pandory-apps/amiberry/bin/amiberry /run/pandory-apps/amiberry/amiberry; do
    if [ -x "$p" ]; then PANDORY_BIN="$p"; break; fi
done
if [ -n "$PANDORY_BIN" ]; then
    run_one "PANDORY_5.9.6" "$PANDORY_BIN" "$USB/HybridOS/cmp_pandory.bmp"
else
    echo "INFO: Pandory Amiberry.app nie jest teraz zamontowany — przetestowany tylko Twój A53." | tee -a "$LOG"
fi

sync
echo "GOTOWE! Log: $LOG"
