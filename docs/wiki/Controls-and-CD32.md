# Sterowanie, wyszukiwarka i mapowanie pada `CD32`

[← Powrót do Home](Home.md)

## Pad `Retro Games LTD THEGamepad`
Obsługuje D-pad, osie analogowe, `HAT`, fallback `SDL_Joystick` oraz płynny `auto-repeat`.

- **Na liście głównej:**
  - `↑` / `↓` — wybór pozycji
  - `←` / `→` — skok o stronę (`±12`)
  - `L` / `R` — zmiana zakładki (`All | Fav | Games | Demos | Apps | WHD | ADF | HDF`)
  - **`A`** — start gry/dema
  - **`Y`** — dodaj/usuń z Ulubionych
  - **`X`** — otwórz okno `SZUKAJ`
  - **`MENU` (`START`)** — otwórz Menu główne
- **W oknie `SZUKAJ` (klawiatura ekranowa `QWERTY`):**
  - **Filtrowanie na żywo** — licznik `Wynikow: N` i lista w tle aktualizują się natychmiast po każdej literze.
  - **Usuwanie pojedynczych chipów filtrów padem** — **`↑`** nad pierwszy rząd klawiatury (`1..0`) → **`←`/`→`** wybór chipa → **`A`** usuwa dokładnie ten chip.
  - **`A`** wpisz znak / usuń chip • **`Y`** usuń znak • **`B`** `Gotowe` (zostawia znalezione wyniki jako filtry) • **`MENU`** `Dodaj`.
- **W Panelu Filtrów (`MENU → Filtry`):**
  - Krzyżak — wybór kafelka (`Demo`, `Game`, `App`, `AGA`, `CD32`, `A500–A4000`, `80s–2020s`, `2023–2026`, `AGS`, `AMiNIMiga`, `AmigaVision`, `Demos`)
  - **`A`** — dodaj/usuń chip • **`Y`** — wyczyść wszystkie • **`X`** — wpisz tekst • **`B`** — gotowe.

## Mapowanie pada `CD32` → `THEGamepad`
Dla każdej gry z `PORT1=CD32` w `whdload_db.xml` lub `CD32` w nazwie/architekturze ustawiane jest `manhattan.joyport1_is_default=false` i jawne mapowanie (nazwy akcji zweryfikowane w binarce `usr__bin__amiberry` oraz `AstralFrontier_Solaris_AGA_PL.cfg`):

| `THEGamepad` (`THEA1200`) | `CD32 Pad` |
|---|---|
| Krzyżak (`dpup`/`dpdown`/`dpleft`/`dpright`) | `Joy2 Up / Down / Left / Right` |
| **`A`** | `Joy2 CD32 Red` (główny / fire) |
| **`B`** | `Joy2 CD32 Blue` (drugi / back) |
| **`X`** | `Joy2 CD32 Green` |
| **`Y`** | `Joy2 CD32 Yellow` |
| **`L`** (`leftshoulder`) | `Joy2 CD32 RWD` |
| **`R`** (`rightshoulder`) | `Joy2 CD32 FFW` |

*(Przycisk **`GUIDE`** nie jest nadpisywany, aby zawsze działało wyjście z emulatora do karuzeli. Dla zwykłych gier `djoy` obowiązuje standardowy profil `THEA1200`: `A`/`X` = Fire, `B` = Góra/Skok, `Y` = 2. przycisk, `L`/`R` = Lewo/Prawo.)*

## Przykłady wyszukiwań (`X` / `F2`)
- **`demo 2024`** • **`demo [PL]`** • **`demo [FI]`** • **`Top200`** • **`Spaceballs`** • **`Nah-Kolor`** • **`Banshee`**

## Skróty klawiszowe
`F1` Ulubione • `F2` szukaj • `F4` sortowanie • `F5` odśwież USB • `F8` panel filtrów • `F9` usuń ostatni filtr • `F10` ekstrakcja paczek offline • `Tab` / `Shift+Tab` zakładki • `PageUp` / `PageDown` strona.
