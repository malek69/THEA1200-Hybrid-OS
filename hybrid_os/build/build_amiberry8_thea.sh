#!/bin/sh
# Odchudzone Amiberry 8 (060) pod THEA1200 (Cortex-A53), dwa przebiegi PGO.
# Uzycie (Ubuntu 24.04 z arm64 z ports.ubuntu.com):
#   build_amiberry8_thea.sh <zrodla-amiberry@e78cc762> <sysroot-z-SDL3-3.2.10> <katalog-pgo> generate|use
# Miedzy "generate" a "use": uruchomic binarke na demie 060 (np. qemu-aarch64) i zamknac przez SIGINT.
SRC=$1; PFX=$2; PGO=$3; MODE=$4
[ -n "$MODE" ] || { sed -n 2,6p "$0"; exit 1; }
OFF=""
for o in 86BOX PPC QEMU_PPC LIBSERIALPORT LIBENET PORTMIDI LIBMPEG2 MPG123 VIDEOGRAB FFMPEG WEBP \
         ZZ9000_CRYPTO UAENET_PCAP UAENET_TAP ZSTD GPIOD OPENGL GLES VULKAN IPC_SOCKET; do OFF="$OFF -DUSE_$o=OFF"; done
[ "$MODE" = use ] && P="-DWITH_PGO_GENERATE=OFF -DWITH_PGO_USE=ON" || P="-DWITH_PGO_GENERATE=ON -DWITH_PGO_USE=OFF"
export PKG_CONFIG_LIBDIR=$PFX/lib/pkgconfig:/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig
cmake -S "$SRC" -B build-a8thea -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
  -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc -DCMAKE_CXX_COMPILER=aarch64-linux-gnu-g++ \
  -DCMAKE_C_FLAGS="-O3 -mcpu=cortex-a53 -pipe" -DCMAKE_CXX_FLAGS="-O3 -mcpu=cortex-a53 -pipe" \
  -DSDL3_DIR="$PFX/lib/cmake/SDL3" -DSDL3_image_DIR="$PFX/lib/cmake/SDL3_image" \
  -DWITH_LTO=ON -DWITH_STRIP=ON -DPGO_PROFILE_DIR="$PGO" $OFF $P && cmake --build build-a8thea
