#!/bin/sh
# ============================================================================
# build_launcher_hdf.sh - Buduje 1-klikowy THEA1200_Hybrid_OS.hdf (+ .cfg)
# ============================================================================
# Wykorzystuje czysty szablon host-rum-busybox ze Start Terminal (Linux).hdf.
# 100% TimeMachine: montuje runtime read-only z USB i przekazuje log na USB.

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
OUT_DIR="$REPO_ROOT/releases"
BASE_HDF="${1:-/run/media/malek69/AGS/Pandory/Start Terminal (Linux).hdf}"
BASE_CFG="${2:-/run/media/malek69/AGS/Pandory/Start Terminal (Linux).cfg}"

OUT_HDF="$OUT_DIR/THEA1200_Hybrid_OS.hdf"
OUT_CFG="$OUT_DIR/THEA1200_Hybrid_OS.cfg"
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

cat > "$TMP_SH" <<'EOF'
#!/tmp/busybox sh
# THEA1200 Hybrid OS - 1-klikowy launcher (TimeMachine, read-only SquashFS)
export PANDORY_HDF_NAME='THEA1200_Hybrid_OS'
set -eu
export PATH=/bin:/usr/bin:/sbin:/usr/sbin
unset LD_LIBRARY_PATH LD_PRELOAD
bb=/tmp/busybox
root=/run/pandory-hdf/root
proc=/tmp/pandory-test-hdf-proc
loop=
image_mounted=0
proc_mounted=0
exec >/tmp/THEA1200-HybridOS-loader.log 2>&1
cleanup() {
    status=$?
    [ "$image_mounted" != 1 ] || "$bb" umount "$root" || true
    [ -z "$loop" ] || "$bb" losetup -d "$loop" || true
    [ "$proc_mounted" != 1 ] || "$bb" umount "$proc" || true
    exit "$status"
}
trap cleanup EXIT
"$bb" mount --make-rprivate /tmp
"$bb" mount --make-rprivate /run
"$bb" mkdir -p "$proc" "$root"
"$bb" mount -t proc proc "$proc"
proc_mounted=1
slot=
for candidate in /tmp/mnt/usb0 /tmp/mnt/usb1 /tmp/mnt/usb2 /run/media/usb; do
    [ -f "$candidate/THEA1200_Hybrid_OS.hdf" ] || continue
    slot=$candidate
    break
done
[ -n "$slot" ] || { echo 'Missing THEA1200_Hybrid_OS.hdf on USB'; exit 1; }
[ -f "$slot/Pandory/.fs/pandory.sqxz" ] || { echo 'Missing USB Pandory/.fs/pandory.sqxz'; exit 1; }
loop=$("$bb" losetup -f)
"$bb" losetup -r "$loop" "$slot/Pandory/.fs/pandory.sqxz"
"$bb" mount -t squashfs -o ro "$loop" "$root"
image_mounted=1
if [ ! -r "$root/usr/libexec/pandory-hdf-session" ]; then
    echo 'Missing pandory-hdf-session in runtime'
    exit 1
fi
# Przygotuj czysty profil startowy dla terminala (RAM-only / HOME na USB)
export PANDORY_HDF_SLOT="$slot"
export PANDORY_HDF_LOOP="$loop"
export PANDORY_LAUNCH="terminal"
export THEA1200_HYBRID_OS=1

# 100% BEZDOTYKOWY 1-KLIKOWY START (wyłącznie w RAM /tmp, bez modyfikacji pandory.sqxz!)
# Podmieniamy linię startu /bin/pandash-inner tak, aby yaft od razu uruchomił autostart.sh.
HYBRID_SESSION="/tmp/thea1200-hybrid-session.sh"
DEBUG_LOG="$slot/HybridOS/loader_debug.log"
if "$bb" awk '
    index($0, "/bin/pandash-inner &") > 0 {
        print "    \"$bb\" chroot \"$root\" /usr/libexec/pandory-clean-exec /bin/open /bin/yaft /bin/sh /run/media/usb/HybridOS/autostart.sh &"
        patched = 1
        next
    }
    { print }
    END { if (patched != 1) exit 1 }
' "$root/usr/libexec/pandory-hdf-session" > "$HYBRID_SESSION"; then
    echo "PATCH_OK slot=$slot" > "$DEBUG_LOG" 2>/dev/null || true
    "$bb" sync 2>/dev/null || true
    exec "$bb" sh "$HYBRID_SESSION"
fi

echo "PATCH_FAIL slot=$slot" > "$DEBUG_LOG" 2>/dev/null || true
"$bb" sync 2>/dev/null || true
# Bezpieczny fallback do oryginalnej sesji Pandory
exec "$bb" sh "$root/usr/libexec/pandory-hdf-session"
EOF

sh -n "$TMP_SH"

cp -f "$BASE_HDF" "$OUT_HDF"
xdftool "$OUT_HDF" delete S/pandory.sh
xdftool "$OUT_HDF" write "$TMP_SH" S/pandory.sh

if [ -f "$BASE_CFG" ]; then
    cp -f "$BASE_CFG" "$OUT_CFG"
fi

echo "Gotowe: $OUT_HDF"
xdftool "$OUT_HDF" list
