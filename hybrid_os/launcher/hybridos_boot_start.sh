#!/bin/sh
# ============================================================================
# hybridos_boot_start.sh - Natychmiastowy punkt wejscia THEA1200 Hybrid OS
# ============================================================================
# Wywolywany przez jadro (uevent_helper) jako root — musi wrocic natychmiast.
# Uzywa naszego statycznego 64-bitowego BusyBox 1.36.1 (Cortex-A53).

b=/tmp/whdcar/busybox
$b mkdir /tmp/whdcar/started 2>/dev/null || exit 0
echo > /sys/kernel/uevent_helper
$b setsid $b sh /tmp/whdcar/run.sh </dev/null >/tmp/whdcar/log.txt 2>&1 &
exit 0
