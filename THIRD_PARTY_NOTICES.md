# Licencje i noty prawne — THEA1200 Hybrid OS

Kod **THEA1200 Hybrid OS** jest objęty licencją **MIT** (zobacz [LICENSE](LICENSE)). Wyjątek: łata `hybrid_os/build/amiberry-lite-thea1200.patch` (zmiana w Amiberry-Lite) i tekst `GPL-3.0.txt` podlegają `GPL-3.0`.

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

## 2b. Emulatory w paczce wydania (GPL-3.0, tekst w `HybridOS/licenses/`)
- `HybridOS/amiberry_lite_mali_armhf` (FULL): Amiberry-Lite, https://github.com/BlitterStudio/amiberry-lite , commit `691aa6608c8e5c47f6e3ebf98bd79fa5a3276fef`, z łatą `amiberry-lite-thea1200.patch`.
- `HybridOS/thea_amiberry8_a53.sqxz` (060): Amiberry, https://github.com/BlitterStudio/amiberry , commit `e78cc762634b718f93f586c0a8ba76e329125bbf`, bez zmian w źródłach.
- Przepisy budowania: `hybrid_os/build/` w repozytorium.
- W obrazie 060 są też biblioteki z Debiana 12 (źródła: https://sources.debian.org/), SDL3 (zlib), FloppyBridge oraz CAPSimg (licencja SPS, tylko do użytku niekomercyjnego).
- `HybridOS/lib_armhf/` (poza `libhybvideo.so`): biblioteki z Ubuntu 20.04, na własnych licencjach; źródła: https://packages.ubuntu.com/focal/

## 3. Zasoby zewnętrzne (poza repozytorium)
- Repozytorium **nie zawiera** Kickstartów, ROM-ów, archiwów `.hdf`, okładek, `AGM Data/` ani ciężkich obrazów Linuxa `.sqxz` — użytkownik generuje je lokalnie z własnych legalnych kopii za pomocą skryptów w `tools/`.
- Lokalny katalog `_stage/` (ignorowany przez `.gitignore`) nie jest częścią repozytorium.
