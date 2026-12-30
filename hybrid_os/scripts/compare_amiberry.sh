#!/bin/sh
# ============================================================================
# compare_amiberry.sh - 3 testy izolujące 64-bit Amiberry-Lite 5.9.7 (A53)
# ============================================================================
# Rozstrzyga dokładnie, czy exit=139 pochodzi z:
#   1) samego Amiberry (no-JIT, no-preload, no-audio)
#   2) shimu obrazu libthea_fb_present.so (no-JIT, z preload)
#   3) JIT aarch64 (cachesize=8192, z preload)

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
DEMO="$USB/Demos/Aura3D_Battle_AGA_THEA1200.hdf"
KICK="$USB/THEA1200/Kickstarts/kick40068.A1200"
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

run_case() {
    NAME="$1"
    CACHE="$2"
    USE_PRELOAD="$3"
    SHOT="$4"
    echo "=== TEST: $NAME (cachesize=$CACHE preload=$USE_PRELOAD) ===" | tee -a "$LOG"
    UAE="/tmp/thea_${NAME}.uae"
    cat > "$UAE" <<EOF
use_gui=no
write_logfile=yes
cpu_model=68020
cpu_speed=max
cachesize=$CACHE
chipset=aga
chipmem_size=4
fastmem_size=8
ntsc=false
gfx_width=1280
gfx_height=720
sound_output=none
kickstart_rom_file=$KICK
hardfile2=rw,DH0:$DEMO,32,1,2,512,0,,uae0
EOF
    mkdir -p /tmp/amiberry/conf /tmp/amiberry/logs
    cat > /tmp/amiberry/conf/amiberry.conf <<EOF
write_logfile=yes
EOF
    T0="$(read_temp 0)"
    M0="$(read_mem_used_mb)"

    if [ "$USE_PRELOAD" = "1" ]; then
        HOME=/tmp XDG_CONFIG_HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy \
        "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
            --library-path "$A53_MNT/lib64" \
            --preload "$A53_MNT/lib64/libthea_fb_present.so" \
            "$A53_MNT/amiberry-lite-a53" -f "$UAE" -G >/tmp/ami_"$NAME".log 2>&1 &
    else
        HOME=/tmp XDG_CONFIG_HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy \
        "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
            --library-path "$A53_MNT/lib64" \
            "$A53_MNT/amiberry-lite-a53" -f "$UAE" -G >/tmp/ami_"$NAME".log 2>&1 &
    fi
    PID=$!

    ALIVE=0
    MAX_M="$M0"
    i=1
    while [ "$i" -le 10 ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            MC="$(read_mem_used_mb)"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
            if [ "$i" -eq 7 ] && [ -n "$SHOT" ]; then
                "$FBSHOT" "$SHOT" 2>/dev/null && echo "  [OK] Zrzut w 7s: $SHOT" | tee -a "$LOG" || true
            fi
        else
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
    echo "  Czas: ${ALIVE}/10s | exit=$RC | RAM ${M0}->${MAX_M} MB | Temp ${T0}->${T1} C" | tee -a "$LOG"
    tail -n 15 /tmp/ami_"$NAME".log >> "$LOG" 2>/dev/null || true
    echo "" | tee -a "$LOG"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - 3 testy izolujące Amiberry-Lite 5.9.7 A53"
    echo "Data: $(date 2>/dev/null || echo 'brak')"
    echo "================================================================"
} > "$LOG"

run_case "1_NOJIT_NOPRELOAD" 0 0 ""
run_case "2_NOJIT_FB_SHIM"   0 1 "$USB/HybridOS/cmp_a53_nojit.bmp"
run_case "3_JIT_NOPRELOAD"   8192 0 ""
run_case "4_JIT_FB_SHIM"     8192 1 "$USB/HybridOS/cmp_a53_jit.bmp"

# Test 5: Amiberry-Lite 5.9.6 z Pandory (32-bit armhf, natywne libmali.so)
PAPP="$USB/Pandory/.Apps/Amiberry/Amiberry.app"
if [ -f "$PAPP" ]; then
    echo "=== TEST: 5_PANDORY_ARMHF_5.9.6 ===" | tee -a "$LOG"
    PMNT="/tmp/p_ami"
    mkdir -p "$PMNT"
    PLOOP="$(losetup -f)"
    losetup -r "$PLOOP" "$PAPP"
    mount -t squashfs -o ro "$PLOOP" "$PMNT"
    UAE_P="/tmp/thea_pandory.uae"
    cat > "$UAE_P" <<EOF
use_gui=no
cpu_model=68020
cpu_speed=max
cachesize=8192
chipset=aga
chipmem_size=4
fastmem_size=8
ntsc=false
gfx_width=1280
gfx_height=720
sound_output=none
kickstart_rom_file=$KICK
hardfile2=rw,DH0:$DEMO,32,1,2,512,0,,uae0
EOF
    T0="$(read_temp 0)"
    M0="$(read_mem_used_mb)"
    "$PMNT/bin/amiberry-lite" -f "$UAE_P" -G >/tmp/ami_pandory.log 2>&1 &
    PID=$!
    ALIVE=0
    MAX_M="$M0"
    i=1
    while [ "$i" -le 12 ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            MC="$(read_mem_used_mb)"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
            if [ "$i" -eq 8 ]; then
                "$FBSHOT" "$USB/HybridOS/cmp_pandory_armhf.bmp" 2>/dev/null && echo "  [OK] Zrzut w 8s: cmp_pandory_armhf.bmp" | tee -a "$LOG" || true
            fi
        else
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
    echo "  Czas: ${ALIVE}/12s | exit=$RC | RAM ${M0}->${MAX_M} MB | Temp ${T0}->${T1} C" | tee -a "$LOG"
    tail -n 15 /tmp/ami_pandory.log >> "$LOG" 2>/dev/null || true
    umount "$PMNT" 2>/dev/null || true
    losetup -d "$PLOOP" 2>/dev/null || true
    echo "" | tee -a "$LOG"
fi

# Test 6: Duży Amiberry 8.6.1 (64-bit Cortex-A53, SDL3 + ImGui)
A8_SQXZ="$USB/HybridOS/thea_amiberry8_a53.sqxz"
if [ -f "$A8_SQXZ" ]; then
    echo "=== TEST: 6_AMIBERRY_8.6.1_A53_SDL3 ===" | tee -a "$LOG"
    A8_MNT="/tmp/a8root_cmp"
    mkdir -p "$A8_MNT"
    A8_LOOP="$(losetup -f)"
    losetup -r "$A8_LOOP" "$A8_SQXZ"
    mount -t squashfs -o ro "$A8_LOOP" "$A8_MNT"
    UAE_8="/tmp/thea_a8.uae"
    cat > "$UAE_8" <<EOF
use_gui=no
write_logfile=yes
cpu_model=68020
cpu_speed=max
cachesize=8192
chipset=aga
chipmem_size=4
fastmem_size=8
ntsc=false
gfx_width=1280
gfx_height=720
sound_output=none
kickstart_rom_file=$KICK
hardfile2=rw,DH0:$DEMO,32,1,2,512,0,,uae0
EOF
    T0="$(read_temp 0)"
    M0="$(read_mem_used_mb)"
    HOME=/tmp XDG_RUNTIME_DIR=/tmp XDG_CONFIG_HOME=/tmp \
        SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy \
        "$A8_MNT/lib64/ld-linux-aarch64.so.1" \
        --library-path "$A8_MNT/lib64" \
        "$A8_MNT/bin/amiberry" -f "$UAE_8" -G >/tmp/ami_a8.log 2>&1 &
    PID=$!
    ALIVE=0
    MAX_M="$M0"
    i=1
    while [ "$i" -le 12 ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            MC="$(read_mem_used_mb)"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
        else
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
    echo "  Czas: ${ALIVE}/12s | exit=$RC | RAM ${M0}->${MAX_M} MB | Temp ${T0}->${T1} C" | tee -a "$LOG"
    tail -n 15 /tmp/ami_a8.log >> "$LOG" 2>/dev/null || true
    umount "$A8_MNT" 2>/dev/null || true
    losetup -d "$A8_LOOP" 2>/dev/null || true
    echo "" | tee -a "$LOG"
fi

# Test 7: Oryginalny Redquark-Amiberry-Lite 5.8.10 z THEA1200 (z backupu USB, read-only)
ORIG_AMI="$(ls "$USB"/HybridOS/dump_*/carousel/usr__bin__amiberry 2>/dev/null | head -n 1 || true)"
if [ -n "$ORIG_AMI" ] && [ -f "$ORIG_AMI" ]; then
    echo "=== TEST: 7_STOCK_THEA1200_5.8.10 ===" | tee -a "$LOG"
    cp -f "$ORIG_AMI" /tmp/amiberry_stock && chmod 755 /tmp/amiberry_stock
    UAE_S="/tmp/thea_stock.uae"
    cat > "$UAE_S" <<EOF
use_gui=no
write_logfile=yes
cpu_model=68020
cpu_speed=max
cachesize=8192
chipset=aga
chipmem_size=4
fastmem_size=8
ntsc=false
gfx_width=1280
gfx_height=720
sound_output=none
kickstart_rom_file=$KICK
hardfile2=rw,DH0:$DEMO,32,1,2,512,0,,uae0
EOF
    T0="$(read_temp 0)"
    M0="$(read_mem_used_mb)"
    /tmp/amiberry_stock -f "$UAE_S" -G >/tmp/ami_stock.log 2>&1 &
    PID=$!
    ALIVE=0
    MAX_M="$M0"
    i=1
    while [ "$i" -le 12 ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            MC="$(read_mem_used_mb)"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
            if [ "$i" -eq 8 ]; then
                "$FBSHOT" "$USB/HybridOS/cmp_stock_5810.bmp" 2>/dev/null && echo "  [OK] Zrzut w 8s: cmp_stock_5810.bmp" | tee -a "$LOG" || true
            fi
        else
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
    echo "  Czas: ${ALIVE}/12s | exit=$RC | RAM ${M0}->${MAX_M} MB | Temp ${T0}->${T1} C" | tee -a "$LOG"
    tail -n 15 /tmp/ami_stock.log >> "$LOG" 2>/dev/null || true
    rm -f /tmp/amiberry_stock
    echo "" | tee -a "$LOG"
fi

echo "=== [8] Wersja i dmesg (tail) ===" >> "$LOG"
HOME=/tmp SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
    --library-path "$A53_MNT/lib64" \
    "$A53_MNT/amiberry-lite-a53" --version >> "$LOG" 2>&1 || true
echo "--- find amiberry internal log ---" >> "$LOG"
for lf in $(find /tmp -maxdepth 4 -iname '*amiberry*.log' -o -iname '*amiberry*.txt' 2>/dev/null); do
    echo "=== $lf ===" >> "$LOG"
    tail -n 30 "$lf" >> "$LOG" 2>/dev/null || true
done
echo "--- dmesg (ostatnie 25 linii) ---" >> "$LOG"
dmesg 2>&1 | tail -n 25 >> "$LOG" || true

sync
echo "GOTOWE! Log: $LOG"
