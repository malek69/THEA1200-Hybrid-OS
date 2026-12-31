#!/bin/sh
# ============================================================================
# smart_amiga_launch.sh - Ujednolicony launcher .hdf/.adf/.lha (Mali-T720)
# ============================================================================
# Domyslnie uruchamia zwycieski silnik ze sprzetowym GPU Mali-T720:
#   Redquark-Amiberry-Lite 5.8.10 (32-bit armhf z /dev/nandb ro -> 17 FPS Aura3D!)
#
# Obslugiwane formaty:
#   - .hdf : automatycznie wykrywa RDSK (RDB -> 0,0,0,512 vs 32,1,2,512)
#   - .adf : automatycznie dobiera Kickstart (A500/A1200) i floppy0=
#   - .lha : WHDLoad przez whdboot/ + whdload_db.xml
#
# Opcjonalne zmienne:
#   THEA_TURBO=1  -> ustawia 1800 MHz na czas gry (powrot do 1488 MHz po wyjsciu)

set -u

TARGET="${1:-}"
[ -n "$TARGET" ] && [ -f "$TARGET" ] || { echo "Uzycie: smart_amiga_launch.sh <plik.hdf|.adf|.lha>"; exit 1; }

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
KICK_A1200="$USB/THEA1200/Kickstarts/kick40068.A1200"
KICK_A500="$USB/THEA1200/Kickstarts/kick34005.A500"
[ -f "$KICK_A500" ] || KICK_A500="$KICK_A1200"
UAE="/tmp/thea_smart_launch.uae"
RB="/tmp/real_rootfs_run"
RB_MNT=0
STOCK_BIN="/tmp/amiberry_mali"

cleanup() {
    rm -f "$STOCK_BIN"
    if [ "$RB_MNT" = "1" ]; then
        umount "$RB" 2>/dev/null || true
    fi
    if [ "${THEA_TURBO:-0}" = "1" ]; then
        for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do
            [ -w "$c/scaling_max_freq" ] && echo 1488000 > "$c/scaling_max_freq" 2>/dev/null || true
            [ -w "$c/scaling_min_freq" ] && echo 1488000 > "$c/scaling_min_freq" 2>/dev/null || true
        done
    fi
}
trap cleanup EXIT INT TERM

# Turbo 1800 MHz (jesli wlaczone THEA_TURBO=1)
if [ "${THEA_TURBO:-0}" = "1" ]; then
    for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do
        [ -w "$c/scaling_governor" ] && echo performance > "$c/scaling_governor" 2>/dev/null || true
        [ -w "$c/scaling_max_freq" ] && echo 1800000 > "$c/scaling_max_freq" 2>/dev/null || true
        [ -w "$c/scaling_min_freq" ] && echo 1800000 > "$c/scaling_min_freq" 2>/dev/null || true
    done
fi

# Wykrywanie formatu
EXT="$(printf '%s' "$TARGET" | awk -F. '{print tolower($NF)}')"
KICK="$KICK_A1200"
DRIVE_LINE=""
USE_SIDECAR=0
CPU_MODEL="68020"
CHIPSET="aga"
Z3MEM="32"

case "$EXT" in
    hdf)
        SIDECAR_CFG="${TARGET%.*}.cfg"
        if [ -f "$SIDECAR_CFG" ] && grep -qE '^(hardfile2|filesystem2)=' "$SIDECAR_CFG" 2>/dev/null; then
            echo "[INFO] Wykryto sasiadujacy plik konfiguracyjny: $SIDECAR_CFG"
            sed "s|/tmp/mnt/usb0|$USB|g" "$SIDECAR_CFG" > "$UAE"
            # Zapewnij poprawna obsluge wyjscia i profil GPU jesli nie ma ich w .cfg
            grep -q '^amiberry.joyport_allow_quit=' "$UAE" || echo 'amiberry.joyport_allow_quit=true' >> "$UAE"
            USE_SIDECAR=1
        else
            MAGIC="$(dd if="$TARGET" bs=4 count=1 2>/dev/null || true)"
            if [ "$MAGIC" = "RDSK" ]; then
                echo "[INFO] Wykryto dysk RDB (RDSK) -> geometria 0,0,0,512"
                DRIVE_LINE="hardfile2=rw,DH0:$TARGET,0,0,0,512,0,,uae0"
            else
                echo "[INFO] Wykryto zwykly obraz partycji HDF -> geometria 32,1,2,512"
                DRIVE_LINE="hardfile2=rw,DH0:$TARGET,32,1,2,512,0,,uae0"
            fi
        fi
        ;;
    cfg|uae)
        echo "[INFO] Wykryto plik konfiguracyjny pakietu -> $TARGET"
        sed "s|/tmp/mnt/usb0|$USB|g" "$TARGET" > "$UAE"
        grep -q '^amiberry.joyport_allow_quit=' "$UAE" || echo 'amiberry.joyport_allow_quit=true' >> "$UAE"
        USE_SIDECAR=1
        ;;
    adf)
        case "$(basename "$TARGET")" in
            *AGA*|*A1200*|*aga*|*a1200*)
                KICK="$KICK_A1200"; CPU_MODEL="68020"; CHIPSET="aga"; Z3MEM="0" ;;
            *)
                KICK="$KICK_A500"; CPU_MODEL="68000"; CHIPSET="ecs_agnus"; Z3MEM="0" ;;
        esac
        echo "[INFO] Wykryto dyskietke ADF ($CHIPSET, $CPU_MODEL)"
        DRIVE_LINE="floppy0=$TARGET"
        ;;
    lha)
        echo "[INFO] Wykryto WHDLoad LHA -> uruchamiam przez amiberry -autoload"
        ;;
    *)
        echo "Nieobslugiwany format: .$EXT"
        exit 1
        ;;
