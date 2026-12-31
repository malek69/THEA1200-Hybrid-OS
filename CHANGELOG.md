# Changelog — THEA1200 Hybrid OS

Wszystkie istotne zmiany w projekcie (najnowsze na górze). Pełna dokumentacja: [docs/WIKI.md](docs/WIKI.md).

## [Unreleased] — kandydat na `0.0.2`
### Do przekompilowania (`armhf`) i przetestowania na żywym `THEA1200`
- **Pamięć Zorro III (`cpu_24bit_addressing=false`):** odblokowanie `64 MB` Z3 RAM w `prepare_pack_slave()` i domyślnym profilu `.hdf` (naprawa `cant allocate expmem` / `not enough memory available`).
- **AmigaDOS (`DH0:C/Assign`):** jawne wywołania `DH0:C/Assign`, `DH0:C/Path`, `DH0:C/MakeDir` z `>NIL:` oraz `RAM:T` / `RAM:ENV` (naprawa `Assign: Unknown command`).
- **Auto-detekcja RDB (`RDSK`) dla `.hdf` bez `.cfg`:** `0,0,0,512` dla obrazów RDB, `32,1,2,512` dla zwykłej partycji + pewne ścieżki Kickstartów (`kick40068_A1200.rom` / `kick40068_A4000.rom`).
- **Jawne mapowanie pada `CD32 → THEGamepad`:** `manhattan.joyport1_is_default=false`, `A=Red`, `B=Blue`, `X=Green`, `Y=Yellow`, `L=RWD`, `R=FFW`, `GUIDE=Play`.
- **UI:** pigułki `X`/`MENU` pod górną belką, ukrycie roku `0` w panelu szczegółów, poprawki znaków i stopki kreatora pierwszego uruchomienia.
- **Dokumentacja:** konsolidacja wszystkich plików do jednego [docs/WIKI.md](docs/WIKI.md), usunięcie przestarzałych plików `docs/*.md` i katalogu `docs/pandory_ref/`.

## [0.0.1] — 2026-12-31 (prerelease, 100% MIT)
- Czysta licencja **`MIT`** w całym repozytorium (zero kodu `AGM`/`GPLv3`, zero ROM-ów, zero paczek gier).
- Natywna karuzela **`hybrid_os/launcher/gui/hybridos_carousel.c`** (`32-bit armhf`, `EGL/GLESv2` na `Mali-T720`, `~134 KB`, ring-cache 16 okładek, dekodery `stb_image.h` oraz `IFF/ILBM`).
- Pełna obsługa `Retro Games LTD THEGamepad` (krzyżak/osie/hat, `auto-repeat`, klawiatura ekranowa `SZUKAJ` z chipami filtrów `AND`, nowa górna belka z pigułkami `L/R`).
- Ekstraktor **100% offline** na `THEA1200` (szybki skan `0..Z`: `AGS`, `AMiNIMiga`, `AmigaVision`, `covers_ags.tar`).
- Bazy danych: `metadata.db` (`13 254` wpisów: `LaunchBox` + `AGS` + `Demozoo` + `Top200`) oraz `whdload_db.xml` (`11 454` gier) z automatycznym backupem `whdload_db.xml.retro_orig`.
- Własny boot-starter `hybrid_os/launcher/hybridos_starter.c` (`m68k`, `MIT`) i skrypt startowy `HybridOS/boot/run.sh`.
