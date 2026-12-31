# Testy na żywym `THEA1200`, logi i Roadmap

[← Powrót do Home](Home.md)

## Potwierdzone na żywym `THEA1200`
- `EGL/GLESv2 OK: 1280x720, Mali-T720` + pad `Retro Games LTD THEGamepad`.
- Ekstraktor offline (`AGS`: `4 909`, `AMiNIMiga`: `1 459`, `AmigaVision`: `4 075`, `covers_ags.tar`: `4 251` okładek `.iff`).
- Automatyczna podmiana `whdload_db.xml` z zachowaniem oryginału `whdload_db.xml.retro_orig`.
- **Eon (The Black Lotus)** — pełny ekran, płynne działanie.
- **Astral Frontier – Solaris (AGA PL)** — `16–24 FPS` (`TURBO 1800 MHz`, `56–57 °C`).
- **9 Fingers**, **IK+ CD32** — uruchamiają się poprawnie.

## Do potwierdzenia (kandydat na `v0.0.2`)
*(Najnowsza binarka `launcher` `134 KB` została już przekompilowana w `localhost/thea1200-builder:bookworm-armhf` i wgrana na `HYBRIDOS64` wraz z poprawionymi 13 plikami `.cfg` w `Demos/`.)*

- Wygląd pigułek `X` / `MENU` pod górną belką na TV.
- Brak komunikatu `Assign: Unknown command` przy starcie z AmigaDOS (`DH0:C/Assign`).
- `Nah_Supersonic_AGA`, `Nah_Artillery_AGA`, `Mystic_LupusAnimus_AGA`, `Mystic_LupusReditus_AGA`, `VNom_Symbionyx_AGA` (`chipmem_size=4`, `kick40068_A4000.rom`, `z3mem_size=64`).
- `Loonies_BendBlitter_AGA` (`kick40068_A1200.rom`, zdrowy nagłówek `DOS\1`).
- `LastTrainToDanzigAGA` (`cpu_24bit_addressing=false`).
- Mapowanie pada `CD32` (`GUIDE = Play`) na `IK+ CD32` i `Banshee`.

## Planowane dalej
- Zrzuty ekranu `1280×720` w `README.md` i opisie Release `v0.0.2`.
- Opcjonalne wygładzone fonty TTF (`stb_truetype.h`, `MIT`).
- Sprawdzenie kompletności `AMiNIMiga.idx`.

## Diagnostyka i logi na USB
- **`HybridOS/hybridos_boot.log`** — start systemu, rozpakowanie `.gz`, podmiana `whdload_db.xml`.
- **`HybridOS/carousel_stdout.log`** — `EGL/GLESv2`, wykryty pad, liczba okładek/metadanych, uruchamiane `.slave`/`.hdf`, temperatura `TURBO 1800 MHz`.
- **`HybridOS/packs_detected.txt`** — raport ostatniego skanu USB.
