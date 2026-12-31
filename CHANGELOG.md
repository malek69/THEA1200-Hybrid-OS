# Changelog — THEA1200 Hybrid OS

Wszystkie istotne zmiany w projekcie (najnowsze na górze).

## [v3.0] — 2026-12-31
### Dodane
- **Wielokrotne filtry (chip-tagi `AND`, do 8 naraz)** w karuzeli + nowy **Panel Filtrów** (`MENU → Filtry (dodaj / usun)` oraz `F8`), w 100% obsługiwany padem `THEGamepad`.
- **Sortowanie wprost z menu** (`←/→` w `MENU`) oraz skrót `F9` usuwający ostatni filtr.
- Rozbijanie zapytań z wyszukiwarki (np. `demo 2024`) na osobne, niezależnie usuwalne chipy filtrów.
- **Przełącznik `Linux Desktop & Settings (64-bit)`** w menu (kod wyjścia `77` obsługiwany w pętli `hybrid_os/launcher/hybridos_boot_run.sh`).
- **Skrypty w `tools/` pod lekkie repo GitHub (~`3,5 MB`):**
  - `tools/convert_whdload_db.py` — konwersja `https://db.amiberry.com/whdload_db.json` → `whdload_db.xml` (schemat `THEA1200 Amiberry-Lite 5.8.10`, `True`/`False` + `<custom>`).
  - `tools/build_metadata_db.py` — generator `HybridOS/metadata.db` z `LaunchBox Metadata.zip` (`<ReleaseYear>`), `Demos/*.nfo` oraz `demozoo-export.sql.gz`.
  - `tools/extract_ags_covers.py` — ekstrakcja okładek `-1.iff` (dema i gry) z `AGS/.AGS_Drive.hdf` przez `fs-uae` (`ro` + `UAEQUIT`) i konwersja `IFF → PNG` przez `ffmpeg` do `covers_amiga.sqxz` (`gzip`).

### Naprawione
- **Brak lat wydania w `metadata.db`:** parsowanie `<ReleaseYear>` z LaunchBox (wcześniej `<ReleaseDate>`) podniosło pokrycie z `1 596 / 9 865` (`16%`) do **`9 865 / 9 894` (`99,7%`)**.
- **Okładki w paczkach (`AGS`, `AMiNIMiga`, `AmigaVision`):** zamiana `beside(acovers, ...)` na `find_amiga_cover()` (`norm_key()` + `bsearch`) dla `14 054` wpisów z `HybridOS/index/*.idx`.
- **Reset cache wyszukiwania (`g->key`)** w `read_note()`, gdy `.nfo` uzupełnia rok.
- **Formatowanie linii metadanych** w panelu szczegółów (`Rok: YYYY | Wydawca`).
- **Model emulatora dla `.hdf` `68040`/`68060`:** przekazywanie `--model A4000` zamiast wymuszonego `A1200R310`.
- **Konfiguracje `.cfg` dla 5 dem `68060`** (`Nah_Artillery_AGA`, `Nah_Supersonic_AGA`, `Mystic_LupusAnimus_AGA`, `Mystic_LupusReditus_AGA`, `VNom_Symbionyx_AGA`) przepisane na sprawdzony wzorzec `VectorDemos` (`fastmem_size=0`, `z3mem_size=32`, bez `fpu_model=68060`).
- **Ekstrakcja metadanych i okładek z `AGS/.AGS_Drive.hdf`:** `841` unikalnych dem (lata do `2026`, grupa, gatunek, `94` `AGA`) + **`3 240`** nowych okładek PNG (`901` dem + `2 339` gier, razem `5 556` PNG w lokalnym `covers_amiga.sqxz`).

## [v2.0] — 2026-12-30
- Przepięcie `THEA1200_Hybrid_OS.adf` (`HybridOS/boot/run.sh`) na własną karuzelę `32-bit armhf` (`malifb` + OpenGL ES + `THEGamepad`), bez `AGM Data` i bez `Pandory`.
- Modułowe indeksy `PFS3`/`PDS3` generowane przez `fs-uae` (`AGS.idx`, `AMiNIMiga.idx`, `AmigaVision.idx` — `14 054` pozycji).
- Wyłączenie demona OSD podczas karuzeli i gier + `TURBO 1800 MHz` + `drop_caches=3` + `nice -10` (`AstralFrontier_Solaris_AGA_PL.hdf`: `16–24 FPS`).
- Zrzuty bezpieczeństwa eMMC (`backups/`) przeniesione do `.gitignore`.
