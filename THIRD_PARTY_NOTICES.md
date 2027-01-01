# Licencje i noty prawne — THEA1200 Hybrid OS

Całe repozytorium **THEA1200 Hybrid OS** jest objęte czystą licencją **MIT License** (zobacz [LICENSE](LICENSE)) — **zero kodu GPLv3 w repozytorium**.

## 1. Autorski kod projektu (MIT)
- `hybrid_os/launcher/gui/hybridos_carousel.c` — własna natywna karuzela (`32-bit armhf`, `SDL2` + `malifb` + `THEGamepad`, wielokrotne filtry `AND`, skanowanie USB, `prepare_pack_slave()`).
- `hybrid_os/launcher/hybridos_starter.c` — minimalny własny boot-starter (`m68k`, `MIT`).
- `hybrid_os/launcher/gui/*.c` (`thea_fb_launcher.c`, `thea_launcher.c`, `thea_osd_daemon.c`, `fbshot.c`, `libthea_fb_present.c`).
- `hybrid_os/launcher/*.sh`, `hybrid_os/launcher/hybrid_launcher.py`.
- `tools/*.py` (`convert_whdload_db.py`, `build_metadata_db.py`, `extract_ags_covers.py` i pozostałe narzędzia).
- Dokumentacja: `README.md`, `CHANGELOG.md`, `docs/*.md`.

## 2. Biblioteki zewnętrzne (kompatybilne z MIT)
- `hybrid_os/launcher/gui/stb_image.h` — autor: Sean Barrett (`nothings/stb`), licencja **MIT / Public Domain (Unlicense)**.

## 2a. Dane i programy w paczce wydania (nie są objęte MIT)
- `HybridOS/metadata.db.gz` — opisy zebrane z LaunchBox, AGS i Demozoo; prawa i warunki rozpowszechniania należą do tych źródeł.
- `HybridOS/whdload_db.xml.gz` — baza WHDLoad z projektu Amiberry (BlitterStudio).
- `HybridOS/boot/busybox` — BusyBox, licencja GPLv2, źródła: https://busybox.net/downloads/

## 3. Zasoby zewnętrzne (poza repozytorium)
- Repozytorium **nie zawiera** Kickstartów, ROM-ów, archiwów `.hdf`, okładek, `AGM Data/` ani ciężkich obrazów Linuxa `.sqxz` — użytkownik generuje je lokalnie z własnych legalnych kopii za pomocą skryptów w `tools/`.
- Lokalny katalog `_stage/` (ignorowany przez `.gitignore`) nie jest częścią repozytorium.
