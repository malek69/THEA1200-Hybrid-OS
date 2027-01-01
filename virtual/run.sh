#!/bin/sh
# Uruchamia wirtualna THEA1200 w oknie (X11/XWayland), bez roota i bez sieci.
#   sh virtual/run.sh carousel|stock|full|shell
#   USB=/sciezka/do/pendrive (domyslnie /run/media/$USER/HYBRIDOS64, montowany TYLKO do odczytu)
set -eu
V=$(cd "$(dirname "$0")" && pwd); W="$V/work"; R="$W/rootfs"; U=${VUSB:-$W/usb}
USB=${USB:-/run/media/$USER/HYBRIDOS64}
[ -x "$R/usr/bin/amiberry.real" ] || { echo "Najpierw: sh virtual/setup.sh"; exit 1; }
[ -d "$USB/HybridOS" ] || { echo "Brak $USB/HybridOS (ustaw USB=...)"; exit 1; }

# Wirtualny pendrive: male pliki to kopie (mozna je zmieniac), duze i katalogi gier to linki tylko do odczytu.
if [ ! -d "$U" ]; then
    mkdir -p "$U/HybridOS"
    for f in "$USB"/*; do n=$(basename "$f"); [ "$n" = HybridOS ] || ln -s "/mnt/realusb/$n" "$U/$n"; done
    for f in "$USB"/HybridOS/*; do
        n=$(basename "$f")
        case "$n" in
            carousel|index) cp -r "$f" "$U/HybridOS/$n" ;;
            *) if [ -f "$f" ] && [ "$(stat -c %s "$f")" -lt 20000000 ]; then cp "$f" "$U/HybridOS/$n"
               else ln -s "/mnt/realusb/HybridOS/$n" "$U/HybridOS/$n"; fi ;;
        esac
    done
fi

# Wspolny config: JIT wylaczony (cachesize=0), bo pod QEMU nie ma sensu i potrafi wywrocic emulator.
printf 'kickstart_rom_file=/usr/share/amiberry/kickstarts/kick40068.A1200\nchipset=aga\ncpu_model=68020\nchipmem_size=4\nuse_gui=no\ncachesize=0\n' > "$W/virt.uae"
L=/opt/virt/lib; FL=""
[ "${1:-}" = full ] && FL=/tmp/mnt/usb0/HybridOS/lib_armhf:
case "${1:-carousel}" in
    carousel) set -- /tmp/whdcar/launcher --here /tmp/whdcar --mnt /tmp/mnt ;;
    stock)    set -- /bin/sh /usr/bin/amiberry -G -f /tmp/virt.uae ;;
    full)     set -- /tmp/mnt/usb0/HybridOS/amiberry_lite_mali_armhf -G -f /tmp/virt.uae ;;
    shell)    set -- /bin/sh -i ;;
    *) echo "Uzycie: run.sh carousel|stock|full|shell"; exit 1 ;;
esac
case "$1" in /bin/sh) P=$1; shift; set -- /qemu-arm-static "$P" "$@" ;; *) set -- /qemu-arm-static "$@" ;; esac

# Jak boot/run.sh na konsoli: pelny busybox z pendrive na poczatku PATH (system konsoli nie ma np. sed).
B="$R/opt/bbin"; BB="$USB/HybridOS/boot/busybox"
if [ -f "$BB" ] && [ ! -e "$B/sed" ] && command -v qemu-aarch64-static >/dev/null 2>&1; then
    mkdir -p "$B"; cp "$BB" "$B/busybox"; chmod 755 "$B/busybox"
    for a in $(qemu-aarch64-static "$B/busybox" --list); do [ "$a" = busybox ] || ln -sf busybox "$B/$a"; done
fi

exec bwrap --die-with-parent --unshare-net \
    --bind "$R" / --dev /dev --proc /proc --tmpfs /tmp --tmpfs /run \
    --ro-bind /tmp/.X11-unix /tmp/.X11-unix \
    --ro-bind-try "${XAUTHORITY:-/nonexistent}" /tmp/.Xauthority \
    --ro-bind "$W/virt.uae" /tmp/virt.uae \
    --bind "$U" /tmp/mnt/usb0 --ro-bind "$USB" /mnt/realusb \
    --dir /tmp/whdcar --ro-bind "$USB/HybridOS/carousel/launcher" /tmp/whdcar/launcher \
    --clearenv --setenv PATH /opt/bbin:/bin:/usr/bin:/sbin:/usr/sbin --setenv HOME /tmp \
    --setenv DISPLAY "${DISPLAY:-:0}" --setenv XAUTHORITY /tmp/.Xauthority \
    --setenv HYBRIDOS_USB /tmp/mnt/usb0 \
    --setenv SDL_VIDEODRIVER x11 --setenv SDL_RENDER_DRIVER software --setenv SDL_AUDIODRIVER dummy \
    --setenv LIBGL_ALWAYS_SOFTWARE 1 --setenv __EGL_VENDOR_LIBRARY_DIRS /opt/virt/egl \
    --setenv LD_LIBRARY_PATH "$FL$L:/usr/lib:/lib" \
    --setenv LD_PRELOAD "$L/libSDL2-2.0.so.0" \
    "$@"
