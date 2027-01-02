# Instrukcja obsługi (`0.0.4-alpha`)

[← Powrót do Home](Home.md) • [Emulatory i wydajność →](Emulatory-i-wydajnosc.md)

## 1. Czego potrzebujesz
1. Pendrive **exFAT** albo **FAT32 z tablicą MBR**.
2. **Oficjalna paczka [THEA1200 WHDLoad od Retro Games](https://retrogames.biz/support/thea1200/whdload/)** rozpakowana na ten pendrive. Bez niej konsola nie pokazuje zawartości pendrive'a.
3. Paczka Hybrid OS rozpakowana na ten sam pendrive.
4. Opcjonalnie: `AGS`/`MegaAGS`, `AMiNIMiga`, `AmigaVision` i własne pliki w `Games/`, `Demos/`, `ADF/`, `WHDLoad/`, `Programs/`.

## 2. Pierwsze uruchomienie
1. Na konsoli wejdź w **Media Access** i uruchom **`AutoStart_HybridOS.adf`**.
2. Kreator pokazuje wykryte paczki. Wybierz wyciąganie danych, odświeżenie albo pomiń.
3. Skan paczek przerwiesz małym przyciskiem pada przytrzymanym 1 s albo `F10`.

**Przy pełnych paczkach (`AGS`, `AMiNIMiga`, `AmigaVision`) pierwsze uruchomienie, z budową bazy i okładek, trwa około 10 minut.** To jednorazowe, nie wyłączaj konsoli.

![Pierwsze uruchomienie](img/08-pierwsze-uruchomienie.png)

## 3. Lista i tabelka
Po prawej widać okładkę i tabelkę: typ i rok, autor, sprzęt, paczka, gatunek, procesor oraz pasujące filtry.
W `MENU → Panel po prawej` możesz zamienić okładkę na samą tabelkę z dłuższym opisem.

![Lista](img/01-lista.png)

## 4. Sterowanie
| Pad | Klawiatura | Działanie |
|---|---|---|
| krzyżak góra/dół | strzałki góra/dół | wybór gry |
| krzyżak lewo/prawo | strzałki lewo/prawo | skok o stronę |
| `L` / `R` | `Q` / `E`, `Tab` | zakładki |
| `A` | `Enter` | uruchom |
| `Y` | `F` | ulubione |
| `X` | `X`, `/` | szukaj |
| `MENU` | `M` | menu |
| `B` | `Esc` | wstecz |
| | `C`, `H`, `F4`, `F8` | ustawienia gry, pomoc, sortowanie, filtry |

![Menu](img/04-menu.png)
![Pomoc](img/07-pomoc.png)

Kolory podpowiedzi są takie jak na padzie: **A** czerwony, **B** niebieski, **X** zielony, **Y** żółty.
Zapisy gier i pliki `.lha`: opisane poniżej w tym dokumencie.

## 5. Filtry i własne filtry
`MENU → Filtry`. Każde naciśnięcie `A` na kafelku przełącza: **tylko takie → bez takich → wyłączony**.

- **Zapis:** zaznacz filtry i wybierz `+ ZAPISZ` (do 5 własnych).
- **Edycja:** `A` na zapisanym filtrze, zmień kafelki, potem `NADPISZ`.
- **Usuwanie:** `X` na zapisanym filtrze.
- Zapis w `HybridOS/filters.cfg`.

![Filtry](img/03-filtry.png)
![Filtr 060](img/02-filtr-060.png)

## 6. Ustawienia gry
`MENU → Ustawienia tej gry`. Tryb prosty ma 5 pozycji, zaawansowany 17 (`L`/`R` przełącza). Wykluczające się opcje poprawiają się same.

`←`/`→` albo `A` zmienia wartość. `Y` zapisuje z dowolnego miejsca, `A` na wierszu `ZAPISZ` też. `B` wychodzi i pyta, jeśli coś zmieniłeś.

![Proste](img/05-ustawienia-proste.png)
![Zaawansowane](img/06-ustawienia-zaawansowane.png)

## 7. Emulatory
**STOCK** (konsola), **FULL** i **060** (oba w paczce ZIP, eksperymentalne). Opis: [Emulatory i wydajność](Emulatory-i-wydajnosc.md).

## 8. Na PC (podgląd interfejsu)
`sh tools/karuzela_pc.sh /sciezka/do/pendrive` otwiera karuzelę w oknie. Gry się nie uruchamiają. Ulubione, filtry i ustawienia zapisują się na wskazanym pendrivie.


---

## Zapisy gier (tylko `STOCK`)
1. W grze naciśnij **HOME**. Karuzela pyta „Zapisać grę?”.
2. Wybierz slot (**4 na tytuł**) i naciśnij `A` (`B` wraca bez zapisu).
3. Przy kolejnym uruchomieniu wybierz slot albo „Graj od początku”.

![Zapisać grę](img/09-zapisz-gre.png)
![Zapisane gry](img/10-zapisane-gry.png)

Zapisy leżą w `HybridOS/saves/` na pendrivie. `FULL` i `060` nie mają zapisów stanu.

## Pliki `.lha`
Wrzuć `.lha` do `Games/`, `Demos/` albo `WHDLoad/` (mogą być w podfolderach) → `MENU → Odśwież USB` → zakładka **LHA**.
- Z bazy `WHDLoad` → start przez loader konsoli (`STOCK --autoload`).
- Folder ze `.slave` spoza bazy → własny start (`STOCK`, eksperymentalny).
- Sam `.exe` (bez `.slave`) → automatycznie **`060`** (wymaga plików w `HybridOS/060/`), albo ręcznie **`STOCK`** (`68040` + domyślnie `2M/8M/32M`).

## Własne gry, okładki i `.cfg`
- `.hdf` / `.adf` / `.lha` wrzucaj do `Games/` lub `Demos/`.
- Okładka: ten sam stem nazwy (`.png` / `.jpg` / `.iff`) w `HybridOS/covers/` lub `Covers/`.
- Własny plik `.cfg` obok obrazu `.hdf` jest automatycznie łączony z geometrią (`RDSK` vs `DOS\1`). Nie wpisuj `cpu_model=68060` dla `STOCK`.