esac

# Generuj optymalny plik .uae (profil Mali-T720) jesli nie uzywamy gotowego .cfg pakietu
if [ "$USE_SIDECAR" != "1" ]; then
cat > "$UAE" <<EOF
use_gui=no
amiberry.joyport_allow_quit=true
amiberry.ignore_gui=no
amiberry.force_jit=true
amiberry.gfx_auto_crop=true
cpu_model=$CPU_MODEL
cpu_24bit_addressing=false
cpu_speed=max
cachesize=16384
chipset=$CHIPSET
chipmem_size=4
fastmem_size=8
z3mem_size=$Z3MEM
blitter_cycle_exact=false
immediate_blits=true
waiting_blits=disabled
fast_copper=true
ntsc=false
gfx_linemode=none
sound_output=normal
sound_max_buff=8192
joyport0mode=mousenowheel
joyportname0=MOUSE0
joyport1mode=cd32joy
joyportname1=JOY0
joyport1_amiberry_custom_none_dpup=Joy2 Up
joyport1_amiberry_custom_none_dpdown=Joy2 Down
joyport1_amiberry_custom_none_dpleft=Joy2 Left
joyport1_amiberry_custom_none_dpright=Joy2 Right
joyport1_amiberry_custom_none_a=Joy2 CD32 Red
joyport1_amiberry_custom_none_b=Joy2 CD32 Blue
joyport1_amiberry_custom_none_x=Joy2 CD32 Green
joyport1_amiberry_custom_none_y=Joy2 CD32 Yellow
joyport1_amiberry_custom_none_leftshoulder=Joy2 CD32 RWD
joyport1_amiberry_custom_none_rightshoulder=Joy2 CD32 FFW
joyport1_amiberry_custom_none_guide=Joy2 CD32 Play
kickstart_rom_file=$KICK
$DRIVE_LINE
EOF
fi

# Zamontuj /dev/nandb (TYLKO ODCZYT) i uruchom Stock 5.8.10 ze sprzetowym GPU Mali-T720
if [ -b /dev/nandb ]; then
    mkdir -p "$RB"
    if mount -t ext4 -o ro /dev/nandb "$RB" 2>/dev/null; then
        RB_MNT=1
    fi
fi

ORIG_BIN=""
if [ "$RB_MNT" = "1" ] && [ -f "$RB/usr/bin/amiberry" ]; then
    ORIG_BIN="$RB/usr/bin/amiberry"
else
    ORIG_BIN="$(ls "$USB"/HybridOS/dump_*/carousel/usr__bin__amiberry 2>/dev/null | head -n 1 || true)"
fi

if [ -n "$ORIG_BIN" ] && [ -f "$ORIG_BIN" ] && [ "$RB_MNT" = "1" ] && [ -x "$RB/lib/ld-linux-armhf.so.3" ]; then
    cp -f "$ORIG_BIN" "$STOCK_BIN" && chmod 755 "$STOCK_BIN"
    # Zwolnij nieuzywany page cache przed gra (brak swapa w 3.10.65)
    sync 2>/dev/null || true
    echo 3 > /proc/sys/vm/drop_caches 2>/dev/null || true
    GCDB="$USB/gamecontrollerdb.txt"
    [ -f "$GCDB" ] || GCDB="$RB/usr/share/manhattan/data/gamecontrollerdb.txt"
    [ -f "$GCDB" ] || GCDB=""
    echo "[OK] Start: Redquark-Amiberry-Lite 5.8.10 (Mali-T720 GPU, nice -10) -> $TARGET"
    if [ "$EXT" = "lha" ]; then
        HOME=/tmp EXTERNAL_FILES_DIR="$RB/usr/share/amiberry" \
        SDL_GAMECONTROLLERCONFIG_FILE="$GCDB" \
        exec nice -n -10 "$RB/lib/ld-linux-armhf.so.3" --library-path "$RB/usr/lib:$RB/lib" \
            "$STOCK_BIN" -autoload "$TARGET" -bind-joysticks -G
    else
        HOME=/tmp EXTERNAL_FILES_DIR="$RB/usr/share/amiberry" \
        SDL_GAMECONTROLLERCONFIG_FILE="$GCDB" \
        exec nice -n -10 "$RB/lib/ld-linux-armhf.so.3" --library-path "$RB/usr/lib:$RB/lib" \
            "$STOCK_BIN" -f "$UAE" -bind-joysticks -G
    fi
else
    echo "[BLAD] Brak dostepu do /dev/nandb (Redquark-Amiberry-Lite 5.8.10 + Mali-T720)"
    exit 1
fi
