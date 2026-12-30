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
mkdir -p "$STAGE_DIR/bin" "$STAGE_DIR/etc/hybrid_os" "$STAGE_DIR/usr/bin" "$STAGE_DIR/usr/share/hybrid_os" "$OUT_DIR"

cp -f "$SCRIPT_DIR/runtime.conf" "$STAGE_DIR/etc/hybrid_os/runtime.conf"
cp -f "$SCRIPT_DIR/rootfs_packages_aarch64.txt" "$STAGE_DIR/usr/share/hybrid_os/rootfs_packages_aarch64.txt"
cp -f "$SCRIPT_DIR/init_hybrid.sh" "$STAGE_DIR/usr/bin/init_hybrid.sh"
cp -f "$REPO_ROOT/hybrid_os/scripts/turbo_boot.sh" "$STAGE_DIR/usr/bin/turbo_boot.sh"
cp -f "$REPO_ROOT/hybrid_os/scripts/cpu_profile.sh" "$STAGE_DIR/usr/bin/cpu_profile.sh"
cp -f "$REPO_ROOT/hybrid_os/scripts/cpu_bench_turbo.sh" "$STAGE_DIR/usr/bin/cpu_bench_turbo.sh"
cp -f "$REPO_ROOT/hybrid_os/tools/linux_tools.sh" "$STAGE_DIR/usr/bin/linux_tools.sh"
cp -f "$REPO_ROOT/hybrid_os/launcher/hybrid_launcher.sh" "$STAGE_DIR/usr/bin/hybrid_launcher.sh"
cp -f "$REPO_ROOT/hybrid_os/launcher/hybrid_launcher.py" "$STAGE_DIR/usr/bin/hybrid_launcher.py"
cp -f "$REPO_ROOT/hybrid_os/launcher/run_fb_launcher.sh" "$STAGE_DIR/usr/bin/run_fb_launcher.sh"
cp -f "$REPO_ROOT/hybrid_os/launcher/autostart.sh" "$STAGE_DIR/usr/bin/autostart.sh"

# Jeśli zbudowano natywny graficzny launcher pod aarch64, dołącz go do obrazu
if [ -f "$REPO_ROOT/hybrid_os/launcher/gui/thea_fb_launcher_aarch64" ]; then
    cp -f "$REPO_ROOT/hybrid_os/launcher/gui/thea_fb_launcher_aarch64" "$STAGE_DIR/usr/bin/thea_fb_launcher"
fi
if [ -f "$REPO_ROOT/hybrid_os/launcher/gui/fbshot_aarch64" ]; then
    cp -f "$REPO_ROOT/hybrid_os/launcher/gui/fbshot_aarch64" "$STAGE_DIR/usr/bin/fbshot"
fi
if [ -f "$REPO_ROOT/releases/busybox_aarch64" ]; then
    cp -f "$REPO_ROOT/releases/busybox_aarch64" "$STAGE_DIR/bin/busybox"
fi
if [ -f "$REPO_ROOT/hybrid_os/launcher/smart_amiga_launch.sh" ]; then
    cp -f "$REPO_ROOT/hybrid_os/launcher/smart_amiga_launch.sh" "$STAGE_DIR/usr/bin/smart_amiga_launch.sh"
fi
if [ -f "$REPO_ROOT/hybrid_os/launcher/gui/thea_launcher_aarch64" ]; then
    cp -f "$REPO_ROOT/hybrid_os/launcher/gui/thea_launcher_aarch64" "$STAGE_DIR/usr/bin/thea_launcher"
fi

# Jeśli dostępny jest odchudzony build Pythona 3 pod aarch64, włącz go do obrazu
if [ -d "$REPO_ROOT/_stage/python3_aarch64" ]; then
    cp -a "$REPO_ROOT/_stage/python3_aarch64/." "$STAGE_DIR/"
fi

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
