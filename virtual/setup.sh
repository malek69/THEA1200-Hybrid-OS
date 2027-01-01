#!/bin/sh
# Buduje wirtualna THEA1200 w virtual/work/ z dumpa nandb.img. Nie rusza dumpa ani pendrive.
#   sh virtual/setup.sh [sciezka/nandb.img]
# CachyOS: sudo pacman -S qemu-user-static qemu-user-static-binfmt bubblewrap e2fsprogs libarchive curl
set -eu
V=$(cd "$(dirname "$0")" && pwd)
IMG=${1:-$(ls "$V"/../backups/dump_*/nandb.img | head -n 1)}
W="$V/work"; R="$W/rootfs"
for t in debugfs bsdtar curl bwrap qemu-arm-static; do
    command -v "$t" >/dev/null 2>&1 || { echo "Brak programu: $t"; exit 1; }
done
[ -f "$IMG" ] || { echo "Brak obrazu nandb.img"; exit 1; }
[ ! -e "$R" ] || { echo "$R juz istnieje - usun virtual/work, aby zbudowac od nowa"; exit 1; }
mkdir -p "$R" "$W/deb" "$W/x"
echo "[1/3] Rozpakowuje system konsoli z $IMG"
debugfs -R "rdump / $R" "$IMG" >/dev/null 2>&1 || true
[ -f "$R/usr/bin/amiberry" ] || { echo "Nie udalo sie rozpakowac obrazu"; exit 1; }
echo "[2/3] Pobieram biblioteki zastepcze (Ubuntu armhf: SDL2, Mesa)"
while read -r url; do
    f="$W/deb/$(basename "$url")"
    [ -f "$f" ] || { curl -fsSL -o "$f.part" "$url" && mv "$f.part" "$f"; } || { echo "Blad pobierania $url"; exit 1; }
    bsdtar -xOf "$f" 'data.tar*' | bsdtar -xf - -C "$W/x"
done < "$V/libs.urls"
mkdir -p "$R/opt/virt/lib" "$R/opt/virt/egl"
find "$W/x" -name '*.so*' \( -type f -o -type l \) ! -path '*/gconv/*' | grep -vE '/(libc|libm|libdl|libpthread|librt|ld-linux[^/]*|libresolv|libgcc_s|libstdc\+\+|libnss_[a-z]+|libutil|libanl|libmvec|libthread_db|libnsl)\.so' |
    while read -r f; do cp -P "$f" "$R/opt/virt/lib/"; done
cp "$W"/x/usr/share/glvnd/egl_vendor.d/*.json "$R/opt/virt/egl/"
echo "[3/3] Podstawiam atrapy sprzetu"
cp "$V/libfakemali.so" "$R/opt/virt/"
mv "$R/usr/bin/amiberry" "$R/usr/bin/amiberry.real"
L=/opt/virt/lib
cat > "$R/usr/bin/amiberry" <<EOF
#!/bin/sh
export LD_PRELOAD=/opt/virt/libfakemali.so:$L/libSDL2-2.0.so.0:$L/libEGL.so.1:$L/libGLESv2.so.2:$L/libGLESv1_CM.so.1
export THEA_FB=/tmp/fb.rgba
exec /qemu-arm-static /usr/bin/amiberry.real "\$@"
EOF
chmod 755 "$R/usr/bin/amiberry"
cp "$(command -v qemu-arm-static)" "$R/qemu-arm-static"
echo "Gotowe. Start: sh virtual/run.sh carousel"
