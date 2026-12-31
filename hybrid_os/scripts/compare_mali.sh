#!/bin/sh
# ============================================================================
# compare_mali.sh - Bezposredni test GPU Mali-T720: Stock 5.8.10 vs Nasz 5.9.7
# ============================================================================
# Porownuje na Aura3D_Battle_AGA_THEA1200.hdf (RDB 0,0,0,512):
#   1) Stock Redquark 5.8.10 (1488 MHz, Mali-T720)
#   2) Nasz Amiberry-Lite 5.9.7 armhf NEON (1488 MHz, Mali-T720)
#   3) Nasz Amiberry-Lite 5.9.7 armhf NEON (TURBO 1800 MHz, Mali-T720)

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
DEMO="$USB/Demos/Aura3D_Battle_AGA_THEA1200.hdf"
KICK="$USB/THEA1200/Kickstarts/kick40068.A1200"
LOG="$USB/HybridOS/compare_mali.log"
CSV="$USB/HybridOS/compare_mali.csv"
LOGDIR="$USB/HybridOS/logs"
FBSHOT="/tmp/fbshot"
RB="/tmp/real_rootfs_mali"
RB_MNT=0
CPUFREQ="/sys/devices/system/cpu/cpu0/cpufreq"

mkdir -p "$LOGDIR"
[ -f "$USB/HybridOS/fbshot_aarch64" ] && cp -f "$USB/HybridOS/fbshot_aarch64" "$FBSHOT" && chmod 755 "$FBSHOT"

set_freq() {
    f="$1"
    for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do
        [ -d "$c" ] || continue
        echo performance > "$c/scaling_governor" 2>/dev/null || true
        echo "$f" > "$c/scaling_max_freq" 2>/dev/null || true
        echo "$f" > "$c/scaling_min_freq" 2>/dev/null || true
    done
    sleep 1
}

cleanup() {
    set_freq 1488000
    [ "$RB_MNT" = "1" ] && umount "$RB" 2>/dev/null || true
    rm -f /tmp/ami_mali_bin /tmp/ami_stock_bin
    sync 2>/dev/null || true
}
trap cleanup EXIT INT TERM

read_temp() {
    v="$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo 0)"
    [ "$v" -gt 1000 ] 2>/dev/null && v=$((v / 1000))
    echo "$v"
}
read_mem() {
    awk '/^MemTotal:/ {t=$2} /^MemFree:/ {f=$2} /^Buffers:/ {b=$2} /^Cached:/ {c=$2} END {print int((t-f-b-c)/1024)}' /proc/meminfo 2>/dev/null || echo 0
}

make_uae() {
    cat > "$1" <<EOF
use_gui=no
cpu_model=68020
cpu_24bit_addressing=false
cpu_speed=max
cachesize=16384
chipset=aga
chipmem_size=4
fastmem_size=8
z3mem_size=32
blitter_cycle_exact=false
immediate_blits=true
waiting_blits=disabled
fast_copper=true
ntsc=false
gfx_width=720
gfx_height=568
gfx_linemode=double
sound_output=none
kickstart_rom_file=$KICK
hardfile2=rw,DH0:$DEMO,0,0,0,512,0,,uae0
EOF
}

if [ -b /dev/nandb ]; then
    mkdir -p "$RB"
    mount -t ext4 -o ro /dev/nandb "$RB" 2>/dev/null && RB_MNT=1 || true
fi
[ "$RB_MNT" = "1" ] && [ -x "$RB/lib/ld-linux-armhf.so.3" ] || { echo "BLAD: brak /dev/nandb" > "$LOG"; exit 1; }

run_mali() {
    NAME="$1"
    BIN="$2"
    FREQ="$3"
    SHOT="$LOGDIR/cmp_${NAME}.bmp"
    OUTLOG="$LOGDIR/ami_${NAME}.log"
    UAE="/tmp/uae_${NAME}.uae"
    make_uae "$UAE"
    set_freq "$FREQ"
    sync 2>/dev/null || true
    echo 3 > /proc/sys/vm/drop_caches 2>/dev/null || true

    echo "=== TEST: $NAME (${FREQ} kHz) ===" | tee -a "$LOG"
    T0="$(read_temp)"
    M0="$(read_mem)"
    MAX_M="$M0"
    HOME=/tmp nice -n -10 \
        "$RB/lib/ld-linux-armhf.so.3" --library-path "$RB/usr/lib:$RB/lib" \
        ${PRELOAD_FLAG:-} \
        "$BIN" -f "$UAE" -G >"$OUTLOG" 2>&1 &
    PID=$!
    ALIVE=0
    i=1
    while [ "$i" -le 15 ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            MC="$(read_mem)"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
            if [ "$i" -eq 12 ] && [ -x "$FBSHOT" ]; then
                "$FBSHOT" "$SHOT" 2>/dev/null && echo "  [OK] Zrzut w 12s: $SHOT" | tee -a "$LOG" || true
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
    T1="$(read_temp)"
    echo "  Czas: ${ALIVE}/15s | exit=$RC | RAM ${M0}->${MAX_M} MB | Temp ${T0}->${T1} C" | tee -a "$LOG"
    echo "$NAME,$FREQ,$ALIVE,15,$RC,$M0,$MAX_M,$T0,$T1" >> "$CSV"
}

echo "=== THEA1200 Mali-T720 Head-to-Head ($(date 2>/dev/null || echo brak)) ===" > "$LOG"
echo "test,freq_khz,alive_s,max_s,exit_code,ram_start_mb,ram_peak_mb,temp_start_c,temp_end_c" > "$CSV"

# 1. Stock 5.8.10 (1488 MHz) i TURBO (1800 MHz)
PRELOAD_FLAG=""
cp -f "$RB/usr/bin/amiberry" /tmp/ami_stock_bin && chmod 755 /tmp/ami_stock_bin
run_mali "STOCK_5810_1488" /tmp/ami_stock_bin 1488000
if grep -q 1800000 "$CPUFREQ/scaling_available_frequencies" 2>/dev/null; then
    run_mali "STOCK_5810_TURBO_1800" /tmp/ami_stock_bin 1800000
fi

# 2. Nasz Amiberry-Lite 5.9.7 armhf NEON + wymuszony preload libmalifb.so.1.1
if [ -f "$USB/HybridOS/amiberry_lite_mali_armhf" ]; then
    PRELOAD_FLAG="--preload $RB/usr/lib/libmalifb.so.1.1"
    cp -f "$USB/HybridOS/amiberry_lite_mali_armhf" /tmp/ami_mali_bin && chmod 755 /tmp/ami_mali_bin
    run_mali "NEW_597_MALI_1488" /tmp/ami_mali_bin 1488000
    if grep -q 1800000 "$CPUFREQ/scaling_available_frequencies" 2>/dev/null; then
        run_mali "NEW_597_MALI_TURBO_1800" /tmp/ami_mali_bin 1800000
    fi
fi

echo "=== GOTOWE! CSV: $CSV ===" | tee -a "$LOG"
sync
