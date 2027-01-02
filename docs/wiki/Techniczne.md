# Architektura, struktura i techniczne

[← Powrót do Home](Home.md) • [Dane techniczne i testy →](THEA1200-dane-techniczne.md)

## 1. Architektura `TimeMachine` i startu
- Wszystko działa z pendrive'a USB (`HYBRIDOS64`) — **zero zapisów na eMMC** (`/dev/nandb`).
- Łańcuch startu: oficjalna paczka `THEA1200 WHDLoad` uruchamia `AutoStart_HybridOS.adf` → `HybridOS/boot/run.sh` → `start.sh` → karuzela `HybridOS/carousel/launcher` (`32-bit armhf`, `EGL/GLESv2` na `Mali-T720`).
- **Ekstraktor 100% offline:** szybki skan `0..Z` na konsoli (`AGS`, `AMiNIMiga`, `AmigaVision`, `covers_ags.tar` z okładkami `.iff`).
- **Priorytety konfiguracji (od najniższej):** baza `THEA1200` / paczka / `whdload_db.xml` → `HybridOS/db_overrides.tsv` → `HybridOS/format_defaults.tsv` → `HybridOS/game_profiles.tsv` → zabezpieczenia `launch_item()` (`stock_fix()` usuwa `cycle_exact` i ucina `Z3` do `32 MB` dla `STOCK`).

## 2. Najważniejsze pułapki starego systemu
- **`Linux 3.10.65` + `glibc`:** binarki `armhf` budujemy w kontenerze `localhost/thea1200-builder:focal-armhf` (`-O3 -mcpu=cortex-a53 -mfpu=neon-fp-armv8 -U_TIME_BITS -U_FILE_OFFSET_BITS`).
- **`exFAT` z `noexec`:** karuzela kopiuje `FULL` do `/tmp/hyb_amiberry_full` i automatycznie odświeża po zmianie `st_size + st_mtime` (`/tmp/hyb_amiberry_full.ver`).
- **Brak `Xorg`/`Wayland`:** `FULL` używa `LD_PRELOAD=libhybvideo.so` (render `EGL/GLESv2` wprost na `Mali-T720`); `060` używa `libthea_fb060.so` (`/dev/fb0`).
- **`AmigaDOS`:** w skryptach jawne ścieżki `DH0:C/Assign`, `DH2:C/Execute`, `Assign T: RAM:` oraz `HBUnprot` (`hbunprot.s` przywraca `RWED` dla obrazów TBL).
- **Brak `sed` w systemie konsoli:** na początku `PATH` wstawiany jest `HybridOS/boot/busybox`.
- **RDB vs `DOS\1`:** automatyczna detekcja `RDSK` dla `.hdf`.

## 3. Struktura repozytorium i USB
```text
THEA1200-Hybrid-OS/
├── VERSION, README.md, CHANGELOG.md, JAK_URUCHOMIC.md, THIRD_PARTY_NOTICES.md
├── docs/wiki/                ← 6 modułów dokumentacji + img/
├── hybrid_os/
│   ├── build/                ← łaty Amiberry-Lite (thea1200, saves, jit, beamcon), Containerfile, jitbench.s
│   └── launcher/             ← run060.sh, hbunprot.s, boot scripts, gui/ (karuzela, edytor, hybvideo, fb060)
├── tools/                    ← build_release.sh, build_metadata_db.py, convert_whdload_db.py, karuzela_pc.sh
└── virtual/                  ← wirtualna THEA1200 (qemu-arm + bwrap + libfakemali.so)
```
Układ pendrive'a `HYBRIDOS64`:
```text
HYBRIDOS64/
├── THEA1200/                 ← oficjalna paczka WHDLoad (Kickstarts, whdboot)
├── Games/, Demos/, WHDLoad/  ← Twoje gry i dema (.hdf, .adf, .lha + .cfg)
└── HybridOS/
    ├── boot/, carousel/, index/, covers/, saves/, 060/
    ├── lib_armhf/, lib_aarch64/, licenses/
    ├── amiberry_lite_mali_armhf, thea_amiberry8_a53.sqxz, run060.sh
    └── game_profiles.tsv, format_defaults.tsv, db_overrides.tsv, emu_mode.txt
```

## 4. Build i opcjonalny 64-bitowy Linux (`aarch64`)
- **Paczki wydania (`ZIP` + `_aktualizacja.zip`):** `tools/build_release.sh` (automatycznie dołącza `GPL-3.0.txt` i wszystkie 4 łaty `amiberry-lite-thea1200*.patch` do `HybridOS/licenses/`).
- **Wirtualne testy na PC:** `sh virtual/setup.sh` i `sh virtual/run.sh carousel|full|stock|shell` (szczegóły: [virtual/README.md](../../virtual/README.md)).
- **Opcjonalne moduły `aarch64` (`.sqxz` w `hybrid_os/build/`):** `build_desktop_a53.sh`, `build_dev_cli_a53.sh`, `build_media_a53.sh`, `build_amiberry8_thea.sh` (wszystkie działają z USB w RAM/overlay).
