# Licencje i noty prawne — THEA1200 Hybrid OS

Główną licencją repozytorium **THEA1200 Hybrid OS** jest **MIT License** (zobacz [LICENSE](LICENSE)).

## 1. Pliki objęte licencją MIT (autorski kod projektu)
- `hybrid_os/launcher/gui/*.c` (`thea_fb_launcher.c`, `thea_launcher.c`, `thea_osd_daemon.c`, `fbshot.c`, `libthea_fb_present.c`)
- `hybrid_os/launcher/*.sh`, `hybrid_os/launcher/hybrid_launcher.py`
- `tools/*.py` (`convert_whdload_db.py`, `build_metadata_db.py`, `extract_ags_covers.py`, pozostałe narzędzia)
- Dokumentacja: `README.md`, `CHANGELOG.md`, `docs/*.md`

## 2. Wyjątki GPLv3 (tymczasowe, do przepisania na MIT)
- **`hybrid_os/launcher/hybridos_starter.c`** (`m68k`, `GPLv3`) — zmodyfikowana pochodna `starter.c` z projektu [`Alan-Mason/Amiga_Game_Manager`](https://github.com/Alan-Mason/Amiga_Game_Manager) (`v0.27`, licencja **GPLv3**). Zachowuje licencję **GPLv3**.
- **Poza repozytorium** (katalog lokalny `_stage/agm_hdf_build/`, ignorowany przez `.gitignore`):
  - `launcher_hybridos.c` i skompilowana binarka `HybridOS/carousel/launcher` — pochodna `launcher.c` z `Alan-Mason/Amiga_Game_Manager v0.27` (**GPLv3**). Przy ewentualnej publikacji binarnej należy dołączyć licencję GPLv3 oraz pełny kod źródłowy.

## 3. Pliki referencyjne i zasoby zewnętrzne
- `docs/pandory_ref/` — pliki referencyjne do celów analizy technicznej; nie są wymagane do działania **THEA1200 Hybrid OS v3**.
- Repozytorium **nie zawiera** Kickstartów, ROM-ów, archiwów `.hdf`, okładek, `AGM Data/` ani ciężkich obrazów Linuxa `.sqxz` — użytkownik generuje je lokalnie z własnych legalnych kopii za pomocą skryptów w `tools/`.
