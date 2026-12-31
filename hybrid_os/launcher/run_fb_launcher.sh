#!/bin/sh
# ============================================================================
# run_fb_launcher.sh - Uruchamia graficzny launcher /dev/fb0 w pętli akcji
# ============================================================================
# Działa bez problemu z partycji exFAT (noexec): kopiuje binarkę do RAM (/tmp)
# i obsługuje akcje zwracane przez thea_fb_launcher (THEA1200_ACTION=...).

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SRC_BIN="$SCRIPT_DIR/thea_fb_launcher_aarch64"
[ -f "$SRC_BIN" ] || SRC_BIN="$SCRIPT_DIR/thea_fb_launcher"
RUN_BIN="/tmp/thea_fb_launcher"

if [ ! -f "$SRC_BIN" ] || [ ! -e /dev/fb0 ]; then
    echo "INFO: brak binarki lub /dev/fb0 — uruchamiam launcher tekstowy."
    exec sh "$SCRIPT_DIR/hybrid_launcher.sh"
fi

cp -f "$SRC_BIN" "$RUN_BIN"
chmod 755 "$RUN_BIN"

while true; do
    OUT="$("$RUN_BIN" 2>/tmp/thea_fb_launcher.log || true)"
    LAUNCH="$(printf '%s\n' "$OUT" | awk -F= '/^THEA1200_LAUNCH=/ {print $2; exit}')"
    if [ -n "$LAUNCH" ]; then
        case "$LAUNCH" in
            *thea_amiberry8_a53.sqxz)
                mkdir -p /tmp/a8root
                LOOP="$(losetup -f)"
                losetup -r "$LOOP" "$LAUNCH"
                mount -t squashfs -o ro "$LOOP" /tmp/a8root
                HOME=/tmp XDG_RUNTIME_DIR=/tmp \
                    SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=alsa \
                    /tmp/a8root/lib64/ld-linux-aarch64.so.1 \
                    --library-path /tmp/a8root/lib64 \
                    --preload /tmp/a8root/lib64/libthea_sdl3_fb.so \
                    /tmp/a8root/bin/amiberry 2>&1 | tee "$SCRIPT_DIR/amiberry8_test.log" || true
                umount /tmp/a8root 2>/dev/null || true
                losetup -d "$LOOP" 2>/dev/null || true
                ;;
            *thea_dev_a53.sqxz)
                MNT="/tmp/thea_dev"
                USB="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"
                mkdir -p "$MNT"
                LOOP="$(losetup -f)"
                losetup -r "$LOOP" "$LAUNCH"
                mount -t squashfs -o ro "$LOOP" "$MNT"
                mkdir -p "$MNT/dev/pts" "$MNT/proc" "$MNT/sys" "$MNT/run/media/usb"
                mount -o bind /dev "$MNT/dev"
                mount -t devpts devpts "$MNT/dev/pts" 2>/dev/null || true
                mount -o bind /proc "$MNT/proc"
                mount -o bind /sys "$MNT/sys"
                mount -o bind "$USB" "$MNT/run/media/usb"
                chroot "$MNT" /bin/sh -l
                for p in "$MNT/dev/pts" "$MNT/dev" "$MNT/proc" "$MNT/sys" "$MNT/run/media/usb" "$MNT"; do
                    umount "$p" 2>/dev/null || true
                done
                losetup -d "$LOOP" 2>/dev/null || true
                ;;
            *thea_media_a53.sqxz|*thea_desktop_a53.sqxz)
                MNT="/tmp/thea_gui"
                USB="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"
                mkdir -p "$MNT"
                LOOP="$(losetup -f)"
                losetup -r "$LOOP" "$LAUNCH"
                mount -t squashfs -o ro "$LOOP" "$MNT"
                mkdir -p "$MNT/dev/pts" "$MNT/proc" "$MNT/sys" "$MNT/run/media/usb"
                mount -o bind /dev "$MNT/dev"
                mount -t devpts devpts "$MNT/dev/pts" 2>/dev/null || true
                mount -o bind /proc "$MNT/proc"
                mount -o bind /sys "$MNT/sys"
                mount -o bind "$USB" "$MNT/run/media/usb"
                chroot "$MNT" /bin/sh -c 'export HOME=/root LANG=C.UTF-8 PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin; startx /root/.xinitrc -- /usr/bin/Xorg :0 -keeptty'
                for p in "$MNT/dev/pts" "$MNT/dev" "$MNT/proc" "$MNT/sys" "$MNT/run/media/usb" "$MNT"; do
                    umount "$p" 2>/dev/null || true
                done
                losetup -d "$LOOP" 2>/dev/null || true
                ;;
            *)
                if [ -f "$SCRIPT_DIR/smart_amiga_launch.sh" ]; then
                    sh "$SCRIPT_DIR/smart_amiga_launch.sh" "$LAUNCH"
                else
                    echo "Wybrano: $LAUNCH (brak smart_amiga_launch.sh)"
                fi
                ;;
        esac
        printf "\nNacisnij Enter..."
        read -r _dummy || true
        continue
    fi
    ACTION="$(printf '%s\n' "$OUT" | awk -F= '/^THEA1200_ACTION=/ {print $2; exit}')"
    case "$ACTION" in
        amiberry_gui)
            RB="/tmp/real_rootfs_gui"
            RB_MNT=0
            if [ -b /dev/nandb ]; then
                mkdir -p "$RB"
                mount -t ext4 -o ro /dev/nandb "$RB" 2>/dev/null && RB_MNT=1 || true
            fi
            if [ "$RB_MNT" = "1" ] && [ -f "$RB/usr/bin/amiberry" ]; then
                cp -f "$RB/usr/bin/amiberry" /tmp/amiberry_gui && chmod 755 /tmp/amiberry_gui
                sync 2>/dev/null || true
                echo 3 > /proc/sys/vm/drop_caches 2>/dev/null || true
                USB="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"
                GCDB="$USB/gamecontrollerdb.txt"
                [ -f "$GCDB" ] || GCDB=""
                HOME=/tmp EXTERNAL_FILES_DIR="$RB/usr/share/amiberry" \
                SDL_GAMECONTROLLERCONFIG_FILE="$GCDB" \
                nice -n -10 \
                    "$RB/lib/ld-linux-armhf.so.3" --library-path "$RB/usr/lib:$RB/lib" \
                    /tmp/amiberry_gui -bind-joysticks
                rm -f /tmp/amiberry_gui
                umount "$RB" 2>/dev/null || true
            else
                echo "BLAD: brak dostepu do /dev/nandb (Amiberry GUI Mali-T720)"
                sleep 2
            fi
            ;;
        tools)
            sh "$SCRIPT_DIR/linux_tools.sh"
            ;;
        cpu)
            sh "$SCRIPT_DIR/cpu_profile.sh" status
            printf "\nWpisz 'safe' (1488), 'turbo' (1800) lub Enter aby wrocic: "
            read -r mode || mode=""
            case "$mode" in
                safe|turbo) sh "$SCRIPT_DIR/cpu_profile.sh" "$mode" ;;
            esac
            printf "\nNacisnij Enter..."
            read -r _dummy || true
            ;;
        diag)
            clear 2>/dev/null || true
            echo "=== DIAGNOSTYKA THEA1200 (read-only) ==="
            free -m 2>/dev/null || head -n 8 /proc/meminfo
            echo "--- SquashFS ---"
            mount 2>/dev/null | grep squashfs || echo "(brak)"
            echo "--- Temperatury ---"
            for tz in /sys/class/thermal/thermal_zone*/temp; do
                [ -r "$tz" ] && echo "$tz = $(cat "$tz" 2>/dev/null)"
            done
            printf "\nNacisnij Enter..."
            read -r _dummy || true
            ;;
        apps)
            sh "$SCRIPT_DIR/hybrid_launcher.sh"
            ;;
        *)
            exit 0
            ;;
    esac
done
