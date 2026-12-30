# Roadmap THEA1200 Hybrid OS

Model działania: **TimeMachine (100% odwracalny softmod z USB)** — zero zapisu na eMMC, `SquashFS ro` + `tmpfs` w RAM.

## Zrealizowane (DONE)
- [x] Repo Git z bezpiecznym `.gitignore` (bez ROM-ów, sekretów, binarek i dużych obrazów).
- [x] Referencyjne pliki Pandory zarchiwizowane w `docs/pandory_ref/`.
- [x] Pełna diagnostyka sprzętu THEA1200 (`aarch64 Cortex-A53`, `sun50iw6`, `Linux 3.10.65`, `glibc 2.31`, `471 MB RAM`, `Mali-T720`, `SDL2/SDL3`, `1280×720@32bpp`, `1488/1800 MHz`, `57–62 °C`, `381 MB` dostępnego RAM w lekkim trybie).
- [x] Test szybkości: RAM `552 MB/s`, USB `250.6 MB/s`.
- [x] Lekki launcher tekstowy Workbench 0.2 w czystym POSIX `sh` (`< 1 MB RAM`, zero zależności).
- [x] Zestaw narzędzi linuksowych `hybrid_os/tools/linux_tools.sh`.
- [x] Bezpieczny profil CPU `hybrid_os/scripts/cpu_profile.sh` (domyślnie `1488 MHz`, opcjonalne `1800 MHz` z limitem `85 °C`).
- [x] Graficzny launcher **SDL2 `1280×720`** z obsługą pada (`hybrid_os/launcher/gui/thea_launcher.c`, wbudowany font `5×7`, skompilowany na hosta bez warningów).
- [x] Generator samodzielnego obrazu `thea1200_os.sqxz` (bez Pandory) + obsługa `python3` (`_stage/python3_aarch64/`) + główny skrypt `hybrid_os/build_all.sh`.

## Następne kroki (NEXT)
1. **Zainstalować na PC:** `sudo pacman -S squashfs-tools aarch64-linux-gnu-gcc` (wymagane do cross-kompilacji `thea_launcher_aarch64` i spakowania `releases/thea1200_os.sqxz`).
2. **Dodać odchudzony `python3` pod `aarch64`** (`glibc <= 2.31`, wycięte `test/`, `tkinter/`, `idlelib/`, `ensurepip/`) do `_stage/python3_aarch64/`.
3. **Złożyć i przetestować samodzielny `releases/thea1200_os.sqxz`** (całkowicie bez zależności od `Pandory/.fs/pandory.sqxz`).
4. **Podpiąć uruchamianie gier/dem (`.hdf` / `.app` / `.sqxz`) bezpośrednio z graficznego launchera SDL2.**
5. **Opcjonalny tryb Turbo (`1800 MHz`)** z dłuższym testem obciążeniowym i logiem temperatur pod grami.
