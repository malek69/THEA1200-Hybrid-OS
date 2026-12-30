#!/bin/sh
# ============================================================================
# build_media_a53.sh - Buduje moduł Desktop+Media 64-bit (thea_media_a53.sqxz)
# ============================================================================
# Architektura: 100% 64-bit aarch64 (Debian Bookworm arm64, glibc 2.36).
# Izolowany APT (APT::Architecture=arm64 + pusty status) -> zero konfliktów.
#
# Zawartość:
#   Xorg (fbdev /dev/fb0), JWM, xterm,
#   pcmanfm, geany, netsurf-gtk, feh, mpv, openmpt123, x11vnc,
#   mc, htop, nano, ca-certificates, busybox_aarch64.

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
OUT_DIR="$REPO_ROOT/releases/media_a53"
ROOTFS="$REPO_ROOT/_stage/media_a53_root"
OUT_IMG="$OUT_DIR/thea_media_a53.sqxz"
BUSYBOX="$REPO_ROOT/releases/busybox_aarch64"

mkdir -p "$OUT_DIR"
rm -rf "$ROOTFS"
mkdir -p "$ROOTFS/bin" "$ROOTFS/usr/bin" "$ROOTFS/lib" "$ROOTFS/lib/aarch64-linux-gnu" \
         "$ROOTFS/usr/lib/aarch64-linux-gnu" "$ROOTFS/etc/X11/xorg.conf.d" "$ROOTFS/root" \
         "$ROOTFS/tmp" "$ROOTFS/proc" "$ROOTFS/sys" "$ROOTFS/dev" "$ROOTFS/run/media/usb"

[ -f "$BUSYBOX" ] || { echo "BLAD: brak $BUSYBOX"; exit 1; }

echo "=== [1/4] Pobieranie kompletnego zbioru pakietów Debian Bookworm arm64 ==="
podman run --rm \
  -v "$ROOTFS:/rootfs:Z" \
  localhost/thea1200-builder:bookworm \
  sh -c '
    set -eu
    APT_ROOT=/tmp/apt_arm64
    mkdir -p "$APT_ROOT/var/lib/apt/lists/partial" \
             "$APT_ROOT/var/cache/apt/archives/partial" \
             "$APT_ROOT/var/lib/dpkg" \
             "$APT_ROOT/etc/apt/sources.list.d"
    : > "$APT_ROOT/var/lib/dpkg/status"
    cat > "$APT_ROOT/etc/apt/sources.list" <<EOF
