#!/bin/sh
# ============================================================================
# dump_system.sh - Bezpieczny dump diagnostyczny i sprzetowy THEA1200
# ============================================================================
# TYLKO ODCZYT z /proc, /sys, /dev/nandb (ro) i opcjonalnie dd z /dev/nand*.
# Zapis wylacznie na pendrive USB (zero zmian na eMMC!).

set -u

USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"
OUT="$USB/HybridOS/dump_$(date +%Y%m%d_%H%M%S 2>/dev/null || echo now)"
mkdir -p "$OUT" || { echo "BLAD: nie mozna utworzyc $OUT"; exit 1; }

echo "=== THEA1200 Safe System Dump (READ-ONLY) ==="
echo "Katalog wyjsciowy: $OUT"

[ -r /proc/version ] && cat /proc/version > "$OUT/version.txt" 2>/dev/null
[ -r /proc/cmdline ] && cat /proc/cmdline > "$OUT/cmdline.txt" 2>/dev/null
[ -r /proc/cpuinfo ] && cat /proc/cpuinfo > "$OUT/cpuinfo.txt" 2>/dev/null
[ -r /proc/meminfo ] && cat /proc/meminfo > "$OUT/meminfo.txt" 2>/dev/null
[ -r /proc/iomem ] && cat /proc/iomem > "$OUT/iomem.txt" 2>/dev/null
[ -r /proc/ioports ] && cat /proc/ioports > "$OUT/ioports.txt" 2>/dev/null
[ -r /proc/interrupts ] && cat /proc/interrupts > "$OUT/interrupts.txt" 2>/dev/null
[ -r /proc/modules ] && cat /proc/modules > "$OUT/modules.txt" 2>/dev/null
lsmod > "$OUT/lsmod.txt" 2>/dev/null || true
dmesg > "$OUT/dmesg.txt" 2>/dev/null || true
mount > "$OUT/mount.txt" 2>/dev/null || true
df -h > "$OUT/df.txt" 2>/dev/null || true

{
    echo "--- /proc/partitions ---"
    cat /proc/partitions 2>/dev/null || true
    echo "--- /dev/nand* ---"
    ls -l /dev/nand* 2>/dev/null || true
    echo "--- /dev/block/* ---"
    ls -l /dev/block/* 2>/dev/null || true
} > "$OUT/partitions.txt"

[ -r /proc/config.gz ] && cp /proc/config.gz "$OUT/kernel_config.gz" 2>/dev/null && echo "[OK] kernel_config.gz"

if [ -d /proc/device-tree ]; then
    tar czf "$OUT/device-tree.tar.gz" -C /proc device-tree 2>/dev/null && echo "[OK] device-tree.tar.gz" || true
fi

# Zrzut prawdziwego systemu/karuzeli z /dev/nandb (TYLKO ODCZYT!)
CDIR="$OUT/carousel"
mkdir -p "$CDIR"
RB="/tmp/real_rootfs"
MOUNTED_RB=0
if [ -b /dev/nandb ]; then
    mkdir -p "$RB"
    if mount -t ext4 -o ro /dev/nandb "$RB" 2>/dev/null; then
        MOUNTED_RB=1
        echo "[OK] Zamontowano /dev/nandb (ro) -> $RB"
    else
        echo "[INFO] Nie udalo sie zamontowac /dev/nandb w chroocie"
    fi
fi

if [ "$MOUNTED_RB" = "1" ]; then
    for rel in \
        usr/bin/amiberry \
        usr/bin/manhattan \
        usr/bin/skyline \
        usr/share/amiberry/conf/amiberry.conf \
        var/lib/manhattan/profile/0/default.cfg \
        etc/inittab \
        etc/fstab \
        etc/init.d/rcS \
        etc/init.d/S99skyline
    do
        src="$RB/$rel"
        if [ -r "$src" ] && [ -f "$src" ]; then
            dst="$CDIR/$(echo "$rel" | sed 's|/|__|g')"
            cp -p "$src" "$dst" 2>/dev/null && echo "[OK] /dev/nandb:/$rel"
        fi
    done

    {
        echo "=== usr/bin ==="
        ls -la "$RB/usr/bin" 2>/dev/null || true
        echo "=== usr/share/manhattan ==="
        ls -la "$RB/usr/share/manhattan" 2>/dev/null || true
        echo "=== usr/share/amiberry ==="
        ls -la "$RB/usr/share/amiberry" 2>/dev/null || true
        echo "=== usr/share/amiberry/conf ==="
        ls -la "$RB/usr/share/amiberry/conf" 2>/dev/null || true
        echo "=== var/lib/manhattan/profile/0 ==="
        ls -la "$RB/var/lib/manhattan/profile/0" 2>/dev/null || true
        echo "=== etc/init.d ==="
        ls -la "$RB/etc/init.d" 2>/dev/null || true
    } > "$CDIR/listing.txt"

    umount "$RB" 2>/dev/null || true
fi

if [ -d /sys/block ]; then
    for b in /sys/block/nand* /sys/block/mmcblk*; do
        [ -e "$b" ] || continue
        name="$(basename "$b")"
        sz="$(cat "$b/size" 2>/dev/null || echo 0)"
        echo "$name size_sectors=$sz (~$((sz / 2048)) MB)" >> "$OUT/block_sizes.txt"
    done
fi

echo ""
echo "=== Gotowe pliki dumpu ==="
ls -lh "$OUT"
ls -lh "$CDIR" 2>/dev/null || true
sync
echo ""
echo "Opcjonalny pelny zrzut partycji (TYLKO ODCZYT z eMMC -> USB):"
[ -f "$OUT/block_sizes.txt" ] && cat "$OUT/block_sizes.txt"
printf "Wpisz nazwe (np. nandb) aby zrzucic cala partycje, lub ENTER aby pominac > "
read -r PART || PART=""
if [ -n "$PART" ]; then
    case "$PART" in
        nand*|mmcblk*)
            if [ -b "/dev/$PART" ]; then
                echo "Zrzucam /dev/$PART -> $OUT/${PART}.img ..."
                dd if="/dev/$PART" of="$OUT/${PART}.img" bs=1M 2>&1
                sync
                ls -lh "$OUT/${PART}.img"
            else
                echo "Brak urzadzenia blokowego /dev/$PART"
            fi
            ;;
        *)
            echo "Pominieto."
            ;;
    esac
fi

echo "Zapisano w: $OUT"
