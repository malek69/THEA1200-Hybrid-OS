#!/bin/sh
# ============================================================================
# smart_amiga_launch.sh - 64-bitowy launcher Amiberry-Lite 5.9.7 dla THEA1200
# ============================================================================
# Montuje HybridOS/thea_amiberry_a53.sqxz (read-only) i odpala z obrazem
# na /dev/fb0 przez 64-bitowy shim libthea_fb_present.so (zero armhf!).

set -u

TARGET="${1:-}"
if [ -z "$TARGET" ] || [ ! -f "$TARGET" ]; then
    echo "Użycie: $0 <plik.lha|plik.hdf|plik.adf|plik.uae|plik.cfg>" >&2
    exit 1
fi

USB_ROOT=""
for cand in /run/media/usb /tmp/mnt/usb0 /tmp/mnt/usb1 /tmp/mnt/usb2; do
    if [ -d "$cand/HybridOS" ]; then USB_ROOT="$cand"; break; fi
done
[ -n "$USB_ROOT" ] || { echo "BLAD: brak USB z HybridOS/" >&2; exit 1; }

A53_SQXZ="$USB_ROOT/HybridOS/thea_amiberry_a53.sqxz"
A53_MNT="/tmp/a53root"
A53_LOOP=""
ORIG_MAX=""
MAX_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq"

cleanup() {
    if [ -n "$ORIG_MAX" ] && [ -w "$MAX_PATH" ]; then
        echo "$ORIG_MAX" > "$MAX_PATH" 2>/dev/null || true
    fi
    umount "$A53_MNT" 2>/dev/null || true
    [ -n "$A53_LOOP" ] && losetup -d "$A53_LOOP" 2>/dev/null || true
    rm -f /tmp/thea_auto.uae 2>/dev/null || true
}
trap cleanup EXIT INT TERM

[ -f "$A53_SQXZ" ] || { echo "BLAD: brak $A53_SQXZ" >&2; exit 1; }

mkdir -p "$A53_MNT"
A53_LOOP="$(losetup -f)"
losetup -r "$A53_LOOP" "$A53_SQXZ"
mount -t squashfs -o ro "$A53_LOOP" "$A53_MNT"

# Opcjonalny tryb Turbo z automatycznym powrotem w trap EXIT
if [ "${THEA1200_AUTO_TURBO:-0}" = "1" ] && [ -r "$MAX_PATH" ] && [ -w "$MAX_PATH" ]; then
    ORIG_MAX="$(cat "$MAX_PATH" 2>/dev/null || true)"
    TEMP_C="$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo 0)"
    [ "$TEMP_C" -gt 1000 ] 2>/dev/null && TEMP_C=$((TEMP_C / 1000))
    if [ "${TEMP_C:-0}" -lt 85 ]; then
        echo 1800000 > "$MAX_PATH" 2>/dev/null || true
    fi
fi

run_a53() {
    HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=alsa \
    "$A53_MNT/lib64/ld-linux-aarch64.so.1" \
        --library-path "$A53_MNT/lib64" \
        --preload "$A53_MNT/lib64/libthea_fb_present.so" \
        "$A53_MNT/amiberry-lite-a53" "$@"
}

EXT="$(printf '%s' "${TARGET##*.}" | tr 'A-Z' 'a-z')"
BASE="${TARGET%.*}"
KICK_ROM="$USB_ROOT/THEA1200/Kickstarts/kick40068.A1200"

case "$EXT" in
    uae|cfg) run_a53 -f "$TARGET" ;;
    lha)     run_a53 --autoload "$TARGET" ;;
    adf)     run_a53 -0 "$TARGET" ;;
    hdf)
        if [ -f "$BASE.uae" ]; then
            run_a53 -f "$BASE.uae"
        elif [ -f "$BASE.cfg" ]; then
            run_a53 -f "$BASE.cfg"
        else
            cat > /tmp/thea_auto.uae <<EOF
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
gfx_fullscreen_amiga=true
kickstart_rom_file=$KICK_ROM
hardfile2=rw,DH0:$TARGET,32,1,2,512,0,,uae0
EOF
            run_a53 -f /tmp/thea_auto.uae
        fi
        ;;
    *)
        echo "BLAD: nieobsługiwany format '.$EXT'" >&2
        exit 1
        ;;
esac
