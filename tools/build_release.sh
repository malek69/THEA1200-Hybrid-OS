#!/bin/sh
# Buduje releases/THEA1200_Hybrid_OS_<VERSION>.zip ze zrodel.
# PREBUILT=/katalog pomija kompilacje (launcher, libhybvideo.so, libthea_fb060.so).
# Pakuje emulatory FULL i 060 (GPL-3, z licencja i lata).
# Nie pakuje Kickstartow (biora sie z konsoli), SetPatch, bibliotek 060, dyskow ani okladek.
set -eu
R=$(cd "$(dirname "$0")/.." && pwd)
V=$(cat "$R/VERSION")
OUT="$R/releases/THEA1200_Hybrid_OS_$V.zip"
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT
grep -q "define HYB_VERSION \"$V\"" "$R/hybrid_os/launcher/gui/hybridos_carousel.c" || { echo "VERSION i HYB_VERSION sie roznia"; exit 1; }
if [ -n "${PREBUILT:-}" ]; then B=$PREBUILT
else
    B="$W/build"; mkdir -p "$B"; G="$R/hybrid_os/launcher/gui"
    INC="-I/usr/include/SDL2 -I/usr/include/arm-linux-gnueabihf"
    ${ARMCC:-arm-linux-gnueabihf-gcc} -std=gnu11 -O3 -mcpu=cortex-a53 -mfpu=neon-fp-armv8 -s -U_TIME_BITS -U_FILE_OFFSET_BITS -D_FILE_OFFSET_BITS=64 -DHAVE_STB_IMAGE -I"$G" $INC -o "$B/launcher" "$G/hybridos_carousel.c" -lSDL2 -lm -ldl
    ${ARMCC:-arm-linux-gnueabihf-gcc} -std=gnu11 -shared -fPIC -O2 $INC -o "$B/libhybvideo.so" "$G/hybvideo.c" -ldl
    ${A64CC:-aarch64-linux-gnu-gcc} -O3 -mcpu=cortex-a53 -shared -fPIC -o "$B/libthea_fb060.so" "$G/fb060.c" -ldl -lpthread
fi

S="$W/zip"; H="$S/HybridOS"
mkdir -p "$H/boot" "$H/carousel" "$H/lib_armhf" "$H/lib_aarch64"
need() { [ -f "$1" ] || { echo "Brak pliku: $1"; exit 1; }; cp "$1" "$2"; }
for f in README.md LICENSE JAK_URUCHOMIC.md THIRD_PARTY_NOTICES.md CHANGELOG.md; do need "$R/$f" "$S/$f"; done
need "$R/releases/AutoStart_HybridOS.adf" "$S/"
need "$R/releases/AutoStart_HybridOS.cfg" "$S/"
need "$R/hybrid_os/launcher/hybridos_boot_run.sh" "$H/boot/run.sh"
need "$R/hybrid_os/launcher/hybridos_boot_start.sh" "$H/boot/start.sh"
need "$R/releases/busybox_aarch64" "$H/boot/busybox"
need "$R/hybrid_os/launcher/run060.sh" "$H/run060.sh"
need "$B/launcher" "$H/carousel/launcher"
need "$B/libhybvideo.so" "$H/lib_armhf/libhybvideo.so"
need "$B/libthea_fb060.so" "$H/lib_aarch64/libthea_fb060.so"
# Emulatory FULL i 060
need "$R/releases/amiberry8_a53/thea_amiberry8_a53.sqxz" "$H/thea_amiberry8_a53.sqxz"
need "$R/releases/amiberry_mali_armhf/amiberry_lite_mali_armhf" "$H/amiberry_lite_mali_armhf"
cp "$R/releases/amiberry_mali_armhf/lib_armhf/"lib* "$H/lib_armhf/"
mkdir -p "$H/licenses"
need "$R/hybrid_os/build/GPL-3.0.txt" "$H/licenses/GPL-3.0.txt"
need "$R/hybrid_os/build/amiberry-lite-thea1200.patch" "$H/licenses/amiberry-lite-thea1200.patch"
need "$R/hybrid_os/build/amiberry-lite-thea1200-saves.patch" "$H/licenses/amiberry-lite-thea1200-saves.patch"
# Bazy: z releases/db/, a gdy brak - z paczki 0.0.1
for f in metadata.db.gz whdload_db.xml.gz; do
    if [ -f "$R/releases/db/$f" ]; then cp "$R/releases/db/$f" "$H/$f"
    else python3 -c 'import sys,zipfile; open(sys.argv[3],"wb").write(zipfile.ZipFile(sys.argv[1]).read(sys.argv[2]))' \
        "$R/releases/THEA1200_Hybrid_OS_v0.0.1.zip" "HybridOS/$f" "$H/$f"
    fi
done
# Wlasne dema (.lha) i ich wpisy do bazy WHDLoad
mkdir -p "$S/Demos/demos"
cp "$R"/hybrid_os/demos/*.lha "$S/Demos/demos/"
python3 - "$H/whdload_db.xml.gz" "$R/hybrid_os/data/whdload_db_append.xml" <<'DB'
import gzip, sys
db = gzip.open(sys.argv[1]).read().decode()
add = open(sys.argv[2], encoding="utf-8").read()
if "FlukeA1200_AGA_THEA1200" not in db:
    i = db.rstrip().rfind("</whdbooter>")
    assert i > 0
    db = db[:i] + add + db[i:]
    open(sys.argv[1], "wb").write(gzip.compress(db.encode(), 9, mtime=0))
DB
python3 - "$S" "$OUT" <<'PY'
import os, sys, zipfile
src, out = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(out + ".tmp", "w", zipfile.ZIP_DEFLATED) as z:
    for d, _, files in sorted(os.walk(src)):
        for f in sorted(files):
            p = os.path.join(d, f)
            z.write(p, os.path.relpath(p, src))
os.replace(out + ".tmp", out)
PY
# Paczka aktualizacji dla juz zainstalowanych: sam program, bez baz gier (zapisow i ustawien w paczkach nie ma wcale)
UPD="${OUT%.zip}_aktualizacja.zip"
python3 - "$OUT" "$UPD" <<'PY'
import os, sys, zipfile
src, out = sys.argv[1], sys.argv[2]
skip = {"HybridOS/metadata.db.gz", "HybridOS/whdload_db.xml.gz"}
with zipfile.ZipFile(src) as a, zipfile.ZipFile(out + ".tmp", "w", zipfile.ZIP_DEFLATED) as b:
    for n in a.namelist():
        if n not in skip:
            b.writestr(a.getinfo(n), a.read(n), zipfile.ZIP_DEFLATED)
os.replace(out + ".tmp", out)
PY
echo "Gotowe: $OUT"
echo "Gotowe: $UPD"
