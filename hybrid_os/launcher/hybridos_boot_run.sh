#!/bin/sh
# ============================================================================
# hybridos_boot_run.sh - Czysty start THEA1200 Hybrid OS BEZ Pandory i BEZ AGM
# ============================================================================
# 1. Pauzuje menu karuzeli THEA1200 i uwalnia ekran /dev/fb0.
# 2. Uruchamia fast_boot_opt.sh (zram0 256MB, VM, scheduler CPU, I/O USB).
# 3. Jesli istnieje HybridOS/run_test_once -> odpala compare_amiberry.sh (~50s).
# 4. Uruchamia graficzny Workbench 3.0 (thea_fb_launcher_aarch64, 1280x720, pad).
# 5. Po wyjsciu plynnie przywraca menu karuzeli THEA1200.

H=${CAR_HERE:-/tmp/whdcar}
M=${CAR_MNT:-/tmp/mnt}
P=${CAR_PROC:-/proc}
b=$H/busybox

# Udostepnij wszystkie 300+ narzedzi 64-bit BusyBox 1.36.1 (Cortex-A53) w PATH (RAM)
BBIN=/tmp/hybridos_bin
$b mkdir -p "$BBIN"
$b --install -s "$BBIN" 2>/dev/null || true
export PATH="$BBIN:/bin:/usr/bin:/sbin:/usr/sbin"
export HOME=/tmp

say() { echo "$($b cut -d' ' -f1 /proc/uptime) $*"; }
menu=
USB=

save_log() {
  for d in "$M"/usb*; do
    [ -d "$d/HybridOS" ] && $b cp "$H/log.txt" "$d/HybridOS/hybridos_boot.log" 2>/dev/null
  done
  $b sync
}

finish() {
  [ -n "${OSD_PID:-}" ] && kill -TERM "$OSD_PID" 2>/dev/null || true
  for d in "$M"/usb*; do
    $b grep -q " $d vfat ro" /proc/mounts && $b mount -o remount,rw "$d" && say "$d rw"
  done
  [ -n "$menu" ] && kill -CONT "$menu" && say "THEA1200 menu resumed"
  save_log
  $b rmdir "$H/started" 2>/dev/null || true
  exit 0
}

trap finish EXIT
trap 'exit 1' TERM INT HUP

for p in $P/[0-9]*; do
  [ "$($b cat "$p/comm" 2>/dev/null)" = amiberry ] || continue
  parent=$($b sed -n 's/^PPid:[^0-9]*//p' "$p/status")
  [ "$($b cat "$P/$parent/comm" 2>/dev/null)" = privhelperd ] || continue
  emu=${p##*/}
  menu=$parent
  break
done

[ -n "$menu" ] || { say "BLAD: nie znaleziono procesu amiberry/privhelperd"; exit 1; }
kill -STOP "$menu"
say "emulator $emu, menu $menu paused"

n=0
while s=$($b sed -n 's/^State:[^A-Z]*\([A-Z]\).*/\1/p' "$P/$emu/status" 2>/dev/null); [ -n "$s" ] && [ "$s" != Z ]; do
  n=$((n + 1))
  [ "$n" = 60 ] && kill -TERM "$emu"
  [ "$n" = 80 ] && { say "BLAD: emulator nie zatrzymal sie"; exit 1; }
  $b sleep 0.25
done
say "screen is free"

for d in "$M"/usb*; do
  if [ -d "$d/HybridOS" ]; then
    USB="$d"
    break
  fi
done
[ -n "$USB" ] || { say "BLAD: brak HybridOS na USB"; exit 1; }

# 1. Optymalizacja w locie (RAM-only: zram0 256MB, VM, scheduler, I/O USB)
if [ -f "$USB/HybridOS/fast_boot_opt.sh" ]; then
  $b sh "$USB/HybridOS/fast_boot_opt.sh" >/tmp/fast_boot_opt.log 2>&1 || true
  [ -f /tmp/fast_boot_opt.log ] && $b cp /tmp/fast_boot_opt.log "$USB/HybridOS/fast_boot_opt.log" 2>/dev/null || true
  say "fast_boot_opt applied"
fi
save_log

# 2. Opcjonalny jednorazowy test 3 wersji Amiberry (5.9.7, 8.6.1, Stock 5.8.10)
if [ -f "$USB/HybridOS/run_mali_once" ] && [ -f "$USB/HybridOS/compare_mali.sh" ]; then
  $b rm -f "$USB/HybridOS/run_mali_once"
  say "start compare_mali.sh"
  $b sh "$USB/HybridOS/compare_mali.sh" >/tmp/mali_cmp.log 2>&1 || true
  say "compare_mali.sh done"
  save_log
fi
if [ -f "$USB/HybridOS/run_test_once" ] && [ -f "$USB/HybridOS/compare_amiberry.sh" ]; then
  $b rm -f "$USB/HybridOS/run_test_once"
  say "start compare_amiberry.sh"
  $b sh "$USB/HybridOS/compare_amiberry.sh" >/tmp/agm_cmp.log 2>&1 || true
  [ -f /tmp/agm_cmp.log ] && $b cp /tmp/agm_cmp.log "$USB/HybridOS/agm_cmp.log" 2>/dev/null || true
  say "compare_amiberry.sh done"
  save_log
fi

# 3. Globalna nakladka OSD nad grami i aplikacjami (F10 / Insert / Select)
OSD_PID=""
if [ -f "$USB/HybridOS/thea_osd_daemon_aarch64" ]; then
  $b cp -f "$USB/HybridOS/thea_osd_daemon_aarch64" /tmp/thea_osd_daemon
  $b chmod 755 /tmp/thea_osd_daemon
  /tmp/thea_osd_daemon >/dev/null 2>&1 &
  OSD_PID=$!
  say "OSD daemon started (pid=$OSD_PID, F10/Insert/Select)"
fi

# 4. Czysty graficzny THEA1200 Hybrid OS (Workbench 3.0, 1280x720, THEGamepad)
if [ -f "$USB/HybridOS/run_fb_launcher.sh" ]; then
  say "start Workbench 3.0 (thea_fb_launcher_aarch64)"
  save_log
  $b sh "$USB/HybridOS/run_fb_launcher.sh" >/tmp/hybridos_wb.log 2>&1 || true
  [ -f /tmp/hybridos_wb.log ] && $b cp /tmp/hybridos_wb.log "$USB/HybridOS/hybridos_wb.log" 2>/dev/null || true
  say "Workbench 3.0 ended"
fi
