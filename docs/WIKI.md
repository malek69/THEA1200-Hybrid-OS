# Wiki — THEA1200 Hybrid OS v3

Krótkie kompendium użytkownika i dewelopera.

---

## 1. Jak działa system baz danych (źródła i priorytety)

| Warstwa | Źródło | Opis |
|---|---|---|
| **1. Ręczne poprawki gry** | Menu gry (przytrzymaj `A` / `Enter`) | Najwyższy priorytet: model, CPU, `50/60 Hz`, piksele, pad. |
| **2. Plik `.cfg` obok `.hdf`** | `Demos/*.cfg`, `Games/*.cfg` | Konfiguracja per konkretny obraz dysku (np. dema `A4000`/`68040`). |
| **3. Ustawienia sprzętu WHDLoad** | `THEA1200/whdboot/game-data/whdload_db.xml` | Oficjalna baza **Amiberry** (`11 454` gier) skonwertowana z `whdload_db.json`. |
| **4. Rok, wydawca/grupa, gatunek, opis** | `HybridOS/metadata.db` | Połączenie `LaunchBox` (`<ReleaseYear>`), `AGS`, `Demozoo` i lokalnych `.nfo`. |

> **Uwaga:** Stockowy `Redquark-Amiberry-Lite 5.8.10` na THEA1200 czyta **wyłącznie `whdload_db.xml`**. Surowy `whdload_db.json` w `HybridOS/` jest przygotowany pod przyszłego Amiberry `8.5+` (64-bit).

---

## 2. Sterowanie padem `THEGamepad`

### Na liście (`LIST`)
- **`↑` / `↓`**: wybór tytułu
- **`←` / `→`**: szybki skok o stronę (`±13`)
- **`L` / `R`**: zmiana zakładki (`All | Fav | Games | Demos | Apps | Sys | WHD | ADF | HDF`)
- **`A`**: uruchom grę/demo (przytrzymanie: ustawienia gry)
- **`Y`**: dodaj / usuń z Ulubionych
- **`X`**: wyszukiwarka (np. `demo 2024` automatycznie rozbija się na 2 chipy filtrów)
- **`MENU` (`START`)**: Menu główne (`Filtry (dodaj / usun)`, `Sortowanie` `←/→`, `Linux Desktop & Settings (64-bit)`)

### W Panelu Filtrów (`MENU → Filtry (dodaj / usun)` lub `F8`)
- **Krzyżak**: wybór kafelka (`Demo`, `Game`, `App`, `Sys`, `AGA`, `CD32`, `A500–A4000`, `80s–2020s`, `2023–2026`, `AGS`, `AMiNIMiga`, `AmigaVision`, `Demos`, `WYCZYSC`)
- **`A`**: dodaj / usuń filtr (logika **AND**, do 8 filtrów naraz)
- **`Y`**: wyczyść wszystkie filtry
- **`X`**: dopisz własny filtr tekstowy
- **`B` / `MENU`**: zamknij i pokaż listę

### Skróty klawiszowe
`F2` wyszukiwarka • `F4` sortowanie • `F7` model • `F8` panel filtrów • `F9` usuń ostatni filtr • `F11` dekada • `F12` paczka • `PageUp/PageDown` strona

---

## 3. Rozmiary i opcjonalne pakiety Linuxa

- **Repozytorium GitHub:** ok. **`3,5 MB`** (kod, skrypty, dokumentacja).
- **Sama karuzela + indeksy + bazy na USB:** ok. **`16 MB`**.
- **Okładki (`covers_amiga.sqxz`):** zależne od paczek użytkownika (generowane lokalnie przez `tools/extract_ags_covers.py`).
- **Opcjonalne paczki 64-bitowego Linuxa (`aarch64`):**
  - `thea_desktop_a53.sqxz` (~`30 MB`) — lekki pulpit
  - `thea_dev_a53.sqxz` (~`51 MB`) — narzędzia deweloperskie
  - `thea_media_a53.sqxz` (~`177 MB`) — kodeki i multimedia
  - `thea_amiberry8_a53.sqxz` (~`19 MB`) — Amiberry 8 (64-bit)

---

## 4. Diagnostyka (gdzie szukać logów na USB)

- `HybridOS/hybridos_boot.log` — start systemu, `fast_boot_opt.sh`, montowanie `covers_amiga.sqxz`
- `HybridOS/carousel_stdout.log` — liczba wpisów w `whdload_db.xml`, `metadata.db`, `covers_amiga.sqxz`, załadowane paczki `*.idx` oraz kody wyjścia emulatora
