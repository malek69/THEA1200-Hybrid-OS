#!/bin/sh
# ============================================================================
# build_standalone_hdf.sh - Buduje 100% SAMODZIELNY THEA1200_Hybrid_OS.hdf
# ============================================================================
# ZERO Pandory! Nie wymaga Pandory/.fs/pandory.sqxz.
# Kopiuje statyczny thea_fb_launcher_aarch64 do RAM (/tmp) i uruchamia go
# bezpośrednio na /dev/fb0 (1280x720@32bpp).
# 100% TimeMachine: zero zapisów na eMMC, exit 1 dla czystego powrotu do menu.

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
OUT_DIR="$REPO_ROOT/releases"
BASE_HDF="${1:-$OUT_DIR/THEA1200_Hybrid_OS.hdf}"
OUT_HDF="$OUT_DIR/THEA1200_Hybrid_OS_STANDALONE.hdf"
TMP_SH="$(mktemp)"
trap 'rm -f "$TMP_SH"' EXIT

if ! command -v xdftool >/dev/null 2>&1; then
    echo "BLAD: brak narzędzia xdftool." >&2
    exit 1
fi
if [ ! -f "$BASE_HDF" ]; then
    echo "BLAD: brak bazowego HDF: $BASE_HDF" >&2
    exit 1
fi

cat > "$TMP_SH" <<'EOF'
#!/tmp/busybox sh
# THEA1200 Hybrid OS - Bezpośredni start graficznego Workbench (TimeMachine)
export PATH=/bin:/usr/bin:/sbin:/usr/sbin
unset LD_LIBRARY_PATH LD_PRELOAD
bb=/tmp/busybox

slot=""
for candidate in /tmp/mnt/usb0 /tmp/mnt/usb1 /tmp/mnt/usb2 /run/media/usb /mnt; do
    if [ -f "$candidate/HybridOS/thea_fb_launcher_aarch64" ]; then
        slot="$candidate"
        break
    fi
done

if [ -z "$slot" ]; then
    echo "BLAD: nie znaleziono HybridOS/thea_fb_launcher_aarch64 na USB" >/tmp/thea_standalone.log
    exit 1
fi

# W razie czego upewnij się, że USB jest zamontowany rw
"$bb" mount -o remount,rw "$slot" 2>/dev/null || true

LOG="$slot/HybridOS/standalone_boot.log"
{
    echo "=== THEA1200 Hybrid OS Standalone ==="
    echo "slot=$slot"
    echo "date=$($bb date 2>/dev/null || echo '?')"
    "$bb" ls -l /dev/fb0 /dev/input/event* 2>&1 || true
    "$bb" cat /sys/class/graphics/fb0/bits_per_pixel 2>&1 || true
} > "$LOG" 2>&1 || true

# Kopia statycznej binarki aarch64 do RAM (/tmp) — omija noexec na FAT32/exFAT
"$bb" cp -f "$slot/HybridOS/thea_fb_launcher_aarch64" /tmp/thea_fb_launcher
"$bb" chmod 755 /tmp/thea_fb_launcher
"$bb" sync 2>/dev/null || true

# Bezpośredni start graficznego Workbench 1280x720@32bpp na /dev/fb0
/tmp/thea_fb_launcher >> "$LOG" 2>&1 || echo "EXIT_CODE=$?" >> "$LOG" 2>&1
"$bb" rm -f /tmp/thea_fb_launcher 2>/dev/null || true
"$bb" sync 2>/dev/null || true

# Kod 1 = czysty powrót do menu THEA1200 (bez snapshota emulatora)
exit 1
EOF

sh -n "$TMP_SH"
cp -f "$BASE_HDF" "$OUT_HDF"
xdftool "$OUT_HDF" delete S/pandory.sh
xdftool "$OUT_HDF" write "$TMP_SH" S/pandory.sh

echo "Gotowy samodzielny HDF: $OUT_HDF"
xdftool "$OUT_HDF" list
