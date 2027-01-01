#!/bin/sh
# Podglad karuzeli na PC (okno + klawiatura). Gry sie tu nie uruchamiaja - to tylko interfejs.
# Uzycie: sh tools/karuzela_pc.sh [katalog pendrive]
# UWAGA: ulubione, filtry i ustawienia zapisuja sie na wskazanym pendrivie.
set -e
R=$(cd "$(dirname "$0")/.." && pwd)
USB=${1:-/run/media/$USER/HYBRIDOS64}
[ -d "$USB/HybridOS" ] || { echo "Nie widze $USB/HybridOS - podaj katalog pendrive'a"; exit 1; }
command -v sdl2-config >/dev/null || { echo "Brak SDL2. CachyOS: sudo pacman -S --needed sdl2-compat gcc"; exit 1; }
B=$(mktemp -d)
trap 'rm -rf "$B"' EXIT
G="$R/hybrid_os/launcher/gui"
gcc -std=gnu11 -O2 -w -D_FILE_OFFSET_BITS=64 -DHAVE_STB_IMAGE -I"$G" $(sdl2-config --cflags) -o "$B/karuzela" "$G/hybridos_carousel.c" $(sdl2-config --libs) -lm -ldl
HYBRIDOS_USB="$USB" "$B/karuzela" --here "$B" --mnt "$B"
