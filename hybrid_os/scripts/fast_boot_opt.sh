#!/bin/sh
# ============================================================================
# fast_boot_opt.sh - Jednoprzebiegowy optymalizator startowy (RAM-only)
# ============================================================================
# Zamiast kilku osobnych skryptow w jednym przebiegu wlacza:
#   - zram0 (256 MB skompresowanego swapu w RAM)
#   - sysctl VM + scheduler CPU (4x Cortex-A53)
#   - I/O USB flash (deadline/noop + read_ahead 1 MB)
#   - bufory sieciowe (1 MB)
# Zero zapisow na eMMC i USB. 100% znika po reboocie.

set -u

LOG="/tmp/fast_boot_opt.log"
T0="$(date +%s 2>/dev/null || echo 0)"
USB="/run/media/usb"
[ -d "$USB" ] || USB="/tmp/mnt/usb0"

{
    echo "=== fast_boot_opt start ($(date 2>/dev/null || echo brak)) ==="

    # 1. zram0 (256 MB)
    ZDEV="/dev/zram0"
    ZSYS="/sys/block/zram0"
    if [ -b "$ZDEV" ] && [ -d "$ZSYS" ] && ! grep -q "$ZDEV" /proc/swaps 2>/dev/null; then
        [ -w "$ZSYS/reset" ] && echo 1 > "$ZSYS/reset" 2>/dev/null || true
        if echo 268435456 > "$ZSYS/disksize" 2>/dev/null; then
            if command -v mkswap >/dev/null 2>&1 && command -v swapon >/dev/null 2>&1; then
                mkswap "$ZDEV" && swapon -p 100 "$ZDEV" && echo "[OK] zram0 256MB aktywne"
            elif [ -x /tmp/whdcar/busybox ]; then
                /tmp/whdcar/busybox mkswap "$ZDEV" && \
                /tmp/whdcar/busybox swapon -p 100 "$ZDEV" && \
                echo "[OK] zram0 256MB aktywne (busybox RAM)"
            elif [ -f "$USB/HybridOS/busybox_aarch64" ]; then
                cp -f "$USB/HybridOS/busybox_aarch64" /tmp/bb_zram && chmod 755 /tmp/bb_zram && \
                /tmp/bb_zram mkswap "$ZDEV" && /tmp/bb_zram swapon -p 100 "$ZDEV" && \
                echo "[OK] zram0 256MB aktywne (busybox_aarch64)"
            fi
        fi
    fi

    # 2. VM / pamiec (471 MB RAM)
    if grep -q zram0 /proc/swaps 2>/dev/null; then
        echo 100 > /proc/sys/vm/swappiness 2>/dev/null || true
        echo 0   > /proc/sys/vm/page-cluster 2>/dev/null || true
    else
        echo 10  > /proc/sys/vm/swappiness 2>/dev/null || true
    fi
    echo 50    > /proc/sys/vm/vfs_cache_pressure 2>/dev/null || true
    echo 10    > /proc/sys/vm/dirty_ratio 2>/dev/null || true
    echo 5     > /proc/sys/vm/dirty_background_ratio 2>/dev/null || true
    echo 16384 > /proc/sys/vm/min_free_kbytes 2>/dev/null || true

    # 3. Scheduler CPU (jesli obslugiwany przez jadro)
    [ -w /proc/sys/kernel/sched_autogroup_enabled ] && echo 0 > /proc/sys/kernel/sched_autogroup_enabled 2>/dev/null || true
    [ -w /proc/sys/kernel/sched_migration_cost_ns ] && echo 500000 > /proc/sys/kernel/sched_migration_cost_ns 2>/dev/null || true

    # 4. I/O dla USB flash
    for d in /sys/block/sd*; do
        [ -d "$d/queue" ] || continue
        if grep -q deadline "$d/queue/scheduler" 2>/dev/null; then
            echo deadline > "$d/queue/scheduler" 2>/dev/null || true
        elif grep -q noop "$d/queue/scheduler" 2>/dev/null; then
            echo noop > "$d/queue/scheduler" 2>/dev/null || true
        fi
        echo 1024 > "$d/queue/read_ahead_kb" 2>/dev/null || true
    done

    # 5. Bufory sieciowe
    echo 1048576 > /proc/sys/net/core/rmem_max 2>/dev/null || true
    echo 1048576 > /proc/sys/net/core/wmem_max 2>/dev/null || true

    T1="$(date +%s 2>/dev/null || echo 0)"
    echo "=== GOTOWE w $((T1 - T0))s | Swap: $(awk '/^SwapTotal:/ {print int($2/1024)" MB"}' /proc/meminfo 2>/dev/null) ==="
} > "$LOG" 2>&1
