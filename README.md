# THEA1200 Hybrid OS v3

**Lekki, odwracalny softmod z USB dla konsoli THEA1200 (`Allwinner H6`, `4× Cortex-A53`, `471 MB RAM`, `Mali-T720`, `Linux 3.10.65`).**

> **100% bezpiecznie (zasada TimeMachine):** zero zapisów na eMMC konsoli. Po wyjęciu pendrive'a THEA1200 wraca do stanu fabrycznego. **Zero Pandory**, **zero ROM-ów** i **zero paczek gier** w repozytorium.

---

## Najważniejsze funkcje

- **Własny start z USB:** `Media Access` → `THEA1200_Hybrid_OS.adf` (`HybridOS/boot/run.sh`).
- **Natywna karuzela w stylu `AGS` (`32-bit armhf`, `malifb` + OpenGL ES, `199 KB`):**
  - Widok `LIST` (domyślny), `CAROUSEL`, `TILES` + ciemny motyw `GRID` (`Amiga Cyan`).
  - **Wielokrotne filtry (chip-tagi `AND`, do 8 naraz):** łączysz np. `[Demo] + [AGA] + [2024]` lub `[Game] + [A1200] + [1993]`.
  - **100% obsługi z pada `THEGamepad`:**
    - `↑/↓`: wybór • `←/→`: skok o stronę (`±13`) • `L/R`: zakładka (`All | Fav | Games | Demos | Apps | Sys | WHD | ADF | HDF`)
    - `A`: start (przytrzymanie: ustawienia gry) • `Y`: Ulubione • `X`: wyszukiwarka (rozbija wpis na osobne filtry, np. `demo 2024`)
    - `MENU` (`START`): Menu główne → **`Filtry (dodaj / usun)`**, **`Sortowanie`** (`←/→`), **`Linux Desktop & Settings (64-bit)`** (kod wyjścia `77`)
- **Modułowe indeksy paczek (`HybridOS/index/*.idx`):** ładują się **tylko**, jeśli dana paczka jest na USB (`AGS`, `AMiNIMiga`, `AmigaVision`).
- **Tryb Turbo pod gry i dema:** `1800 MHz` (`performance`) + `drop_caches=3` + `nice -10` podczas uruchamiania `HDF`/paczek, powrót do `1488 MHz` po wyjściu.
- **Opcjonalny 64-bitowy Linux `aarch64`:** `thea_desktop_a53.sqxz`, `thea_media_a53.sqxz`, `thea_dev_a53.sqxz`, `thea_amiberry8_a53.sqxz` (nieobciążające repo — do pobrania opcjonalnie z Releases).

---

## Instalacja na USB i gdzie wrzucać paczki

```text
USB:/
├── THEA1200_Hybrid_OS.adf          ← start z Media Access
├── THEA1200_Hybrid_OS.cfg
├── HybridOS/                       ← rozpakowane z THEA1200_Hybrid_OS_v0.0.1.zip
│   ├── boot/run.sh
│   ├── carousel/launcher
│   ├── metadata.db.gz              ← rozpakuje się samo przy 1. starcie
│   ├── whdload_db.xml.gz           ← rozpakuje się samo + podmieni starą bazę Retro
│   ├── index/                      ← wygeneruje się samo offline na THEA1200
│   ├── covers_ags.tar              ← wygeneruje się samo offline z AGS
│   └── favourites.txt              ← Twoje ulubione (nietknięte przy aktualizacjach)
│
├── THEA1200/                       ← oficjalna paczka WHDLoad od Retro Games Ltd.
│
├── AGS/                            ← opcjonalnie (Amiga Game Selector)
│   └── Amiga Game Selector.cfg
├── AMiNIMiga/                      ← opcjonalnie (AMiNIMiga)
│   └── AMiNIMiga-v212FH(TheA1200).cfg
├── AmigaVision/                    ← opcjonalnie (AmigaVision)
│   └── AmigaVision.cfg
│
├── Demos/                          ← luźne .hdf / .adf / .lha (+ opcjonalne .cfg/.nfo)
├── Games/                          ← luźne gry
├── WHDLoad/                        ← luźne .lha
├── ADF/                            ← luźne .adf
├── Programs/                       ← programy / użytki
└── Covers/                         ← opcjonalne własne okładki (.png / .jpg / .iff)
```

