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
    echo "  [5] Amiberry-Lite GUI (64-bit, bez -G)"
    echo "  [6] Turbo CPU 1800 MHz (limit 85 C)"
    echo "  [7] Safe CPU 1488 MHz (domyslny)"
    echo "  [8] Wi-Fi MT7601U (insmod, 148f:7601)"
    echo "  [9] Amiberry 8.6.1 (64-bit SDL3 + ImGui, test + log)"
    echo "  [q] Wyjscie"
    printf '\033[0m\n'
    printf "Wybieram > "
    read -r ch || exit 0
    case "$ch" in
        1) [ -f "$USB/w" ] && sh "$USB/w" || sh "$USB/HybridOS/run_fb_launcher.sh" ;;
        2) [ -f "$USB/d" ] && sh "$USB/d" || echo "Brak /run/media/usb/d (thea_desktop_a53.sqxz)" ;;
        3) [ -f "$USB/l" ] && sh "$USB/l" || echo "Brak /run/media/usb/l (busybox_aarch64)" ;;
        4) [ -f "$USB/c" ] && sh "$USB/c" || sh "$USB/HybridOS/compare_amiberry.sh" ;;
        5)
            mkdir -p /tmp/a53root
            LOOP="$(losetup -f)"
            losetup -r "$LOOP" "$USB/HybridOS/thea_amiberry_a53.sqxz"
            mount -t squashfs -o ro "$LOOP" /tmp/a53root
            HOME=/tmp SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=alsa \
                /tmp/a53root/lib64/ld-linux-aarch64.so.1 \
                --library-path /tmp/a53root/lib64 \
                --preload /tmp/a53root/lib64/libthea_fb_present.so \
                /tmp/a53root/amiberry-lite-a53
            umount /tmp/a53root 2>/dev/null || true
            losetup -d "$LOOP" 2>/dev/null || true
            ;;
        6) sh "$USB/HybridOS/cpu_profile.sh" turbo; printf "\nEnter..."; read -r _ || true ;;
        7) sh "$USB/HybridOS/cpu_profile.sh" safe;  printf "\nEnter..."; read -r _ || true ;;
        8) sh "$USB/HybridOS/load_mt7601u.sh";      printf "\nEnter..."; read -r _ || true ;;
        9)
            if [ ! -f "$USB/HybridOS/thea_amiberry8_a53.sqxz" ]; then
                echo "Brak $USB/HybridOS/thea_amiberry8_a53.sqxz"
                printf "\nEnter..."; read -r _ || true
                continue
            fi
            mkdir -p /tmp/a8root
            LOOP="$(losetup -f)"
            losetup -r "$LOOP" "$USB/HybridOS/thea_amiberry8_a53.sqxz"
            mount -t squashfs -o ro "$LOOP" /tmp/a8root
            LOG="$USB/HybridOS/amiberry8_test.log"
            {
                echo "=== Amiberry 8.6.1 test ($(date)) ==="
                echo "--- --version ---"
                /tmp/a8root/lib64/ld-linux-aarch64.so.1 \
                    --library-path /tmp/a8root/lib64 \
                    /tmp/a8root/bin/amiberry --version 2>&1 || echo "exit=$?"
                echo "--- uruchomienie GUI (SDL3 dummy + software, ALSA) ---"
                HOME=/tmp XDG_RUNTIME_DIR=/tmp \
                    SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=alsa \
                    /tmp/a8root/lib64/ld-linux-aarch64.so.1 \
                    --library-path /tmp/a8root/lib64 \
                    /tmp/a8root/bin/amiberry 2>&1 || echo "exit=$?"
            } | tee "$LOG"
            umount /tmp/a8root 2>/dev/null || true
            losetup -d "$LOOP" 2>/dev/null || true
            echo "Log zapisany w: $LOG"
            printf "\nEnter..."; read -r _ || true
            ;;
        q|Q) exit 0 ;;
    esac
done
