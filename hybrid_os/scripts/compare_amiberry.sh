#!/bin/sh
# ============================================================================
# compare_amiberry.sh - Test A/B Aura3D: Twój A53 64-bit vs Pandory armhf
# ============================================================================
# Montuje HybridOS/thea_amiberry_a53.sqxz (read-only) i porównuje z Pandory.
# Zapisuje cmp_a53.bmp, cmp_pandory.bmp oraz compare_amiberry.log na USB.

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
DEMO="$USB/Demos/Aura3D_Battle_AGA_THEA1200.hdf"
CFG="$USB/Demos/Aura3D_Battle_AGA_THEA1200.cfg"
LOG="$USB/HybridOS/compare_amiberry.log"
FBSHOT="/tmp/fbshot"
A53_SQXZ="$USB/HybridOS/thea_amiberry_a53.sqxz"
A53_MNT="/tmp/a53root"
A53_LOOP=""

cleanup() {
    umount "$A53_MNT" 2>/dev/null || true
    [ -n "$A53_LOOP" ] && losetup -d "$A53_LOOP" 2>/dev/null || true
    sync 2>/dev/null || true
}
trap cleanup EXIT INT TERM

[ -f "$DEMO" ] || { echo "BLAD: brak $DEMO" >&2; exit 1; }
[ -f "$A53_SQXZ" ] || { echo "BLAD: brak $A53_SQXZ" >&2; exit 1; }

cp -f "$USB/HybridOS/fbshot_aarch64" "$FBSHOT" && chmod 755 "$FBSHOT"

mkdir -p "$A53_MNT"
A53_LOOP="$(losetup -f)"
losetup -r "$A53_LOOP" "$A53_SQXZ"
mount -t squashfs -o ro "$A53_LOOP" "$A53_MNT"

read_temp() {
    v="$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo 0)"
    [ "$v" -gt 1000 ] 2>/dev/null && v=$((v / 1000))
    echo "$v"
}

run_cmd() {
    LABEL="$1"
    SHOT="$2"
    shift 2
    echo "=== TEST: $LABEL ===" | tee -a "$LOG"
    T0="$(read_temp)"
    echo "Temp start: ${T0} C" | tee -a "$LOG"

    "$@" >/tmp/ami_"$LABEL".log 2>&1 &
    PID=$!
    sleep 8
    "$FBSHOT" "$SHOT" 2>/dev/null && echo "[OK] Zrzut: $SHOT" | tee -a "$LOG" || echo "[WARN] Brak zrzutu" | tee -a "$LOG"
    T1="$(read_temp)"
    echo "Temp po 8s: ${T1} C" | tee -a "$LOG"
    sleep 3
    kill -TERM "$PID" 2>/dev/null || true
    sleep 1
    kill -KILL "$PID" 2>/dev/null || true
    wait "$PID" 2>/dev/null || true
    tail -n 10 /tmp/ami_"$LABEL".log >> "$LOG" 2>/dev/null || true
    echo "" | tee -a "$LOG"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Porownanie Amiberry-Lite A/B (Aura3D)"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "================================================================"
} > "$LOG"

run_cmd "A53_64BIT_5.9.7" "$USB/HybridOS/cmp_a53.bmp" \
    "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
    --library-path "$A53_MNT/lib64" \
    "$A53_MNT/amiberry-lite-a53" -f "$CFG"

# Sprawdź Amiberry z Pandory (32-bit armhf 5.9.6)
PANDORY_BIN=""
for p in /run/pandory-apps/amiberry/bin/amiberry /run/pandory-apps/amiberry/amiberry; do
    if [ -x "$p" ]; then PANDORY_BIN="$p"; break; fi
done
if [ -n "$PANDORY_BIN" ]; then
    run_cmd "PANDORY_ARMHF_5.9.6" "$USB/HybridOS/cmp_pandory.bmp" "$PANDORY_BIN" -f "$CFG"
else
    echo "INFO: Pandory Amiberry.app nie jest zamontowany (sprawdź z karuzeli: Pandory -> Start Amiberry Lite)." | tee -a "$LOG"
fi

echo "GOTOWE! Log: $LOG"
