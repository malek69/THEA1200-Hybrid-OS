# Changelog — THEA1200 Hybrid OS

Wszystkie istotne zmiany w projekcie (najnowsze na górze).

## [0.0.1] — 2026-12-31 (pierwsze wydanie 100% MIT)
### Najważniejsze
- **Całe repozytorium na czystej licencji `MIT`** (zero kodu `AGM`, zero `GPLv3`, `.git` = `3,7 MB`).
- **Własna natywna karuzela `hybrid_os/launcher/gui/hybridos_carousel.c`** (`62 KB` `armhf`, `GLIBC_2.34`):
  - `stb_image.h` (`MIT`/Public Domain) do dekodowania okładek PNG/JPEG z `/tmp/covers_amiga/`
  - `prepare_pack_slave()` do bezpośredniego uruchamiania pojedynczych `.slave` z paczek `AGS`/`AMiNIMiga`/`AmigaVision`
  - wielokrotne filtry (chip-tagi `AND`, do 8 naraz) + Panel Filtrów pod pada `THEGamepad` + Sortowanie w menu
  - przycisk **`Odswiez USB / przebuduj dane`** (`Menu` + `F5`) z zapisem `HybridOS/packs_detected.txt`
- **Własny boot-starter `hybrid_os/launcher/hybridos_starter.c`** (`m68k`, `MIT`).
- **Skrypty narzędziowe w `tools/`:** `convert_whdload_db.py`, `build_metadata_db.py`, `extract_ags_covers.py`.
- Pełna dokumentacja: `README.md`, `docs/WIKI.md`, `docs/ROADMAP.md`, `THIRD_PARTY_NOTICES.md`, `LICENSE`.

### Poprawki (w tej samej sesji)
- **Brak lat wydania w `metadata.db`:** parsowanie `<ReleaseYear>` z LaunchBox (`1 596` → **`9 865 / 9 894`**).
- **Okładki w paczkach (`AGS`, `AMiNIMiga`, `AmigaVision`):** `find_amiga_cover()` (`norm_key()` + `bsearch`).
- **Model emulatora dla `.hdf` `68040`/`68060`:** automatyczne `--model A4000` oraz poprawione `.cfg` dla 5 dem `68060`.
- **Ekstrakcja metadanych i okładek z `AGS/.AGS_Drive.hdf`:** `841` unikalnych dem + `3 240` nowych okładek PNG (razem `5 556` PNG lokalnie).

## [v2.0] — 2026-12-30
- Przepięcie `THEA1200_Hybrid_OS.adf` (`HybridOS/boot/run.sh`) na własną karuzelę `32-bit armhf` (`malifb` + OpenGL ES + `THEGamepad`), bez `AGM Data` i bez `Pandory`.
- Modułowe indeksy `PFS3`/`PDS3` generowane przez `fs-uae` (`AGS.idx`, `AMiNIMiga.idx`, `AmigaVision.idx` — `14 054` pozycji).
- Wyłączenie demona OSD podczas karuzeli i gier + `TURBO 1800 MHz` + `drop_caches=3` + `nice -10` (`AstralFrontier_Solaris_AGA_PL.hdf`: `16–24 FPS`).
- Zrzuty bezpieczeństwa eMMC (`backups/`) przeniesione do `.gitignore`.
