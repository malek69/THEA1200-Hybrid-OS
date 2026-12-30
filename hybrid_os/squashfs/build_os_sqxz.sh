#!/bin/sh
# ============================================================================
# build_os_sqxz.sh - Buduje lekki obraz thea1200_os.sqxz (SquashFS 4.0, xz)
# ============================================================================

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
STAGE_DIR="$REPO_ROOT/_stage/thea1200_os"
OUT_DIR="$REPO_ROOT/releases"
OUT_IMG="$OUT_DIR/thea1200_os.sqxz"

rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR/etc/hybrid_os" "$STAGE_DIR/usr/bin" "$STAGE_DIR/usr/share/hybrid_os" "$OUT_DIR"

cp -f "$SCRIPT_DIR/runtime.conf" "$STAGE_DIR/etc/hybrid_os/runtime.conf"
cp -f "$SCRIPT_DIR/init_hybrid.sh" "$STAGE_DIR/usr/bin/init_hybrid.sh"
cp -f "$REPO_ROOT/hybrid_os/scripts/turbo_boot.sh" "$STAGE_DIR/usr/bin/turbo_boot.sh"
cp -f "$REPO_ROOT/hybrid_os/scripts/cpu_bench_turbo.sh" "$STAGE_DIR/usr/bin/cpu_bench_turbo.sh"
cp -f "$REPO_ROOT/hybrid_os/launcher/hybrid_launcher.py" "$STAGE_DIR/usr/bin/hybrid_launcher.py"

chmod 755 "$STAGE_DIR/usr/bin/"*

echo "Przygotowano staging: $STAGE_DIR"

if ! command -v mksquashfs >/dev/null 2>&1; then
    echo "INFO: brak narzędzia mksquashfs (pakiet squashfs-tools)."
    echo "Aby spakować obraz: zainstaluj squashfs-tools i uruchom ponownie:"
    echo "  sudo pacman -S squashfs-tools   # Arch/CachyOS"
    echo "  sudo apt install squashfs-tools # Debian/Ubuntu"
    exit 0
fi

rm -f "$OUT_IMG"
mksquashfs "$STAGE_DIR" "$OUT_IMG" -comp xz -b 131072 -noappend -all-root
echo "Gotowy obraz: $OUT_IMG"
ls -lh "$OUT_IMG"
