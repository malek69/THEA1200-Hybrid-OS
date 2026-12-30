#!/bin/sh
# ============================================================================
# dump_system.sh - Bezpieczny dump diagnostyczny i sprzetowy THEA1200
# ============================================================================
# TYLKO ODCZYT z /proc, /sys i (opcjonalnie) /dev/nand*.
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
    echo "--- /dev/mmcblk* ---"
    ls -l /dev/mmcblk* 2>/dev/null || true
    echo "--- /dev/block/* ---"
    ls -l /dev/block/* 2>/dev/null || true
} > "$OUT/partitions.txt"

if [ -r /proc/config.gz ]; then
    cp /proc/config.gz "$OUT/kernel_config.gz" 2>/dev/null && echo "[OK] kernel_config.gz"
fi

if [ -d /proc/device-tree ]; then
    if tar czf "$OUT/device-tree.tar.gz" -C /proc device-tree 2>/dev/null; then
        echo "[OK] device-tree.tar.gz"
    else
        echo "[INFO] tar czf nie wyszedl, probuje tar cf..."
        tar cf "$OUT/device-tree.tar" -C /proc device-tree 2>/dev/null && echo "[OK] device-tree.tar"
    fi
fi

# Zrzut oryginalnego Amiberry, konfiguracji i karuzeli (TYLKO ODCZYT!)
CDIR="$OUT/carousel"
mkdir -p "$CDIR"
for src in \
    /mnt/usr/bin/amiberry \
    /usr/bin/amiberry \
    /mnt/usr/bin/manhattan \
    /usr/bin/manhattan \
    /usr/bin/skyline \
    /mnt/usr/bin/skyline \
    /mnt/usr/share/amiberry/conf/amiberry.conf \
    /usr/share/amiberry/conf/amiberry.conf \
    /var/lib/manhattan/profile/0/default.cfg \
    /etc/inittab \
    /etc/fstab \
    /etc/init.d/rcS \
    /etc/init.d/S99skyline \
    /tmp/amiberry/default.uae \
    /tmp/amiberry/restore.uae
do
    if [ -r "$src" ] && [ -f "$src" ]; then
        dst="$CDIR/$(echo "$src" | sed 's|^/||; s|/|__|g')"
        cp -p "$src" "$dst" 2>/dev/null && echo "[OK] $src"
    fi
done

# Lista zawartosci /mnt/usr/share/manhattan i /mnt/usr/share/amiberry (bez kopiowania ogromnych plikow)
{
    echo "=== /mnt/usr/bin ==="
    ls -la /mnt/usr/bin 2>/dev/null || true
    echo "=== /mnt/usr/share/manhattan ==="
    ls -la /mnt/usr/share/manhattan 2>/dev/null || true
    echo "=== /mnt/usr/share/amiberry ==="
    ls -la /mnt/usr/share/amiberry 2>/dev/null || true
    echo "=== /tmp/amiberry ==="
    ls -la /tmp/amiberry 2>/dev/null || true
    echo "=== /var/lib/manhattan/profile/0 ==="
    ls -la /var/lib/manhattan/profile/0 2>/dev/null || true
    echo "=== /emulator ==="
    ls -la /emulator 2>/dev/null || true
    echo "=== ps ==="
    ps w 2>/dev/null || ps 2>/dev/null || true
} > "$CDIR/listing.txt"

# Zrzut dynamicznego srodowiska procesu manhattan/amiberry (jesli dziala)
if [ -d /proc ]; then
    for p in /proc/[0-9]*; do
        cmd="$(tr '\0' ' ' < "$p/cmdline" 2>/dev/null || true)"
        case "$cmd" in
            *manhattan*|*skyline*|*amiberry*)
                echo "PID $(basename "$p"): $cmd" >> "$CDIR/cmdline_procs.txt"
                ;;
        esac
    done
fi

# Zbior informacji o dysku NAND (tylko rozmiar, zero zapisu)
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
sync
echo ""
echo "Opcjonalny pelny zrzut partycji (TYLKO ODCZYT z eMMC -> USB):"
if [ -f "$OUT/block_sizes.txt" ]; then
    cat "$OUT/block_sizes.txt"
fi
printf "Chcesz zrzucic konkretna partycje (np. nandb) czy ENTER aby pominac? > "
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
            echo "Pominieto (podaj sama nazwe np. nanda, nandb, nandc)."
            ;;
    esac
fi

echo "Zapisano w: $OUT"
