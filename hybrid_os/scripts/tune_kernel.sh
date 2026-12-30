#!/bin/sh
# ============================================================================
# tune_kernel.sh - Strojenie jadra Linux 3.10.65 w locie (RAM-only, odwracalne)
# ============================================================================
# Zero zmian na eMMC i USB — wszystkie parametry znikaja po restarcie.
# Dostosowane pod: Allwinner H6 (4x Cortex-A53), 471 MB RAM, zram0, FAT32 USB.

set -u

MODE="${1:-apply}"

w_sys() {
    path="$1"
    val="$2"
    if [ -w "$path" ]; then
        echo "$val" > "$path" 2>/dev/null && echo "  [OK] $path = $val" || echo "  [SKIP] $path"
    fi
}

show_status() {
    echo "=== Aktualne parametry jadra ==="
    for f in \
        /proc/sys/vm/swappiness \
        /proc/sys/vm/page-cluster \
        /proc/sys/vm/vfs_cache_pressure \
        /proc/sys/vm/dirty_ratio \
        /proc/sys/vm/dirty_background_ratio \
        /proc/sys/vm/min_free_kbytes \
        /proc/sys/kernel/sched_autogroup_enabled \
        /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor \
        /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq \
        /sys/block/zram0/disksize
    do
        [ -r "$f" ] && printf "  %-52s %s\n" "$f" "$(cat "$f" 2>/dev/null)"
    done
    for s in /sys/block/sd*/queue/scheduler; do
        [ -r "$s" ] && printf "  %-52s %s\n" "$s" "$(cat "$s" 2>/dev/null)"
    done
    for r in /sys/block/sd*/queue/read_ahead_kb; do
        [ -r "$r" ] && printf "  %-52s %s\n" "$r" "$(cat "$r" 2>/dev/null)"
    done
}

if [ "$MODE" = "status" ]; then
    show_status
    exit 0
fi

echo "=== Strojenie jadra THEA1200 (RAM-only, bez zmian eMMC) ==="

# 1. Pamiec wirtualna (471 MB RAM + opcjonalny zram0)
echo "[1/4] VM / pamiec:"
if grep -q zram0 /proc/swaps 2>/dev/null; then
    w_sys /proc/sys/vm/swappiness 100
    w_sys /proc/sys/vm/page-cluster 0
else
    w_sys /proc/sys/vm/swappiness 10
fi
w_sys /proc/sys/vm/vfs_cache_pressure 50
w_sys /proc/sys/vm/dirty_ratio 10
w_sys /proc/sys/vm/dirty_background_ratio 5
w_sys /proc/sys/vm/min_free_kbytes 16384

# 2. Scheduler CPU (Cortex-A53)
echo "[2/4] Scheduler CPU:"
w_sys /proc/sys/kernel/sched_autogroup_enabled 0
w_sys /proc/sys/kernel/sched_migration_cost_ns 500000

# 3. I/O dla USB flash (sd*): noop/deadline zamiast cfq + read_ahead 1 MB
echo "[3/4] I/O USB flash:"
for d in /sys/block/sd*; do
    [ -d "$d/queue" ] || continue
    if grep -q deadline "$d/queue/scheduler" 2>/dev/null; then
        w_sys "$d/queue/scheduler" deadline
    elif grep -q noop "$d/queue/scheduler" 2>/dev/null; then
        w_sys "$d/queue/scheduler" noop
    fi
    w_sys "$d/queue/read_ahead_kb" 1024
done

# 4. Bufory sieciowe (jesli uzywasz Wi-Fi / Ethernet USB)
echo "[4/4] Bufory sieciowe:"
w_sys /proc/sys/net/core/rmem_max 1048576
w_sys /proc/sys/net/core/wmem_max 1048576

echo ""
show_status
