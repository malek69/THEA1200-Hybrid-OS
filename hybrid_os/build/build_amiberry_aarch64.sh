#!/bin/sh
# ============================================================================
# build_amiberry_aarch64.sh - Cross-kompilacja Amiberry pod THEA1200
# ============================================================================
# Cel sprzętowy (potwierdzony z thea1200_sysinfo.txt):
#   Allwinner H6 (sun50iw6), 4x ARM Cortex-A53 (aarch64), Linux 3.10.65,
#   glibc <= 2.31, Mali-T720 (r14p0-01rel0).
#
# Wymagania na hoście:
#   cmake, ninja, git, aarch64-linux-gnu-gcc, aarch64-linux-gnu-g++
#   oraz sysroot aarch64 (z SDL2, SDL2_image, SDL2_ttf, zlib, libpng, flac, mpg123)
#   wskazany przez zmienną SYSROOT (domyślnie: _stage/sysroot_aarch64).

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC_DIR="$REPO_ROOT/_stage/amiberry-src"
BUILD_DIR="$REPO_ROOT/_stage/amiberry-build-a53"
SYSROOT="${SYSROOT:-$REPO_ROOT/_stage/sysroot_aarch64}"
OUT_DIR="$REPO_ROOT/releases/amiberry_a53"

for tool in git cmake ninja aarch64-linux-gnu-gcc aarch64-linux-gnu-g++; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "BLAD: brak narzędzia '$tool'." >&2
        echo "Zainstaluj na Arch/CachyOS: sudo pacman -S cmake ninja aarch64-linux-gnu-gcc" >&2
        exit 1
    fi
done

if [ ! -d "$SYSROOT/usr/include/SDL2" ]; then
    echo "BLAD: brak nagłówków SDL2 w sysroocie: $SYSROOT/usr/include/SDL2" >&2
    echo "Ustaw SYSROOT=/sciezka/do/sysroot_aarch64 (np. Debian Buster/Bullseye aarch64" >&2
    echo "dla zgodności z glibc 2.31 na THEA1200)." >&2
    exit 1
fi

mkdir -p "$REPO_ROOT/_stage" "$OUT_DIR"

if [ ! -d "$SRC_DIR/.git" ]; then
    echo "=== Klonowanie źródeł Amiberry (branch: lite) ==="
    git clone --depth 1 https://github.com/BlitterStudio/amiberry.git "$SRC_DIR"
fi

echo "=== Konfiguracja CMake pod Cortex-A53 (-O3, NEON) ==="
cmake -S "$SRC_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_SYSTEM_NAME=Linux \
    -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
    -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc \
    -DCMAKE_CXX_COMPILER=aarch64-linux-gnu-g++ \
    -DCMAKE_SYSROOT="$SYSROOT" \
    -DCMAKE_FIND_ROOT_PATH="$SYSROOT" \
    -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
    -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_FLAGS="-O3 -mcpu=cortex-a53 -mtune=cortex-a53 -pipe" \
    -DCMAKE_CXX_FLAGS="-O3 -mcpu=cortex-a53 -mtune=cortex-a53 -pipe" \
    -DUSE_OPENGL=ON \
    -DUSE_GLES=ON \
    -DUSE_VULKAN=OFF \
    -DUSE_86BOX=OFF \
    -DUSE_PPC=OFF \
    -DUSE_QEMU_PPC=OFF \
    -DUSE_LIBSERIALPORT=OFF \
    -DUSE_LIBENET=OFF \
    -DUSE_PORTMIDI=OFF \
    -DUSE_LIBMPEG2=OFF \
    -DUSE_MPG123=OFF \
    -DUSE_VIDEOGRAB=OFF \
    -DUSE_FFMPEG=OFF \
    -DUSE_WEBP=OFF \
    -DUSE_UAENET_PCAP=OFF \
    -DUSE_ZSTD=OFF \
    -DUSE_ZZ9000_CRYPTO=OFF \
    -DWITH_LTO=ON \
    -DWITH_STRIP=ON

echo "=== Kompilacja ==="
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "=== Gotowe ==="
ls -lh "$BUILD_DIR"/amiberry* 2>/dev/null || true
cp -f "$BUILD_DIR"/amiberry "$OUT_DIR/amiberry_thea1200_a53" 2>/dev/null || true
echo "Kopia: $OUT_DIR/amiberry_thea1200_a53"
