# Opcjonalny 64-bitowy Linux (`aarch64`)

[← Powrót do Home](Home.md)

Do samej Amigi pakiety 64-bitowe **nie są potrzebne** (Wi-Fi, Bluetooth i pady USB obsługuje jądro `Linux 3.10.65`, więc działają również w trybie `32-bit armhf`).

Każdy obraz to moduł **SquashFS 4.0 (`xz`)** uruchamiany **wyłącznie z USB (`TimeMachine`, zero zapisów na eMMC)** i montowany tylko do odczytu (`ro`).

## Jak przełączyć się z karuzeli
Wybierz **`MENU → Linux Desktop & Settings (64-bit)`**. Karuzela zamyka się kodem wyjścia **`77`**, a skrypt `HybridOS/boot/run.sh` uruchamia dostępny moduł Linuxa.

## Dostępne obrazy `.sqxz`

| Plik `.sqxz` | Rozmiar | Baza | Zawartość i zastosowanie |
|---|---|---|---|
| **`thea1200_os.sqxz`** | `~1,7 MB` | `aarch64` | Minimalny bazowy userland (`busybox_aarch64`, skrypty startowe) pod moduły 64-bit. |
| **`thea_desktop_a53.sqxz`** | `~30 MB` | Debian Bullseye `arm64` (`glibc 2.31`) | Ultralekki pulpit graficzny: **`Xorg`** (`fbdev` `/dev/fb0` `1280×720@32bpp`), **`JWM`** (`~2 MB` RAM), przeglądarki **`Dillo`** i **`Links2`**, **`mc`**, **`htop`**, **`nano`**, **`xterm`**. |
| **`thea_dev_a53.sqxz`** | `~51 MB` | Debian Bookworm `arm64` (`glibc 2.36`) | Zestaw narzędzi CLI/dev: **`btop`**, **`micro`**, **`neovim`**, **`tmux`**, **`git`**, **`openssh-client`**, **`curl`**, **`jq`**, **`ripgrep`**, **`fd`**, **`fzf`**, **`bat`**, **`python3`**. |
| **`thea_media_a53.sqxz`** | `~177 MB` | Debian Bookworm `arm64` (`glibc 2.36`) | Pełniejszy pulpit + multimedia: **`Xorg`**, **`JWM`**, **`pcmanfm`**, **`geany`**, **`netsurf-gtk`**, **`feh`**, **`mpv`**, **`openmpt123`** (moduły Amigi `.mod`/`.xm`/`.it`), **`x11vnc`**, **`mc`**, **`htop`**, **`nano`**. |
| **`thea_amiberry8_a53.sqxz`** | `~19 MB` | `aarch64` | Opcjonalny, eksperymentalny **Amiberry 8 (64-bit)** (software — znacznie wolniejszy od wbudowanego `32-bit armhf` z `malifb`). |
| **`thea_amiberry_a53.sqxz`** | `~9,7 MB` | `aarch64` | Starszy wariant Amiberry 64-bit do testów porównawczych. |

## Skrypty budowania (`hybrid_os/build/`)
- `build_desktop_a53.sh` → `thea_desktop_a53.sqxz`
- `build_dev_cli_a53.sh` → `thea_dev_a53.sqxz`
- `build_media_a53.sh` → `thea_media_a53.sqxz`
- `build_amiberry_aarch64.sh` → `thea_amiberry8_a53.sqxz` / `thea_amiberry_a53.sqxz`
