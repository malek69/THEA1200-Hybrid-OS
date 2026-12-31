# Roadmap — THEA1200 Hybrid OS

Zasada nadrzędna: **TimeMachine (100% z USB, zero zapisów na eMMC)**.

## Zrealizowane (DONE)
- [x] Diagnostyka sprzętu THEA1200 (`Allwinner H6`, `4× Cortex-A53`, `471 MB RAM`, `Mali-T720`, `Linux 3.10.65`).
- [x] Własny start `THEA1200_Hybrid_OS.adf` (bez `AGM Data` i bez `Pandory`).
- [x] Natywna karuzela `32-bit armhf` (`malifb` + OpenGL ES + `THEGamepad`, `199 KB`, `GLIBC_2.34`).
- [x] Modułowe indeksy `PFS3`/`PDS3` (`AGS.idx`: `4 923`, `AMiNIMiga.idx`: `4 759`, `AmigaVision.idx`: `4 372` = `14 054` pozycji).
- [x] Wielokrotne filtry (chip-tagi `AND`, do 8 naraz) + **Panel Filtrów** pod pada `THEGamepad` + **Sortowanie** w menu.
- [x] Przełącznik `Linux Desktop & Settings (64-bit)` (kod wyjścia `77`).
- [x] Skrypty pod lekkie repo GitHub (~`3,5 MB`): `convert_whdload_db.py`, `build_metadata_db.py`, `extract_ags_covers.py`.
- [x] Baza `whdload_db.xml` (`11 454` gier z `db.amiberry.com/whdload_db.json`) i `metadata.db` (`10 766` wpisów z `LaunchBox` + `AGS` + `Demozoo` + `Demos/`).
- [x] `covers_amiga.sqxz` (`5 556` PNG w tym `901` okładek dem i `2 339` gier wyciągniętych z `AGS/.AGS_Drive.hdf`).
- [x] Tryb `TURBO 1800 MHz` + `drop_caches=3` + `nice -10` (`AstralFrontier_Solaris_AGA_PL.hdf`: `16–24 FPS`).

## W trakcie / Do przetestowania na żywym THEA1200
- [ ] Potwierdzić start 5 dem `68060` (`Nah_Artillery_AGA`, `Nah_Supersonic_AGA`, `Mystic_*`, `VNom_Symbionyx_AGA`) po przepisaniu `.cfg` na wzorzec `VectorDemos`.
- [ ] Potwierdzić wizualnie okładki `find_amiga_cover()` w zakładkach `AGS` / `AMiNIMiga` / `AmigaVision`.
- [ ] Potwierdzić wyniki filtrów `Demo + 2024` / `Demo + AGA + 90s` po scaleniu `AGS` + `Demozoo`.

## Następne kroki (NEXT)
- [ ] Wydzielenie opcjonalnych paczek 64-bitowego Linuxa (`thea_desktop_a53.sqxz`, `thea_media_a53.sqxz`, `thea_dev_a53.sqxz`, `thea_amiberry8_a53.sqxz`) do **GitHub Releases**.
- [ ] Opcjonalna kompresja/zmniejszenie `covers_amiga.sqxz` (`168 MB` → docelowo `~30–50 MB`).
- [ ] Wyciągnięcie ręcznych profili per gra ze skryptów wewnątrz `AmigaVision.hdf`.
- [ ] Presety filtrów użytkownika w pliku `HybridOS/filters.txt` (`Nazwa=tag1,tag2`).
- [ ] Pełne oddzielenie UI (`hybridos_ui.c`) od bazowego kodu karuzeli.
- [ ] Integracja dodatkowych okładek (np. z paczek `OpenRetro`).
