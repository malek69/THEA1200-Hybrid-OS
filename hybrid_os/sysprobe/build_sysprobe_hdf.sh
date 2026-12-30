#!/bin/sh
# Buduje obraz THEA1200_SysProbe.hdf (100% read-only diagnostyka sprzętu)
# na bazie istniejącego HDF uruchamiającego host-rum-busybox (np. Pandory).
# Użycie: ./build_sysprobe_hdf.sh [sciezka_do_bazowego.hdf] [sciezka_do_bazowego.cfg]

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
OUT_DIR="$REPO_ROOT/releases"
BASE_HDF="${1:-/run/media/malek69/AGS/Activate Pandory Services.hdf}"
BASE_CFG="${2:-/run/media/malek69/AGS/Activate Pandory Services.cfg}"
SYSPROBE_SH="$SCRIPT_DIR/sysprobe.sh"

OUT_HDF="$OUT_DIR/THEA1200_SysProbe.hdf"
OUT_CFG="$OUT_DIR/THEA1200_SysProbe.cfg"
TMP_SH="$(mktemp)"
trap 'rm -f "$TMP_SH"' EXIT

if ! command -v xdftool >/dev/null 2>&1; then
    echo "BLAD: brak narzędzia xdftool (pakiet amitools)." >&2
    exit 1
fi

if [ ! -f "$BASE_HDF" ]; then
    echo "BLAD: nie znaleziono bazowego HDF: $BASE_HDF" >&2
    exit 1
fi

mkdir -p "$OUT_DIR"

# W środowisku THEA1200/host-rum-busybox powłoka to /tmp/busybox sh
{
    echo "#!/tmp/busybox sh"
    echo "export PATH=/bin:/usr/bin:/sbin:/usr/sbin"
    echo "unset LD_LIBRARY_PATH LD_PRELOAD"
    echo "exec >/tmp/thea1200_sysprobe.log 2>&1"
    tail -n +2 "$SYSPROBE_SH"
} > "$TMP_SH"

# Weryfikacja składni
if command -v sh >/dev/null 2>&1; then
    sh -n "$TMP_SH"
fi

# Kopia bazowego HDF i podmiana wyłącznie S/pandory.sh
cp -f "$BASE_HDF" "$OUT_HDF"
xdftool "$OUT_HDF" delete S/pandory.sh
xdftool "$OUT_HDF" write "$TMP_SH" S/pandory.sh

# Konfiguracja Amiberry / Manhattan dla THEA1200
if [ -f "$BASE_CFG" ]; then
    cp -f "$BASE_CFG" "$OUT_CFG"
fi

echo "Gotowe: $OUT_HDF"
xdftool "$OUT_HDF" list
