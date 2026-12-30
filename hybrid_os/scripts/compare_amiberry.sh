#!/bin/sh
# ============================================================================
# compare_amiberry.sh - Automatyczny test 4 wersji Amiberry z pelnym loggerem
# ============================================================================
# Testuje po kolei:
#   1-4) Amiberry-Lite 5.9.7 (64-bit Cortex-A53: NOJIT/JIT x NO_SHIM/FB_SHIM)
#   5)   Amiberry-Lite 5.9.6 z Pandory (32-bit armhf)
#   6)   Duzy Amiberry 8.6.1 (64-bit Cortex-A53, SDL3 + ImGui)
#   7)   Oryginalny Redquark-Amiberry-Lite 5.8.10 (32-bit armhf z backupu THEA1200)
#
# Kazdy test zapisuje:
#   - Pelny log stdout/stderr -> HYBRIDOS/HybridOS/logs/ami_<NAZWA>.log
#   - Wewnetrzny log Amiberry -> HYBRIDOS/HybridOS/logs/ami_<NAZWA>_internal.log
#   - Zrzut ekranu (8s)       -> HYBRIDOS/HybridOS/logs/cmp_<NAZWA>.bmp
#   - Tabele wynikow (CSV+TXT)-> HYBRIDOS/HybridOS/compare_amiberry.log

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
DEMO="$USB/Demos/Aura3D_Battle_AGA_THEA1200.hdf"
KICK="$USB/THEA1200/Kickstarts/kick40068.A1200"
LOG="$USB/HybridOS/compare_amiberry.log"
CSV="$USB/HybridOS/compare_amiberry.csv"
LOGDIR="$USB/HybridOS/logs"
FBSHOT="/tmp/fbshot"
A53_SQXZ="$USB/HybridOS/thea_amiberry_a53.sqxz"
A53_MNT="/tmp/a53root"
A53_LOOP=""

mkdir -p "$LOGDIR"

cleanup() {
    umount "$A53_MNT" 2>/dev/null || true
    [ -n "$A53_LOOP" ] && losetup -d "$A53_LOOP" 2>/dev/null || true
    sync 2>/dev/null || true
}
trap cleanup EXIT INT TERM

[ -f "$USB/HybridOS/fbshot_aarch64" ] && cp -f "$USB/HybridOS/fbshot_aarch64" "$FBSHOT" && chmod 755 "$FBSHOT"

read_temp() {
    v="$(cat "/sys/class/thermal/thermal_zone${1:-0}/temp" 2>/dev/null || echo 0)"
    [ "$v" -gt 1000 ] 2>/dev/null && v=$((v / 1000))
    echo "$v"
}

read_mem_used_mb() {
    awk '/^MemTotal:/ {t=$2} /^MemFree:/ {f=$2} /^Buffers:/ {b=$2} /^Cached:/ {c=$2} END {print int((t-f-b-c)/1024)}' /proc/meminfo 2>/dev/null || echo 0
}

read_swap_used_mb() {
    awk '/^SwapTotal:/ {t=$2} /^SwapFree:/ {f=$2} END {print int((t-f)/1024)}' /proc/meminfo 2>/dev/null || echo 0
}

