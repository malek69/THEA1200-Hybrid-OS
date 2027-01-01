#!/bin/sh
# Automatyczny test gry na wirtualnej THEA1200.
#   sh virtual/test.sh PLIK_GRY(.adf|.hdf) [full|stock] [sekundy]
set -eu
V=$(cd "$(dirname "$0")" && pwd); GAME=$1; MODE=${2:-full}; DUR=${3:-120}
USB=${USB:-/run/media/$USER/HYBRIDOS64}; OUT="$V/work/test"; N=${TEST_DISPLAY:-97}
for t in Xvfb xdotool import; do command -v $t >/dev/null || { echo "Brak programu: $t"; exit 1; }; done
[ -f "$GAME" ] || { echo "Brak pliku gry: $GAME"; exit 1; }
# Pendrive testowy w /dev/shm: 32-bitowe programy pod QEMU nie czytaja katalogow z ext4/btrfs.
T=$(mktemp -d /dev/shm/theatest.XXXXXX); mkdir -p "$T/usb/HybridOS" "$T/usb/Games" "$OUT"; rm -f "$OUT"/*.png
for f in carousel lib_armhf boot; do cp -r "$USB/HybridOS/$f" "$T/usb/HybridOS/"; done
cp "$USB/HybridOS/amiberry_lite_mali_armhf" "$T/usb/HybridOS/"
echo "$MODE" > "$T/usb/HybridOS/emu_mode.txt"; echo 1 > "$T/usb/HybridOS/setup_done.txt"
cp "$GAME" "$T/usb/Games/"; [ ! -f "${GAME%.*}.cfg" ] || cp "${GAME%.*}.cfg" "$T/usb/Games/"

X=; A=
trap 'kill $A $X 2>/dev/null || true; rm -rf "$T"' EXIT INT TERM
Xvfb :$N -screen 0 1280x720x24 >/dev/null 2>&1 & X=$!; sleep 2
DISPLAY=:$N XAUTHORITY=/dev/null USB="$T/usb" VUSB="$T/work" timeout $((DUR + 30)) sh "$V/run.sh" carousel >"$OUT/carousel.log" 2>&1 & A=$!
sleep 20
DISPLAY=:$N xdotool mousemove 5 5 key Return
t=0
while [ $t -lt "$DUR" ]; do
    sleep 30; t=$((t + 30))
    DISPLAY=:$N import -window root "$OUT/$t.png"
    if grep -q 'amiberry rc=' "$OUT/carousel.log"; then break; fi
done
cp "$T/work/HybridOS/"*.log "$T/work/HybridOS/game_last.cfg" "$OUT/" 2>/dev/null || true
grep -E 'launch|amiberry rc=' "$OUT/carousel.log" || echo "Gra nie zostala uruchomiona"
echo "Zrzuty i logi: $OUT"