deb http://deb.debian.org/debian bookworm main
deb http://deb.debian.org/debian bookworm-updates main
deb http://deb.debian.org/debian-security bookworm-security main
EOF

    APT_OPTS="-o APT::Architecture=arm64 \
              -o APT::Architectures=arm64 \
              -o Dir::Etc::sourcelist=$APT_ROOT/etc/apt/sources.list \
              -o Dir::Etc::sourceparts=$APT_ROOT/etc/apt/sources.list.d \
              -o Dir::State=$APT_ROOT/var/lib/apt \
              -o Dir::State::status=$APT_ROOT/var/lib/dpkg/status \
              -o Dir::Cache=$APT_ROOT/var/cache/apt"

    # shellcheck disable=SC2086
    apt-get $APT_OPTS update >/dev/null
    # shellcheck disable=SC2086
    apt-get $APT_OPTS install -y --download-only --no-install-recommends \
      -o APT::Keep-Downloaded-Packages="true" \
      libc6 \
      libstdc++6 \
      jwm \
      xterm \
      xinit \
      xserver-xorg-core \
      xserver-xorg-video-fbdev \
      xserver-xorg-input-evdev \
      pcmanfm \
      geany \
      netsurf-gtk \
      feh \
      mpv \
      openmpt123 \
      x11vnc \
      mc \
      htop \
      nano \
      ca-certificates \
      >/dev/null

    count=0
    for deb in "$APT_ROOT/var/cache/apt/archives"/*.deb; do
      [ -f "$deb" ] || continue
      dpkg-deb -x "$deb" /rootfs
      count=$((count + 1))
    done
    echo "Wypakowano komplet pakietów arm64: $count"
  '

echo "=== [2/4] Instalacja BusyBox 1.36.1 i konfiguracja Xorg + JWM ==="
cp "$BUSYBOX" "$ROOTFS/bin/busybox"
chmod 755 "$ROOTFS/bin/busybox"
for cmd in sh ash env ls cat cp mv rm mkdir rmdir chmod chown ln grep sed awk head tail cut tr wc find xargs sort uniq less clear date id pwd echo printf test '['; do
    [ -e "$ROOTFS/bin/$cmd" ] || ln -sf busybox "$ROOTFS/bin/$cmd"
done
if [ ! -e "$ROOTFS/lib/ld-linux-aarch64.so.1" ] && [ -e "$ROOTFS/lib/aarch64-linux-gnu/ld-linux-aarch64.so.1" ]; then
    ln -sf aarch64-linux-gnu/ld-linux-aarch64.so.1 "$ROOTFS/lib/ld-linux-aarch64.so.1"
fi
# Symlinki update-alternatives wymagane przez mpv / ffmpeg (brak postinst)
if [ -e "$ROOTFS/usr/lib/aarch64-linux-gnu/blas/libblas.so.3" ] && [ ! -e "$ROOTFS/usr/lib/aarch64-linux-gnu/libblas.so.3" ]; then
    ln -sf blas/libblas.so.3 "$ROOTFS/usr/lib/aarch64-linux-gnu/libblas.so.3"
fi
if [ -e "$ROOTFS/usr/lib/aarch64-linux-gnu/lapack/liblapack.so.3" ] && [ ! -e "$ROOTFS/usr/lib/aarch64-linux-gnu/liblapack.so.3" ]; then
    ln -sf lapack/liblapack.so.3 "$ROOTFS/usr/lib/aarch64-linux-gnu/liblapack.so.3"
fi

cat > "$ROOTFS/etc/resolv.conf" <<'EOF'
nameserver 1.1.1.1
nameserver 8.8.8.8
EOF
cat > "$ROOTFS/etc/hosts" <<'EOF'
127.0.0.1 localhost thea1200
EOF

cat > "$ROOTFS/etc/X11/xorg.conf.d/10-fbdev.conf" <<'EOF'
Section "Device"
    Identifier "THEA1200_FB0"
    Driver "fbdev"
    Option "fbdev" "/dev/fb0"
EndSection
EOF

cat > "$ROOTFS/root/.xinitrc" <<'EOF'
#!/bin/sh
export HOME=/root
export LANG=C.UTF-8
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
exec jwm
EOF
chmod 755 "$ROOTFS/root/.xinitrc"

cat > "$ROOTFS/root/.jwmrc" <<'EOF'
<?xml version="1.0"?>
<JWM>
    <RootMenu onroot="12">
        <Program label="Terminal (xterm)">xterm</Program>
        <Program label="Pliki (PCManFM)">pcmanfm</Program>
        <Program label="Midnight Commander">xterm -e mc</Program>
        <Program label="Edytor Geany">geany</Program>
        <Program label="Przegladarka NetSurf">netsurf-gtk</Program>
        <Program label="Odtwarzacz mpv (audio/720p)">xterm -e sh -c 'echo "Uzycie: mpv plik.mp4 (ALSA)"; sh'</Program>
        <Program label="Moduly Amigi (openmpt123)">xterm -e sh -c 'echo "Uzycie: openmpt123 modul.mod"; sh'</Program>
        <Program label="Monitor (htop)">xterm -e htop</Program>
        <Program label="Edytor nano">xterm -e nano</Program>
        <Program label="VNC lokalny (x11vnc -localhost :0)">xterm -e x11vnc -display :0 -localhost -nopw -forever</Program>
        <Separator/>
        <Exit label="Wyjscie (TimeMachine)" confirm="false"/>
    </RootMenu>
    <Tray x="0" y="-1" height="28" autohide="false">
        <TrayButton label="THEA1200 Media">root:1</TrayButton>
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

echo "=== [3/4] Odchudzanie dokumentacji/man/locale ==="
rm -rf "$ROOTFS/usr/share/doc" "$ROOTFS/usr/share/man" "$ROOTFS/usr/share/info" \
       "$ROOTFS/usr/share/lintian" "$ROOTFS/usr/share/bug"
if [ -d "$ROOTFS/usr/share/locale" ]; then
    find "$ROOTFS/usr/share/locale" -mindepth 1 -maxdepth 1 \
        ! -name 'pl*' ! -name 'en*' -exec rm -rf {} +
fi
du -sh "$ROOTFS"

echo "=== [4/4] Pakowanie SquashFS 4.0 (xz, 1 MB) ==="
rm -f "$OUT_IMG"
mksquashfs "$ROOTFS" "$OUT_IMG" -comp xz -b 1M -noappend -all-root
ls -lh "$OUT_IMG"
