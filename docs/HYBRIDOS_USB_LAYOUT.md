# Układ pendrive'a `HYBRIDOS` (Amiga + Linux, `v2.0`)

Pendrive `HYBRIDOS` (`FAT32`, `7,5 GB`, `TimeMachine` — zero zapisów na `/dev/nandb`) zawiera lekki, kompletny zestaw **Amiga + Linux** zajmujący tylko ok. `230 MB` (`~3%` pojemności).

## Katalog główny `/`
- `THEA1200_Hybrid_OS.hdf` + `.cfg` — nasz główny launcher Hybrid OS (startuje **Workbench 2.0** lub terminal).
- `w` — jednoliterowy skrót do szybkiego startu graficznego **Workbench 2.0**: `sh /run/media/usb/w`.
- `THEA1200/` — oficjalna paczka `WHDLoad 1.0.0` (`Kickstarts/`, `whdboot/`).
- `gamecontrollerdb.txt` — mapowania padów.
- `Demos/`, `Games/`, `Programs/` — miejsce na Twoje pliki `.hdf`, `.lha`, `.adf`.

## `HybridOS/` (w 100% nasze, `aarch64`)
- `thea_fb_launcher_aarch64` — natywny, statyczny **Workbench 2.0** na `/dev/fb0` (`1280×720@32bpp`, backbuffer w RAM, zero migania, obsługa pada i klawiatury, zrzuty ekranu `BMP` pod `P` / `L1` / `R1`).
- `thea1200_os.sqxz` (`400 KB`) — samodzielny obraz SquashFS 4.0 (`xz`, blok `128 KB`).
- `linux_tools.sh`, `cpu_profile.sh`, `cpu_bench_turbo.sh`, `run_all_tests.sh`, `turbo_boot.sh`, `init_hybrid.sh`, `runtime.conf`.
- `workbench_results.log` — historia pomiarów CPU/RAM/USB.
- `jpg/` — skonwertowane zrzuty ekranu z konsoli.

## `Pandory/` (minimalna baza `59 MB` + lekki zestaw `135 MB` Amiga/Linux)
- `.fs/pandory.sqxz` (`57 MB`) + `.fs/.Pandory Support.hdf` (`2 MB` RDB) — wymagana baza startowa.
- **Amiga:** `Amiberry` (Lite 5.9.6), `AmiberryFull` (8.5.0).
- **Demoscena / Audio:** `MilkyTracker` (MOD-tracker), `OpenCubic` (MOD-player).
- **Linux:** `Xfce Desktop`, `mpv` (media player), `Start Terminal (Linux)`.
- **Klasyczne retro:** `Hatari` (Atari ST), `Vice` (C64), `CrispyDoom` (DOOM).