make_uae() {
    path="$1"
    cache="$2"
    intlog="$3"
    cat > "$path" <<EOF
use_gui=no
write_logfile=yes
logfile=$intlog
cpu_model=68020
cpu_24bit_addressing=false
cpu_speed=max
cachesize=$cache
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

monitor_run() {
    NAME="$1"
    DUR="$2"
    OUTLOG="$3"
    INTLOG="$4"
    SHOT="$5"
    PID="$6"

    T0="$(read_temp 0)"
    M0="$(read_mem_used_mb)"
    SW0="$(read_swap_used_mb)"
    MAX_M="$M0"
    ALIVE=0
    i=1
    while [ "$i" -le "$DUR" ]; do
        sleep 1
        if kill -0 "$PID" 2>/dev/null; then
            ALIVE=$((ALIVE + 1))
            MC="$(read_mem_used_mb)"
            [ "$MC" -gt "$MAX_M" ] && MAX_M="$MC"
            if [ "$i" -eq 8 ] && [ -n "$SHOT" ] && [ -x "$FBSHOT" ]; then
                "$FBSHOT" "$SHOT" 2>/dev/null && echo "  [OK] Zrzut w 8s: $SHOT" | tee -a "$LOG" || true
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
    SW1="$(read_swap_used_mb)"

    # Kopiuj logi do USB/HybridOS/logs/
    [ -f "$OUTLOG" ] && cp -f "$OUTLOG" "$LOGDIR/ami_${NAME}.log" 2>/dev/null || true
    [ -f "$INTLOG" ] && cp -f "$INTLOG" "$LOGDIR/ami_${NAME}_internal.log" 2>/dev/null || true

    echo "  Czas: ${ALIVE}/${DUR}s | exit=$RC | RAM ${M0}->${MAX_M} MB | Swap ${SW0}->${SW1} MB | Temp ${T0}->${T1} C" | tee -a "$LOG"
    echo "$NAME,$ALIVE,$DUR,$RC,$M0,$MAX_M,$SW0,$SW1,$T0,$T1" >> "$CSV"
    if [ -f "$OUTLOG" ] && [ -s "$OUTLOG" ]; then
        echo "  --- tail stdout/stderr ---" >> "$LOG"
        tail -n 12 "$OUTLOG" >> "$LOG" 2>/dev/null || true
    fi
    if [ -f "$INTLOG" ] && [ -s "$INTLOG" ]; then
        echo "  --- tail internal log ---" >> "$LOG"
        tail -n 12 "$INTLOG" >> "$LOG" 2>/dev/null || true
    fi
    echo "" | tee -a "$LOG"
}

run_a53_597() {
    NAME="$1"
    CACHE="$2"
    USE_PRELOAD="$3"
    SHOT="$4"
    echo "=== TEST: $NAME (5.9.7 64-bit, cache=$CACHE, preload=$USE_PRELOAD) ===" | tee -a "$LOG"
    UAE="/tmp/thea_${NAME}.uae"
    OUTLOG="/tmp/ami_${NAME}.log"
    INTLOG="/tmp/ami_${NAME}_internal.log"
    rm -f "$OUTLOG" "$INTLOG"
    make_uae "$UAE" "$CACHE" "$INTLOG"
    mkdir -p /tmp/amiberry/conf /tmp/amiberry/logs
    echo "write_logfile=yes" > /tmp/amiberry/conf/amiberry.conf

    if [ "$USE_PRELOAD" = "1" ]; then
        HOME=/tmp XDG_CONFIG_HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy \
        "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
            --library-path "$A53_MNT/lib64" \
            --preload "$A53_MNT/lib64/libthea_fb_present.so" \
            "$A53_MNT/amiberry-lite-a53" -f "$UAE" -G >"$OUTLOG" 2>&1 &
    else
        HOME=/tmp XDG_CONFIG_HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy \
        "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
            --library-path "$A53_MNT/lib64" \
            "$A53_MNT/amiberry-lite-a53" -f "$UAE" -G >"$OUTLOG" 2>&1 &
    fi
    monitor_run "$NAME" 10 "$OUTLOG" "$INTLOG" "$SHOT" "$!"
}

{
    echo "================================================================"
    echo "THEA1200 Hybrid OS - Automatyczny benchmark 4 wersji Amiberry"
    echo "Data: $(date 2>/dev/null || echo brak)"
    echo "CPU freq: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq 2>/dev/null || echo 0) kHz"
    echo "RAM/Swap: $(grep -E '^(MemTotal|MemFree|SwapTotal|SwapFree):' /proc/meminfo 2>/dev/null | tr '\n' ' ')"
    echo "================================================================"
} > "$LOG"
echo "test,alive_s,max_s,exit_code,ram_start_mb,ram_peak_mb,swap_start_mb,swap_end_mb,temp_start_c,temp_end_c" > "$CSV"

# 4. Amiberry-Lite 5.9.7 (64-bit Cortex-A53, naprawiony SDL_Init + FB shim)
if [ -f "$A53_SQXZ" ]; then
    mkdir -p "$A53_MNT"
    A53_LOOP="$(losetup -f)"
    losetup -r "$A53_LOOP" "$A53_SQXZ"
    mount -t squashfs -o ro "$A53_LOOP" "$A53_MNT"
    run_a53_597 "4_597_JIT_FB_SHIM" 8192 1 "$LOGDIR/cmp_597_jit.bmp"
    if [ "${FULL_MATRIX:-0}" = "1" ]; then
        run_a53_597 "1_597_NOJIT_NOPRELOAD" 0 0 ""
        run_a53_597 "2_597_NOJIT_FB_SHIM"   0 1 "$LOGDIR/cmp_597_nojit.bmp"
        run_a53_597 "3_597_JIT_NOPRELOAD"   8192 0 ""
    fi
fi

# 5. Amiberry-Lite 5.9.6 z Pandory (tylko przy FULL_MATRIX=1)
if [ "${FULL_MATRIX:-0}" = "1" ]; then
    PAPP="$USB/Pandory/.Apps/Amiberry/Amiberry.app"
    if [ -f "$PAPP" ]; then
        echo "=== TEST: 5_PANDORY_ARMHF_5.9.6 ===" | tee -a "$LOG"
        PMNT="/tmp/p_ami"
        mkdir -p "$PMNT"
        PLOOP="$(losetup -f)"
        losetup -r "$PLOOP" "$PAPP"
        mount -t squashfs -o ro "$PLOOP" "$PMNT"
        UAE="/tmp/thea_pandory.uae"
        OUTLOG="/tmp/ami_5_pandory.log"
        INTLOG="/tmp/ami_5_pandory_internal.log"
        rm -f "$OUTLOG" "$INTLOG"
        make_uae "$UAE" 8192 "$INTLOG"
        LD_LIBRARY_PATH="$PMNT/lib:$PMNT/usr/lib:/usr/lib:/lib" \
            "$PMNT/bin/amiberry-lite" -f "$UAE" -G >"$OUTLOG" 2>&1 &
        monitor_run "5_PANDORY_ARMHF_5.9.6" 12 "$OUTLOG" "$INTLOG" "$LOGDIR/cmp_pandory_596.bmp" "$!"
        umount "$PMNT" 2>/dev/null || true
        losetup -d "$PLOOP" 2>/dev/null || true
    fi
fi

# 6. Duzy Amiberry 8.6.1 (64-bit Cortex-A53, SDL3 + ImGui)
A8_SQXZ="$USB/HybridOS/thea_amiberry8_a53.sqxz"
if [ -f "$A8_SQXZ" ]; then
    echo "=== TEST: 6_AMIBERRY_8.6.1_A53_SDL3 ===" | tee -a "$LOG"
    A8_MNT="/tmp/a8root_cmp"
    mkdir -p "$A8_MNT"
    A8_LOOP="$(losetup -f)"
    losetup -r "$A8_LOOP" "$A8_SQXZ"
    mount -t squashfs -o ro "$A8_LOOP" "$A8_MNT"
    UAE="/tmp/thea_a8.uae"
    OUTLOG="/tmp/ami_6_a8.log"
    INTLOG="/tmp/ami_6_a8_internal.log"
    rm -f "$OUTLOG" "$INTLOG"
    make_uae "$UAE" 8192 "$INTLOG"
    HOME=/tmp XDG_RUNTIME_DIR=/tmp XDG_CONFIG_HOME=/tmp \
        SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy \
        "$A8_MNT/lib64/ld-linux-aarch64.so.1" \
        --library-path "$A8_MNT/lib64" \
        --preload "$A8_MNT/lib64/libthea_sdl3_fb.so" \
        "$A8_MNT/bin/amiberry" -f "$UAE" -G >"$OUTLOG" 2>&1 &
    monitor_run "6_AMIBERRY_8.6.1_A53_SDL3" 25 "$OUTLOG" "$INTLOG" "$LOGDIR/cmp_amiberry_861.bmp" "$!"
    umount "$A8_MNT" 2>/dev/null || true
    losetup -d "$A8_LOOP" 2>/dev/null || true
fi

# 7. Oryginalny Redquark-Amiberry-Lite 5.8.10 z backupu THEA1200 (read-only)
ORIG_AMI="$(ls "$USB"/HybridOS/dump_*/carousel/usr__bin__amiberry 2>/dev/null | head -n 1 || true)"
if [ -n "$ORIG_AMI" ] && [ -f "$ORIG_AMI" ]; then
    echo "=== TEST: 7_STOCK_THEA1200_5.8.10 ===" | tee -a "$LOG"
    cp -f "$ORIG_AMI" /tmp/amiberry_stock && chmod 755 /tmp/amiberry_stock
    UAE="/tmp/thea_stock.uae"
    OUTLOG="/tmp/ami_7_stock.log"
    INTLOG="/tmp/ami_7_stock_internal.log"
    rm -f "$OUTLOG" "$INTLOG"
    make_uae "$UAE" 8192 "$INTLOG"
    RB="/tmp/real_rootfs_cmp"
    RB_MNT=0
    if [ -b /dev/nandb ]; then
        mkdir -p "$RB"
        mount -t ext4 -o ro /dev/nandb "$RB" 2>/dev/null && RB_MNT=1 || true
    fi
    if [ "$RB_MNT" = "1" ] && [ -x "$RB/lib/ld-linux-armhf.so.3" ]; then
        "$RB/lib/ld-linux-armhf.so.3" \
            --library-path "$RB/usr/lib:$RB/lib" \
            /tmp/amiberry_stock -f "$UAE" -G >"$OUTLOG" 2>&1 &
    else
        /tmp/amiberry_stock -f "$UAE" -G >"$OUTLOG" 2>&1 &
    fi
    monitor_run "7_STOCK_THEA1200_5.8.10" 12 "$OUTLOG" "$INTLOG" "$LOGDIR/cmp_stock_5810.bmp" "$!"
    [ "$RB_MNT" = "1" ] && umount "$RB" 2>/dev/null || true
    rm -f /tmp/amiberry_stock
fi

echo "=== PODSUMOWANIE CSV ($CSV) ===" | tee -a "$LOG"
cat "$CSV" | tee -a "$LOG"
echo "--- dmesg (ostatnie 20 linii) ---" >> "$LOG"
dmesg 2>&1 | tail -n 20 >> "$LOG" || true

sync
echo "GOTOWE! Log: $LOG | CSV: $CSV | Pelne logi i zrzuty: $LOGDIR"
