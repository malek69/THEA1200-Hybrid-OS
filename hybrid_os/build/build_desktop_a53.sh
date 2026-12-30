#!/bin/sh
# ============================================================================
# build_desktop_a53.sh - Buduje lekki 64-bitowy desktop (bez dotykania eMMC!)
# ============================================================================
# Tworzy obraz releases/thea_desktop_a53.sqxz (SquashFS 4.0 xz) z:
#   - Xorg (fbdev na /dev/fb0 1280x720@32bpp)
#   - JWM (lekki menedżer okien ~2 MB RAM)
#   - Dillo (lekka przeglądarka WWW ~2 MB RAM)
#   - Links2 (przeglądarka WWW z trybem graficznym /dev/fb0)
#   - mc (Midnight Commander), htop, nano, xterm
# Architektura: 100% 64-bit aarch64 (Debian Bullseye arm64, glibc 2.31).

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
OUT_DIR="$REPO_ROOT/releases/desktop_a53"
ROOTFS="$REPO_ROOT/_stage/desktop_a53_root"
OUT_IMG="$OUT_DIR/thea_desktop_a53.sqxz"

mkdir -p "$OUT_DIR" "$ROOTFS"

echo "=== [1/3] Pobieranie paczek Debian Bullseye arm64 (bez QEMU!) ==="
podman run --rm \
  -v "$ROOTFS:/rootfs:Z" \
  localhost/thea1200-builder:bullseye \
  sh -c '
    set -eu
    mkdir -p /tmp/debs
    cd /tmp/debs
    apt-get -o Acquire::Check-Valid-Until=false update >/dev/null
    apt-get -o Acquire::Check-Valid-Until=false install -y --download-only --no-install-recommends \
      jwm:arm64 \
      dillo:arm64 \
      mc:arm64 \
      htop:arm64 \
      nano:arm64 \
      xterm:arm64 \
      links2:arm64 \
      xserver-xorg-core:arm64 \
      xserver-xorg-video-fbdev:arm64 \
      xserver-xorg-input-evdev:arm64 \
      xinit:arm64 \
      >/dev/null 2>&1 || true
    # Wypakuj wszystkie pobrane .deb dla arm64 do /rootfs
    count=0
    for deb in /var/cache/apt/archives/*_arm64.deb /tmp/debs/*.deb; do
      [ -f "$deb" ] || continue
      dpkg-deb -x "$deb" /rootfs
      count=$((count + 1))
    done
    echo "Wypakowano pakietów arm64: $count"
  '

echo "=== [2/3] Minimalna konfiguracja JWM i startu Xorg (fbdev) ==="
mkdir -p "$ROOTFS/etc/X11/xorg.conf.d" "$ROOTFS/root"
cat > "$ROOTFS/etc/X11/xorg.conf.d/10-fbdev.conf" <<'EOF'
Section "Device"
    Identifier "THEA1200_FB0"
    Driver "fbdev"
    Option "fbdev" "/dev/fb0"
EndSection
EOF

cat > "$ROOTFS/root/.xinitrc" <<'EOF'
#!/bin/sh
exec jwm
EOF
chmod 755 "$ROOTFS/root/.xinitrc"

cat > "$ROOTFS/root/.jwmrc" <<'EOF'
<?xml version="1.0"?>
<JWM>
    <RootMenu onroot="12">
        <Program label="Terminal (xterm)">xterm</Program>
        <Program label="Midnight Commander">xterm -e mc</Program>
        <Program label="Przegladarka Dillo">dillo</Program>
        <Program label="Przegladarka Links2">xterm -e links2</Program>
        <Program label="Monitor (htop)">xterm -e htop</Program>
        <Program label="Edytor nano">xterm -e nano</Program>
        <Separator/>
        <Exit label="Wyjscie (TimeMachine)" confirm="false"/>
    </RootMenu>
    <Tray x="0" y="-1" height="28" autohide="false">
        <TrayButton label="THEA1200">root:1</TrayButton>
        <TaskList maxwidth="200"/>
        <Clock format="%H:%M"/>
    </Tray>
    <Desktops width="1" height="1">
        <Background type="solid">#0055AA</Background>
    </Desktops>
    <WindowStyle>
        <Active><Foreground>#FFFFFF</Foreground><Background>#FF8800</Background></Active>
        <Inactive><Foreground>#CCCCCC</Foreground><Background>#003366</Background></Inactive>
    </WindowStyle>
</JWM>
EOF

echo "=== [3/3] Pakowanie SquashFS 4.0 (xz, 128 KB) ==="
rm -f "$OUT_IMG"
mksquashfs "$ROOTFS" "$OUT_IMG" -comp xz -b 131072 -noappend -all-root
ls -lh "$OUT_IMG"
