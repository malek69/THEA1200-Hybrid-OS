#!/bin/sh
# THEA1200 Hybrid OS v3 — własny start (THEA1200_Hybrid_OS.adf)
H=${CAR_HERE:-/tmp/whdcar}
M=${CAR_MNT:-/tmp/mnt}
P=${CAR_PROC:-/proc}
b=$H/busybox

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
restore_cpu() {
  for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do
    [ -w "$c/scaling_max_freq" ] && echo 1488000 > "$c/scaling_max_freq" 2>/dev/null || true
    [ -w "$c/scaling_min_freq" ] && echo 1488000 > "$c/scaling_min_freq" 2>/dev/null || true
  done
}
finish() {
  restore_cpu
  [ -S /tmp/amiprivd_sock.bak ] && $b mv -f /tmp/amiprivd_sock.bak /tmp/amiprivd_sock 2>/dev/null || true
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
kill -STOP "$menu"; say "emulator $emu, menu $menu paused"
n=0
while s=$($b sed -n 's/^State:[^A-Z]*\([A-Z]\).*/\1/p' "$P/$emu/status" 2>/dev/null); [ -n "$s" ] && [ "$s" != Z ]; do
  n=$((n + 1))
  [ "$n" = 60 ] && kill -TERM "$emu"
  [ "$n" = 80 ] && { say "BLAD: emulator nie zatrzymal sie"; exit 1; }
  $b sleep 0.25
done
say "screen is free"

for d in "$M"/usb*; do
  [ -d "$d/HybridOS" ] && { USB="$d"; break; }
done
[ -n "$USB" ] || { say "BLAD: brak HybridOS na USB"; exit 1; }

if [ -f "$USB/HybridOS/fast_boot_opt.sh" ]; then
  $b sh "$USB/HybridOS/fast_boot_opt.sh" >/tmp/fast_boot_opt.log 2>&1 || true
  say "HybridOS v3 fast_boot_opt applied (no OSD daemon)"
fi

# Rozpakuj skompresowane bazy przy pierwszym uruchomieniu (jesli obecne .gz)
if [ -f "$USB/HybridOS/metadata.db.gz" ] && [ ! -f "$USB/HybridOS/metadata.db" ]; then
  $b gunzip -c "$USB/HybridOS/metadata.db.gz" > "$USB/HybridOS/metadata.db" 2>/dev/null && say "metadata.db unpacked" || true
fi
if [ -f "$USB/HybridOS/whdload_db.xml.gz" ] && [ ! -f "$USB/HybridOS/whdload_db.xml.bak" ]; then
  $b gunzip -c "$USB/HybridOS/whdload_db.xml.gz" > "$USB/HybridOS/whdload_db.xml.bak" 2>/dev/null && say "whdload_db.xml.bak unpacked" || true
fi

# Auto-podmiana whdload_db.xml na nowsza wersje z HybridOS/whdload_db.xml.bak (z bezpiecznym backupem oryginalu Retro)
RETRO_DB="$USB/THEA1200/whdboot/game-data/whdload_db.xml"
HYB_DB="$USB/HybridOS/whdload_db.xml.bak"
if [ -f "$RETRO_DB" ] && [ -f "$HYB_DB" ]; then
  if [ ! -f "${RETRO_DB}.retro_orig" ]; then
    $b cp -f "$RETRO_DB" "${RETRO_DB}.retro_orig" 2>/dev/null || true
    $b cp -f "$HYB_DB" "$RETRO_DB" 2>/dev/null && say "whdload_db.xml upgraded (backup: whdload_db.xml.retro_orig)" || true
  fi
fi

if [ -f "$USB/HybridOS/covers_amiga.sqxz" ]; then
  $b mkdir -p /tmp/covers_amiga 2>/dev/null || true
  if $b mount -t squashfs -o loop,ro "$USB/HybridOS/covers_amiga.sqxz" /tmp/covers_amiga 2>/dev/null; then
    CNT="$($b ls /tmp/covers_amiga 2>/dev/null | $b wc -l)"
    say "covers_amiga.sqxz mounted ($CNT files)"
  else
    say "BLAD: nie udalo sie zamontowac covers_amiga.sqxz"
  fi
elif [ -f "$USB/Pandory/pandorythumbs.sqxz" ]; then
  $b mkdir -p /tmp/covers_amiga 2>/dev/null || true
  if $b mount -t squashfs -o loop,ro "$USB/Pandory/pandorythumbs.sqxz" /tmp/covers_amiga 2>/dev/null; then
    CNT="$($b ls /tmp/covers_amiga 2>/dev/null | $b wc -l)"
    say "optional Pandory/pandorythumbs.sqxz mounted ($CNT files)"
  fi
fi

if [ -f "$USB/HybridOS/carousel/launcher" ]; then
  $b cp -f "$USB/HybridOS/carousel/"* "$H/" 2>/dev/null || true
  $b chmod 755 "$H/launcher" 2>/dev/null || true
  while :; do
    say "start HybridOS v3 carousel (malifb + OpenGL ES)"
    save_log
    "$H/launcher" --here "$H" --mnt "$M" --menu "$menu" >>"$USB/HybridOS/carousel_stdout.log" 2>&1
    RC=$?
    say "HybridOS v3 carousel ended: $RC"
    save_log
    if [ "$RC" = "77" ] && [ -f "$USB/HybridOS/run_fb_launcher.sh" ]; then
      say "launch 64-bit Linux Desktop & Settings"
      save_log
      $b sh "$USB/HybridOS/run_fb_launcher.sh" >/tmp/hybridos_wb.log 2>&1 || true
      continue
    fi
    break
  done
else
  say "BLAD: brak HybridOS/carousel/launcher"
fi
