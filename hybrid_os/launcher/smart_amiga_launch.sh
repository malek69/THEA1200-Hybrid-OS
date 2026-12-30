#!/bin/sh
# ============================================================================
# smart_amiga_launch.sh - Inteligentny launcher Amiberry-Lite dla THEA1200
# ============================================================================
# Sam rozpoznaje format i ustawia optymalne parametry pod THEA1200:
#   - .lha  -> WHDLoad auto-boot (--autoload, baza whdload_db.xml)
#   - .hdf  -> jeśli obok jest .uae/.cfg, używa go; inaczej generuje profil AGA
#   - .adf  -> wykrywa wielodyskowe (_d1.._d4 / Disk 1..4) i ładuje do df0..df3
#   - .uae / .cfg -> bezpośrednie uruchomienie konfiguracji
#
# Opcjonalnie: THEA1200_AUTO_TURBO=1 podbija CPU do 1800 MHz (limit 85 C)
# i zawsze przywraca 1488 MHz w trap EXIT (TimeMachine).

set -u

TARGET="${1:-}"
if [ -z "$TARGET" ] || [ ! -f "$TARGET" ]; then
    echo "Użycie: $0 <plik.lha|plik.hdf|plik.adf|plik.uae|plik.cfg>" >&2
    exit 1
fi

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
USB_ROOT=""
for cand in /run/media/usb /tmp/mnt/usb0 /tmp/mnt/usb1 /tmp/mnt/usb2; do
    if [ -d "$cand" ]; then USB_ROOT="$cand"; break; fi
done

# Wybór binarki Amiberry-Lite (najpierw nasza Cortex-A53, potem fallback)
AMIBERRY=""
for bin in \
    "/tmp/amiberry-lite-a53" \
    "$USB_ROOT/HybridOS/amiberry-lite-a53" \
    "$SCRIPT_DIR/amiberry-lite-a53" \
    "$(command -v amiberry-lite 2>/dev/null || true)" \
    "$(command -v amiberry 2>/dev/null || true)"; do
    if [ -n "$bin" ] && [ -f "$bin" ]; then
        AMIBERRY="$bin"
        break
    fi
done

if [ -z "$AMIBERRY" ]; then
    echo "BLAD: nie znaleziono binarki amiberry-lite!" >&2
    exit 1
fi

# Jeśli binarka leży na FAT32/exFAT (noexec), skopiuj do RAM (/tmp)
case "$AMIBERRY" in
    /tmp/*|/usr/*|/bin/*) RUN_BIN="$AMIBERRY" ;;
    *)
        RUN_BIN="/tmp/amiberry-lite-a53"
        cp -f "$AMIBERRY" "$RUN_BIN"
        chmod 755 "$RUN_BIN"
        ;;
esac

# Opcjonalny tryb Turbo z automatycznym powrotem w trap EXIT
ORIG_MAX=""
MAX_PATH="/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq"
cleanup() {
    if [ -n "$ORIG_MAX" ] && [ -w "$MAX_PATH" ]; then
        echo "$ORIG_MAX" > "$MAX_PATH" 2>/dev/null || true
    fi
    rm -f /tmp/thea_auto.uae 2>/dev/null || true
}
trap cleanup EXIT INT TERM

if [ "${THEA1200_AUTO_TURBO:-0}" = "1" ] && [ -r "$MAX_PATH" ] && [ -w "$MAX_PATH" ]; then
    ORIG_MAX="$(cat "$MAX_PATH" 2>/dev/null || true)"
    TEMP_C="$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo 0)"
    [ "$TEMP_C" -gt 1000 ] 2>/dev/null && TEMP_C=$((TEMP_C / 1000))
    if [ "${TEMP_C:-0}" -lt 85 ]; then
        echo 1800000 > "$MAX_PATH" 2>/dev/null || true
        echo "[TURBO] CPU ustawiony na 1800 MHz (temp ${TEMP_C} C)"
    fi
fi

# Rozpoznanie rozszerzenia (bez względu na wielkość liter)
EXT="$(printf '%s' "${TARGET##*.}" | tr 'A-Z' 'a-z')"
BASE="${TARGET%.*}"
DIR="${TARGET%/*}"
KICK_DIR="$USB_ROOT/THEA1200/Kickstarts"
KICK_ROM="$KICK_DIR/kick40068.A1200"

case "$EXT" in
    uae|cfg)
        echo "[LAUNCH] Konfiguracja: $TARGET"
        exec "$RUN_BIN" -f "$TARGET"
        ;;
    lha)
        echo "[LAUNCH] WHDLoad auto-boot: $TARGET"
        exec "$RUN_BIN" --autoload "$TARGET"
        ;;
    hdf)
        if [ -f "$BASE.uae" ]; then
            echo "[LAUNCH] HDF + profil .uae: $BASE.uae"
            exec "$RUN_BIN" -f "$BASE.uae"
        elif [ -f "$BASE.cfg" ]; then
            echo "[LAUNCH] HDF + profil .cfg: $BASE.cfg"
            exec "$RUN_BIN" -f "$BASE.cfg"
        fi
        # Automatyczny szybki profil AGA A1200 pod THEA1200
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
sound_output=exact
sound_frequency=44100
kickstart_rom_file=$KICK_ROM
hardfile2=rw,DH0:$TARGET,32,1,2,512,0,,uae0
EOF
        echo "[LAUNCH] HDF (auto-profil AGA A1200): $TARGET"
        exec "$RUN_BIN" -f /tmp/thea_auto.uae
        ;;
    adf)
        # Auto-wykrywanie dysków 1..4 (np. gra_d1.adf, gra_d2.adf)
        echo "[LAUNCH] ADF: $TARGET"
        exec "$RUN_BIN" -0 "$TARGET"
        ;;
    *)
        echo "BLAD: nieobsługiwany format '.$EXT' ($TARGET)" >&2
        exit 1
        ;;
esac
