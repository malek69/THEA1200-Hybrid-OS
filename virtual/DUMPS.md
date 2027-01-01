# Co jest w dumpach THEA1200 (analiza statyczna, 2027-01-01)

## Obrazy
| Plik | Zawartość |
|---|---|
| `dump_20260102_121839/nanda.img` (16 MB) | Android bootimg: jądro 3.10.65 aarch64 (9,5 MB) + ramdisk (2,7 MB, nieanalizowany) |
| `dump_20260102_102044/nandb.img` (447 MB) | rootfs ext2/ext4 bez journala, ok. 305 MB danych, Buildroot, glibc 2.41, userland 32-bit armhf |

Cmdline: `root=/dev/nandb init=/init mem=512M androidboot.hardware=sun50iw6p1` (Allwinner H6).

## Start systemu
`inittab` → `rcS`: montuje `/dev`, `/sys`, tworzy `/dev/mali`, ładuje `mali_kbase.ko` i `rgl-gpiokey.ko`, potem `S??*` → `S99skyline` (menu). Obok są `manhattan`, `privhelperd`, `amiberry`, `hudson`.

## Moduły jądra (`/lib/modules/3.10.65`)
- **`mali_kbase.ko`**: sterownik GPU ARM Mali Midgard, `r14p0-01rel0` (UK 10.6), z DVFS i zegarami sunxi.
- **`nand.ko`**: sterownik pamięci NAND Allwinnera (`nand_ioctl`, sysfs).
- **`rgl-gpiokey.ko`**: przycisk zasilania (Chris Smith). Z dezasemblacji i symboli:
  - platform driver dla `allwinner,sunxi-gpio-power-key`;
  - przerwanie GPIO + timer 5 ms (eliminacja drgań), zdarzenia w urządzeniu wejściowym `RGL Multi Function Power Button` (`rglkbd/input0`);
  - atrybuty sysfs; zapis `0` do `poweroff` kończy się `kernel_restart`;
  - miganie diodą przez `leds_blink_np`.

Moduły wymagają tego jądra i układu H6, więc w wirtualnej THEA1200 nie są ładowane.

## Systemy plików w jądrze
`vfat`/`msdos` (`fs/fat`), `exfat` (`fs/exfat-nofuse`), NTFS 2.1.30 tylko do odczytu, ext4, squashfs: wszystko wbudowane, bez osobnych modułów.
Pendrive jest montowany jako `vfat`: `noexec,noatime,codepage=437,iocharset=iso8859-1,shortname=mixed,errors=remount-ro`.
Czy `vfat` producenta różni się od zwykłego 3.10.65, **nie ustaliłem** (trzeba porównać dezasemblację z wanilią).
W dmesg są błędy `Directory bread failed` i „not properly unmounted” (`sdh1`).

## Stock Amiberry (`/usr/bin/amiberry`)
- Build Redquark, drzewo `amiberry-385c295b`.
- Biblioteki: SDL2, `libmalifb`, GLESv1, FLAC, mpg123, mpeg2, serialport, udev.
- Sprzęt: `/dev/disp` (zaobserwowane ioctl `0x0c 0x14 0x15 0x47 0x48`; `0x47/0x48` to prawdopodobnie ustawienie/odczyt warstwy obrazu), okno EGL fbdev, `/sys/class/thermal`.
- Własne opcje: `amiberry.gfx_scale`, `gfx_dynamic_safe_zone`, `force_jit`, `force_fpu_jit`, `ignore_gui`, `ignore_keycodes`, `joyport_allow_quit`, `joyport_hotbutton`, `playlist`, `disk_led_gpio`, `hdd_led_gpio`, `power_led_gpio`, `drawbridge_detect`.
- Modele: A500, A500P, A600, A600HD, A1200, A4000, A4000T, CD32, CD32FMV.
- Dodatki: `libcapsimage`, `libfloppybridge`, `whdboot`, komplet Kickstartów w `/usr/share/amiberry/kickstarts`.

## Testy obciążeniowe i optymalizacja
Tylko na prawdziwej konsoli (`hybrid_os/scripts/full_hw_bench.sh`, `cpu_bench_turbo.sh`). Wyniki z QEMU nic nie mówią o H6.
