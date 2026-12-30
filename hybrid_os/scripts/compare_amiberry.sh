#!/bin/sh
# ============================================================================
# compare_amiberry.sh - 2 testy Amiberry-Lite 5.9.7 (64-bit Cortex-A53)
# ============================================================================
# Test 1: Aura3D_Battle_AGA_THEA1200.hdf (12s, zrzut cmp_a53_aura3d.bmp)
# Test 2: VectorDemos_AGA_THEA1200.hdf   (12s, zrzut cmp_a53_vector.bmp)
# Mierzy na żywo: CPU%, RAM MB, temp CPU/GPU, czas działania + log z Amiberry.

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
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

[ -f "$A53_SQXZ" ] || { echo "BLAD: brak $A53_SQXZ" >&2; exit 1; }
cp -f "$USB/HybridOS/fbshot_aarch64" "$FBSHOT" && chmod 755 "$FBSHOT"

mkdir -p "$A53_MNT"
A53_LOOP="$(losetup -f)"
losetup -r "$A53_LOOP" "$A53_SQXZ"
mount -t squashfs -o ro "$A53_LOOP" "$A53_MNT"

read_temp() {
    v="$(cat "/sys/class/thermal/thermal_zone${1:-0}/temp" 2>/dev/null || echo 0)"
    [ "$v" -gt 1000 ] 2>/dev/null && v=$((v / 1000))
    echo "$v"
}

read_mem_used_mb() {
    awk '/^MemTotal:/ {t=$2} /^MemFree:/ {f=$2} /^Buffers:/ {b=$2} /^Cached:/ {c=$2} END {print int((t-f-b-c)/1024)}' /proc/meminfo 2>/dev/null || echo 0
}

run_demo_test() {
    NAME="$1"
    DEMO="$2"
    CFG="$3"
    SHOT="$4"
    echo "=== TEST: $NAME ===" | tee -a "$LOG"
    if [ ! -f "$DEMO" ]; then
        echo "  POMINIETO (brak $DEMO)" | tee -a "$LOG"
        return 0
    fi
    T0="$(read_temp 0)"
    G0="$(read_temp 1)"
    M0="$(read_mem_used_mb)"

    KICK="$USB/THEA1200/Kickstarts/kick40068.A1200"
    UAE="/tmp/thea_${NAME}.uae"
    cat > "$UAE" <<EOF
use_gui=no
cpu_model=68020
cpu_speed=max
cachesize=8192
chipset=aga
chipmem_size=4
fastmem_size=8
z3mem_size=32
ntsc=false
gfx_width=1280
gfx_height=720
gfx_linemode=double
immediate_blits=true
waiting_blits=disabled
fast_copper=true
sound_output=exact
sound_frequency=44100
kickstart_rom_file=$KICK
hardfile2=rw,DH0:$DEMO,32,1,2,512,0,,uae0
EOF
    HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=alsa \
    "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
        --library-path "$A53_MNT/lib64" \
        --preload "$A53_MNT/lib64/libthea_fb_present.so" \
        "$A53_MNT/amiberry-lite-a53" -f "$UAE" -G -s use_gui=no >/tmp/ami_"$NAME".log 2>&1 &
    PID=$!

    MAX_T="$T0"
    MAX_M="$M0"
    ALIVE=0
    i=1
    while [ "$i" -le 12 ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            TC="$(read_temp 0)"
            MC="$(read_mem_used_mb)"
            [ "$TC" -gt "$MAX_T" ] && MAX_T="$TC"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
            if [ "$i" -eq 8 ]; then
                "$FBSHOT" "$SHOT" 2>/dev/null && echo "  [OK] Zrzut w 8s: $SHOT" | tee -a "$LOG" || echo "  [WARN] Brak zrzutu" | tee -a "$LOG"
            fi
        else
            echo "  [INFO] Proces zakończył się po ${i}s" | tee -a "$LOG"
            break
        fi
        i=$((i + 1))
    done

    kill -TERM "$PID" 2>/dev/null || true
    sleep 1
    kill -KILL "$PID" 2>/dev/null || true
    RC=0
    wait "$PID" || RC=$?

    T1="$(read_temp 0)"
    G1="$(read_temp 1)"
    echo "  Czas działania: ${ALIVE}/12s (exit=$RC)" | tee -a "$LOG"
    echo "  RAM used: ${M0} MB -> szczyt ${MAX_M} MB (+$((MAX_M - M0)) MB)" | tee -a "$LOG"
    echo "  Temp CPU: ${T0} -> szczyt ${MAX_T} -> ${T1} C | GPU: ${G0} -> ${G1} C" | tee -a "$LOG"
    tail -n 25 /tmp/ami_"$NAME".log >> "$LOG" 2>/dev/null || true
    echo "" | tee -a "$LOG"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - 2 testy Amiberry-Lite 5.9.7 (64-bit A53)"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "================================================================"
} > "$LOG"

run_demo_test "Aura3D_Battle" \
    "$USB/Demos/Aura3D_Battle_AGA_THEA1200.hdf" \
    "$USB/Demos/Aura3D_Battle_AGA_THEA1200.cfg" \
    "$USB/HybridOS/cmp_a53_aura3d.bmp"

run_demo_test "VectorDemos" \
    "$USB/Demos/VectorDemos_AGA_THEA1200.hdf" \
    "$USB/Demos/VectorDemos_AGA_THEA1200.cfg" \
    "$USB/HybridOS/cmp_a53_vector.bmp"

sync
echo "GOTOWE! Log: $LOG"
