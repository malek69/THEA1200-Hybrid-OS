#!/bin/sh
# ============================================================================
# menu.sh - Jedna prosta wybierajka wszystkich trybów THEA1200 Hybrid OS
# ============================================================================
set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"

while true; do
    clear 2>/dev/null || printf '\033[2J\033[H'
    printf '\033[107;30m THEA1200 Hybrid OS 64-bit  |  TimeMachine (zero zmian eMMC)  |  %s \033[0m\n' "$USB"
    printf '\033[44;97m\n'
    echo "  [1] Workbench 3.0 (graficzny 1280x720: gry, testy, USB, zrzuty)"
    echo "  [2] Desktop Linux 64-bit (JWM + Xorg fbdev + Dillo + mc + htop)"
    echo "  [3] Linux shell 64-bit (BusyBox 1.36.1, 300+ narzedzi)"
    echo "  [4] Test Amiberry-Lite 5.9.7 (64-bit Cortex-A53, macierz + log)"
    echo "  [5] Turbo CPU 1800 MHz (limit 85 C)"
    echo "  [6] Safe CPU 1488 MHz (domyslny)"
    echo "  [q] Wyjscie"
    printf '\033[0m\n'
    printf "Wybieram > "
    read -r ch || exit 0
    case "$ch" in
        1) [ -f "$USB/w" ] && sh "$USB/w" || sh "$USB/HybridOS/run_fb_launcher.sh" ;;
        2) [ -f "$USB/d" ] && sh "$USB/d" || echo "Brak /run/media/usb/d (thea_desktop_a53.sqxz)" ;;
        3) [ -f "$USB/l" ] && sh "$USB/l" || echo "Brak /run/media/usb/l (busybox_aarch64)" ;;
        4) [ -f "$USB/c" ] && sh "$USB/c" || sh "$USB/HybridOS/compare_amiberry.sh" ;;
        5) sh "$USB/HybridOS/cpu_profile.sh" turbo; printf "\nEnter..."; read -r _ || true ;;
        6) sh "$USB/HybridOS/cpu_profile.sh" safe;  printf "\nEnter..."; read -r _ || true ;;
        q|Q) exit 0 ;;
    esac
done
