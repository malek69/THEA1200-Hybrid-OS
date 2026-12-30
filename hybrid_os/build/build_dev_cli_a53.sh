#!/bin/sh
# ============================================================================
# build_dev_cli_a53.sh - Buduje moduł DEV/CLI 64-bit (thea_dev_a53.sqxz)
# ============================================================================
# Architektura: 100% 64-bit aarch64 (Debian Bookworm arm64, glibc 2.36).
# Używa izolowanego APT (APT::Architecture=arm64 + pusty status), dzięki czemu
# pobiera komplet zależności arm64 bez konfliktów z pakietami amd64 kontenera.
#
# Zawartość:
#   btop, micro, neovim, tmux, git, openssh-client, curl, jq,
#   ripgrep (rg), fd-find (fd), fzf, bat (batcat), python3, busybox_aarch64.

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
OUT_DIR="$REPO_ROOT/releases/dev_cli_a53"
ROOTFS="$REPO_ROOT/_stage/dev_cli_a53_root"
OUT_IMG="$OUT_DIR/thea_dev_a53.sqxz"
BUSYBOX="$REPO_ROOT/releases/busybox_aarch64"

mkdir -p "$OUT_DIR"
rm -rf "$ROOTFS"
mkdir -p "$ROOTFS/bin" "$ROOTFS/usr/bin" "$ROOTFS/lib" "$ROOTFS/lib/aarch64-linux-gnu" \
         "$ROOTFS/usr/lib/aarch64-linux-gnu" "$ROOTFS/etc" "$ROOTFS/root" \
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
      btop \
      micro \
      neovim \
      tmux \
      git \
      openssh-client \
      curl \
      jq \
      ripgrep \
      fd-find \
      fzf \
      bat \
      python3 \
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

echo "=== [2/4] Instalacja statycznego BusyBox 1.36.1 i aliasów CLI ==="
cp "$BUSYBOX" "$ROOTFS/bin/busybox"
chmod 755 "$ROOTFS/bin/busybox"
for cmd in sh ash env ls cat cp mv rm mkdir rmdir chmod chown ln grep sed awk head tail cut tr wc find xargs sort uniq less clear date id pwd echo printf test '['; do
    [ -e "$ROOTFS/bin/$cmd" ] || ln -sf busybox "$ROOTFS/bin/$cmd"
done
[ -e "$ROOTFS/usr/bin/fdfind" ] && ln -sf fdfind "$ROOTFS/usr/bin/fd"
[ -e "$ROOTFS/usr/bin/batcat" ] && ln -sf batcat "$ROOTFS/usr/bin/bat"
# Upewniamy się, że /lib/ld-linux-aarch64.so.1 istnieje
if [ ! -e "$ROOTFS/lib/ld-linux-aarch64.so.1" ] && [ -e "$ROOTFS/lib/aarch64-linux-gnu/ld-linux-aarch64.so.1" ]; then
    ln -sf aarch64-linux-gnu/ld-linux-aarch64.so.1 "$ROOTFS/lib/ld-linux-aarch64.so.1"
fi

cat > "$ROOTFS/etc/resolv.conf" <<'EOF'
nameserver 1.1.1.1
nameserver 8.8.8.8
EOF
cat > "$ROOTFS/etc/hosts" <<'EOF'
127.0.0.1 localhost thea1200
EOF
cat > "$ROOTFS/root/.profile" <<'EOF'
export HOME=/root
export TERM=xterm-256color
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
export LANG=C.UTF-8
export PS1='[DEV64 \w]# '
echo "THEA1200 DEV/CLI 64-bit (Bookworm arm64, glibc 2.36)"
echo "Narzedzia: btop | micro | nvim | tmux | git | ssh | curl | jq | rg | fd | fzf | bat | python3"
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
