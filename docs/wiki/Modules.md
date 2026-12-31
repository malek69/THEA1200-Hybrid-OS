# Moduły i użyte technologie

[← Powrót do Home](Home.md)

## Opis wszystkich modułów

### `hybrid_os/launcher/` — start i główna karuzela
| Plik | Rola |
|---|---|
| `gui/hybridos_carousel.c` | Główna karuzela `32-bit armhf` (`EGL/GLESv2`, `100% MIT`): lista, okładki, filtry `AND`, klawiatura `SZUKAJ`, ekstraktor offline, uruchamianie `Amiberry-Lite`. |
| `gui/stb_image.h` | Jednopikowy dekoder PNG/JPEG/BMP (`MIT` / Public Domain). |
| `gui/fbshot.c` | Narzędzie do zrzutów ekranu z framebuffer (diagnostyka). |
| `gui/libthea_fb_present.c` | Pomocniczy blitter fbdev. |
| `gui/thea_fb_launcher.c` / `thea_launcher.c` | Wcześniejsze wersje launchera (fbdev / CLI). |
| `gui/thea_osd_daemon.c` | Opcjonalny daemon OSD (wyłączany w karuzeli, aby nie kolidował z `malifb`). |
| `hybridos_boot_run.sh` | Główny skrypt startowy na USB (`HybridOS/boot/run.sh`). |
| `hybridos_boot_start.sh` | Etap inicjalizacji startu z dyskietki `.adf`. |
| `hybridos_starter.c` | Własny boot-starter `m68k` (`MIT`). |
| `smart_amiga_launch.sh` | Pomocniczy launcher profili Amiberry. |
| `build_launcher_hdf.sh` / `build_standalone_hdf.sh` | Budowanie obrazów startowych. |
| `autostart.*` / `menu.sh` | Konfiguracja i menu trybu tekstowego / Linux. |

### `hybrid_os/build/` — budowanie pakietów (`Podman` / `Docker`)
| Plik | Rola |
|---|---|
| `Containerfile.amiberry_mali_armhf` | Kontener `armhf` pod `malifb`. |
| `Containerfile.amiberry_a53` / `amiberry8_a53` | Kontenery pod eksperymentalne Amiberry 64-bit. |
| `build_desktop_a53.sh` | Budowanie `thea_desktop_a53.sqxz` (Debian Bullseye `arm64`). |
| `build_dev_cli_a53.sh` | Budowanie `thea_dev_a53.sqxz` (Debian Bookworm `arm64`). |
| `build_media_a53.sh` | Budowanie `thea_media_a53.sqxz` (Debian Bookworm `arm64`). |
| `thea_sdl3_fb_present.c` | Prezentacja obrazu SDL3 na `/dev/fb0`. |

### `hybrid_os/scripts/` — sprzęt i diagnostyka na `THEA1200`
- `fast_boot_opt.sh`, `turbo_boot.sh`, `enable_zram.sh`, `tune_kernel.sh` — optymalizacja RAM, CPU i startu.
- `load_mt7601u.sh` — opcjonalny sterownik Wi-Fi USB (`MT7601U`).
- `dump_system.sh` — bezpieczny backup eMMC do `backups/` (tylko odczyt, poza git).
- `compare_amiberry.sh`, `compare_mali.sh`, `cpu_bench_turbo.sh`, `cpu_profile.sh`, `full_hw_bench.sh` — testy wydajności.

### `hybrid_os/squashfs/`, `hybrid_os/tools/`, `hybrid_os/sysprobe/`
- `squashfs/` — `build_os_sqxz.sh`, `init_hybrid.sh`, `runtime.conf`, `rootfs_packages_aarch64.txt`.
- `tools/` — `make_pfs3_indexer.sh`, skrypty indeksowania `AGS` / `AMiNIMiga`, `linux_tools.sh`.
- `sysprobe/` — sonda diagnostyczna `THEA1200` (CPU, RAM, GPU, partycje).

### `tools/` — narzędzia offline PC (`Python 3`)
| Skrypt | Rola |
|---|---|
| `convert_whdload_db.py` | Konwersja `whdload_db.json` → schemat `THEA1200` XML (`11 454` gier). |
| `build_metadata_db.py` | Budowanie `metadata.db` (`LaunchBox` + `AGS` + `Demozoo` + `Demos/*.nfo`). |
| `extract_ags_covers.py` | Ekstrakcja okładek i metadanych z `AGS/.AGS_Drive.hdf`. |
| `build_quake.py` / `quake_bsp_conv.py` | Budowanie testowego dema `Quake Aura3D AGA`. |

### `engine/`, `src/`, `data/`
- Autorski silnik 3D **`Aura3D`** w asemblerze **`m68k`** oraz zasoby dema `Quake Aura3D AGA`.

## Jakie rzeczy zostały użyte i po co

| Technologia / komponent | Po co jest użyte |
|---|---|
| **C (`32-bit armhf`, `-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4`)** | Natywna karuzela (`~134 KB`) — minimalne zużycie RAM na `471 MB` i szybki start. |
| **`EGL` + `GLESv2` (`dlopen`)** | Sprzętowy backend graficzny pod `malifb` / `Mali-T720` (unika `SIGSEGV 139` z `SDL_CreateRenderer`). |
| **`SDL2` (input / eventy)** | Obsługa `THEGamepad` (D-pad, osie, `HAT`, fallback `Joystick`, `auto-repeat`) i `SDL_WaitEventTimeout`. |
| **`stb_image.h` (`MIT`/PD)** | Lekki dekoder PNG/JPEG/BMP bez ciężkich bibliotek zewnętrznych. |
| **Własny dekoder `IFF/ILBM` (`MIT`)** | Natywne czytanie amigowych okładek `.iff` prosto z paczki `AGS` (zero `ffmpeg`). |
| **`AmigaDOS` (`DH0:C/Assign`, `List`, `Execute`, `Resident Copy PURE`, `AmiQuit`)** | Ekstraktor 100% offline na samym `THEA1200`. |
| **`Redquark Amiberry-Lite`** | Wbudowany emulator Amigi na `THEA1200` uruchamiany przez `--model` i `--config-overlay`. |
| **`Python 3`** | Skrypty konwersji baz `metadata.db` i `whdload_db.xml` offline na PC. |
| **`SquashFS` (`.sqxz`)** | Opcjonalne moduły 64-bit Linux i opcjonalny montaż okładek `covers_amiga.sqxz` (`ro`). |
| **`Containerfile` (Podman/Docker)** | Powtarzalna cross-kompilacja `armhf` (`localhost/thea1200-builder:bookworm-armhf`) i paczek `aarch64`. |
| **Licencja `MIT`** | Zero kodu `AGM`/`GPLv3`, zero ROM-ów i zero paczek gier w repozytorium. |