1. Wrzuć na USB oficjalną paczkę **`THEA1200`** od Retro Games Ltd.
2. Rozpakuj **`THEA1200_Hybrid_OS_v0.0.1.zip`** prosto do katalogu głównego USB.
3. Opcjonalnie wrzuć swoje paczki (**`AGS`**, **`AMiNIMiga`**, **`AmigaVision`**).
4. Na THEA1200 wybierz `Media Access` → **`THEA1200_Hybrid_OS.adf`** — przy pierwszym starcie otworzy się **Kreator pierwszego uruchomienia**.

---

## Lekkie repozytorium — dane i okładki generujesz z własnych paczek

Repozytorium ma ok. **`3,5 MB`** — nie zawiera okładek, Kickstartów, `.hdf` ani ciężkich obrazów Linuxa. Wszystko budujesz lokalnie skryptami z `tools/`:

### 1. Aktualna baza sprzętowa pod `Amiberry-Lite` (`whdload_db.xml`)
```bash
python3 tools/convert_whdload_db.py --out /ścieżka/do/USB/THEA1200/whdboot/game-data/whdload_db.xml
```
Pobiera najnowszy `https://db.amiberry.com/whdload_db.json` i konwertuje go 1:1 do schematu `THEA1200 Amiberry-Lite 5.8.10` (`True`/`False` + `<custom>`).

### 2. Baza metadanych (`HybridOS/metadata.db` — rok, gatunek, wydawca/grupa, opis)
```bash
python3 tools/build_metadata_db.py \
  --launchbox Metadata.zip \
  --nfo-dir /ścieżka/do/USB/Demos \
  --demozoo demozoo-export.sql.gz \
  --idx AGS.idx AMiNIMiga.idx AmigaVision.idx \
  --out /ścieżka/do/USB/HybridOS/metadata.db
```

### 3. Okładki prosto z paczki `AGS` (`HybridOS/covers_amiga.sqxz`)
```bash
python3 tools/extract_ags_covers.py \
  --ags-dir /ścieżka/do/USB/AGS \
  --kickstart /ścieżka/do/kick40068.A1200 \
  --out /ścieżka/do/USB/HybridOS/covers_amiga.sqxz
```
Czyta `.AGS_Drive.hdf` w trybie **read-only** przez `fs-uae` (z automatycznym `UAEQUIT`), konwertuje `-1.iff → PNG` przez `ffmpeg` i pakuje do `squashfs` (`gzip`, zgodny z `Linux 3.10.65`).

---

## Dokumentacja

- [docs/WIKI.md](docs/WIKI.md) — przewodnik użytkownika (układ USB, bazy, filtry, pad, rozwiązywanie problemów)
- [docs/ROADMAP.md](docs/ROADMAP.md) — status prac i kolejne kroki
- [CHANGELOG.md](CHANGELOG.md) — historia zmian
- [docs/HYBRIDOS_USB_LAYOUT.md](docs/HYBRIDOS_USB_LAYOUT.md) — struktura katalogów USB
- [docs/BENCHMARKS_THEA1200.md](docs/BENCHMARKS_THEA1200.md) — wyniki wydajności na żywym sprzęcie
- [docs/SAFETY_TIMEMACHINE.md](docs/SAFETY_TIMEMACHINE.md) — zasady bezpieczeństwa (zero zapisów na eMMC)
- [docs/THEA1200_ARCHITECTURE.md](docs/THEA1200_ARCHITECTURE.md) — architektura warstw THEA1200
