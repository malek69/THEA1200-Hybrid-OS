#!/bin/sh
# ============================================================================
# fast_boot_opt.sh - Jednoprzebiegowy optymalizator startowy (RAM-only)
# ============================================================================
# Dostosowane dokladnie do THEA1200 (Allwinner H6, kernel 3.10.65):
#   - sysctl VM (471 MB RAM, FAT32 USB)
#   - I/O USB flash (deadline/noop + read_ahead 1 MB)
#   - bufory sieciowe (1 MB)
# (Pomijamy swapon /dev/zram0, bo kernel 3.10.65 zwraca ENOSYS.)
# Zero zapisow na eMMC i USB. 100% znika po reboocie.

set -u

LOG="/tmp/fast_boot_opt.log"
T0="$(date +%s 2>/dev/null || echo 0)"

{
    echo "=== fast_boot_opt start ($(date 2>/dev/null || echo brak)) ==="

    # 1. VM / pamiec (471 MB RAM, bez swapu w 3.10.65)
    echo 10    > /proc/sys/vm/swappiness 2>/dev/null || true
    echo 50    > /proc/sys/vm/vfs_cache_pressure 2>/dev/null || true
    echo 10    > /proc/sys/vm/dirty_ratio 2>/dev/null || true
    echo 5     > /proc/sys/vm/dirty_background_ratio 2>/dev/null || true
    echo 16384 > /proc/sys/vm/min_free_kbytes 2>/dev/null || true
    echo "[OK] VM sysctl ustawione (swappiness=10, dirty=10/5, vfs_cache=50)"

    # 2. I/O dla USB flash (sd*): deadline/noop + read_ahead 1 MB
    for d in /sys/block/sd*; do
        [ -d "$d/queue" ] || continue
        if grep -q deadline "$d/queue/scheduler" 2>/dev/null; then
            echo deadline > "$d/queue/scheduler" 2>/dev/null || true
        elif grep -q noop "$d/queue/scheduler" 2>/dev/null; then
            echo noop > "$d/queue/scheduler" 2>/dev/null || true
        fi
        echo 1024 > "$d/queue/read_ahead_kb" 2>/dev/null || true
    done
    echo "[OK] USB I/O (deadline/noop + read_ahead_kb=1024)"

    # 3. Bufory sieciowe (pod przyszle Wi-Fi / Bluetooth / SSH)
    echo 1048576 > /proc/sys/net/core/rmem_max 2>/dev/null || true
    echo 1048576 > /proc/sys/net/core/wmem_max 2>/dev/null || true
    echo "[OK] Bufory sieciowe (1 MB)"

    # 4. Zwolnij nieuzywane moduly CD/DVD (zostawiamy wszystkie moduly sieciowe, USB i BT!)
    for mod in udf isofs sr_mod cdrom; do
        rmmod "$mod" 2>/dev/null || true
    done
    echo "[OK] Zwolnione nieuzywane moduly CD/DVD (Wi-Fi/BT/USB nietkniete)"

    # 5. Oczysc nieuzywany cache w RAM (brak swapa w kernelu 3.10.65)
    sync 2>/dev/null || true
    echo 3 > /proc/sys/vm/drop_caches 2>/dev/null || true
    echo "[OK] drop_caches=3 wykonany"

    T1="$(date +%s 2>/dev/null || echo 0)"
    echo "=== GOTOWE w $((T1 - T0))s ==="
} > "$LOG" 2>&1
