# Architektura THEA1200 i analiza Pandory1200

## Stos warstw systemu THEA1200

- **Warstwa 0 (Sprzęt):** Allwinner H6 (`4× ARM Cortex-A53`, `GPU Mali-T720`, `512 MB RAM`, z czego `~471 MB` widoczne dla Linuxa, eMMC, USB, HDMI).
- **Warstwa 1 (Bootloader + Kernel):** U-Boot + jądro Linux (Sunxi / Allwinner H6) + `.dtb` + moduły `.ko` na eMMC. **Nietykane przez softmod z USB.**
- **Warstwa 2 (Fabryczny userspace):** PID 1 (`init`), frontend/karuzela `Manhattan`, fabryczny emulator Amiberry.
- **Warstwa 3 (Softmod z USB — tu stajemy!):** escape przez `C:host-rum-busybox` w `.hdf` daje pełne uprawnienia `root` w userspace i pozwala zamontować własny obraz `SquashFS 4.0 (xz, 128 KB)` z USB jako `chroot`.
- **Warstwa 4 (Gość AmigaOS / M68k):** `.hdf`, `.lha`, `.adf` uruchamiane w emulatorze.

## Ustalenia z analizy Pandory1200 na USB `AGS`

- **Mechanizm startu:** `S/Startup-Sequence` uruchamia `C:host-rum-busybox` → `S/pandory.sh` czyta `S/Pandory-Mode` (signature `PANDORY-HDF-MODE-1`) → `losetup -r` + `mount -t squashfs -o ro` na `Pandory/.fs/pandory.sqxz` (`57 MB`, `1157` inode'ów) → `pandory-hdf-session`.
- **Format aplikacji `.app`:** każda apka to samodzielny obraz **`SquashFS 4.0` (`xz`, blok `128 KB`)** montowany do `/tmp/pandory-app-mounts/<hash>/`:
  - `DarkPlaces.app` (`1,3 MB`, `18` inode'ów)
  - `Amiberry.app` (`9,7 MB`, `336` inode'ów) — `Amiberry-Lite 5.9.6`, **SDL2 `2.0.9`**, rezerwacja `16 MB` (`0xf5873000`)
  - `AmiberryFull.app` (`14,2 MB`, `61` inode'ów) — `Amiberry 8.5.0`, **SDL3 `3.4.20`**, `Pandory Mali framebuffer` (`1280×720 @ 50 Hz`), rezerwacja `472 MB` (`0x80000000`)
## Potwierdzone dane sprzętowe z `thea1200_sysinfo.txt` (THEA1200 `redquarksix`)

- **Architektura i SoC:** **64-bit `aarch64`** (`ARM Cortex-A53 rev 4`, `0x41/0xd03`, Allwinner H6 `sun50iw6`, `fp asimd aes pmull sha1 sha2 crc32 neon vfpv4`).
- **Kernel:** `Linux redquarksix 3.10.65 #1 SMP PREEMPT aarch64 GNU/Linux`.
- **Biblioteka C:** `glibc 2.31` (Buildroot 2020) — `/lib/libc.so.6 -> libc-2.31.so`.
- **CPU (`cpufreq`):**
  - `scaling_governor`: domyślnie **`performance`**.
  - `scaling_available_frequencies`: `480 648 816 888 1080 1320 1488 1800 MHz`.
  - `scaling_max_freq`: domyślnie **`1488 MHz`** (dostępny zapas do **`1800 MHz`** — +21%, do ostrożnego testu z kontrolą temperatury i przywracaniem `trap EXIT`).
- **Pamięć RAM:** `MemTotal: 482 768 kB` (`~471 MB`).
- **Grafika i GPU:** `/dev/fb0`, `/dev/mali`, `/dev/mali0` (`mali_kbase`, brak DRM/DRI).
- **Audio (ALSA):** `0 [sndhdmi]: sndhdmi` (wyjście przez HDMI).
- **Pamięć wewnętrzna:** `/dev/nandb` montowane jako **`ext4 ro`**.
- **Sieć i BT:** moduły jądra są już załadowane (`8821cu`, `8188eu`, `rtl8192cu`, `rt73usb`, `acx_mac80211`, `rtl8187`, `r8152`, `asix`, `ax88179_178a`, `cdc_ether`, `ipheth`, `btusb`, `rtk_btusb`). Bez wpiętego dongla widoczny tylko `lo`.
- **Obserwacja dot. Pandory1200:** w trakcie sesji desktopowej Pandory montuje aż ~24 obrazy `SquashFS` (`/dev/loop2`..`/dev/loop26`), co zjada cenny cache RAM przy `471 MB` — w lekkim trybie (`THEA1200_Hybrid_OS`, tylko **1 obraz SquashFS**) dostępne jest aż **381 MB RAM** (`90 MB` użyte / `125 MB` wolne / `257 MB` bufory).

## Wyniki testu ALL-IN-ONE (`thea1200_full_report.txt`)

- **Narzędzia w runtime:** `/bin/sh`, `/bin/ash`, `/bin/bash`, `/bin/busybox`, `/bin/fbset`, `/bin/yaft` (`TERM=yaft-256color`). Brak `python3`, `lua`, `mksquashfs`, `gcc`.
- **Biblioteki graficzne gotowe w runtime:**
  - `libEGL.so -> libmali.so`, `libGLESv2.so -> libmali.so` (`3.4 MB`)
  - `libSDL2-2.0.so.0.9.0` (`1.2 MB`) + `SDL2_image`, `SDL2_ttf`
  - `libSDL3.so.0.4.20` (`2.7 MB`) + `SDL3_image`
- **Framebuffer:** `/dev/fb0` **`1280×720p @ 32 bpp`** (`virtual_size=1280,1440`, podwójne buforowanie).
- **Temperatury (`thermal_zone0` CPU / `thermal_zone1` GPU):**
  - spoczynek: `57 °C` CPU / `56 °C` GPU
  - `1488 MHz` test: `57 → 59 °C`
  - `1800 MHz` test: `57 → 62 °C` (bezpiecznik 85 °C, `trap EXIT` przywrócił `1488000` / `performance`)
- **Zapis 16 MB:** RAM (`/tmp`) **`552.0 MB/s`**, USB (`/run/media/usb`) **`250.6 MB/s`**.
- **Sterowniki ładowane przez Pandory (Wi-Fi/BT):** m.in. Realtek `RTL8188EU`, `RTL8187`, `RTL8188CU/8192CU`, `RTL8811CU/8821CU`, `RTL8821CU` BT (`0bda:c820`), Ralink `RT73/RT2571W/RT2671`, Ethernet USB (`RTL8150/8152/8153`, `AX88179` itd.), USB-serial (`CH340`, `CP210x`, `PL2303`), MIDI, CD/DVD.
