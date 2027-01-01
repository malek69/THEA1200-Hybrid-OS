# Instrukcja obsługi (`0.0.2-alpha`)

[← Powrót do Home](Home.md)

## 1. Czego potrzebujesz
1. Pendrive **exFAT** albo **FAT32 z tablicą MBR**.
2. **Oficjalna paczka [THEA1200 WHDLoad od Retro Games](https://retrogames.biz/support/thea1200/whdload/)** rozpakowana na ten pendrive. Bez niej konsola nie pokazuje zawartości pendrive'a.
3. Paczka Hybrid OS rozpakowana na ten sam pendrive.
4. Opcjonalnie: `AGS`/`MegaAGS`, `AMiNIMiga`, `AmigaVision` i własne pliki w `Games/`, `Demos/`, `ADF/`, `WHDLoad/`, `Programs/`.

## 2. Pierwsze uruchomienie
1. Na konsoli wejdź w **Media Access** i uruchom **`AutoStart_HybridOS.adf`**.
2. Kreator pokazuje wykryte paczki. Wybierz wyciąganie danych (trwa długo), odświeżenie albo pomiń.
3. Skan paczek przerwiesz małym przyciskiem pada przytrzymanym 1 s albo `F10`.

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
| Emulator | Skąd | Czy jest w paczce ZIP |
|---|---|---|
| **STOCK** | konsola | tak (nic nie trzeba) |
| **FULL** | `HybridOS/amiberry_lite_mali_armhf` + biblioteki w `HybridOS/lib_armhf/` | **nie**, w ZIP-ie jest tylko `libhybvideo.so` |
| **060** | zobacz [Demka na 68060](060.md) | **nie** w całości |

## 8. Na PC (podgląd interfejsu)
`sh tools/karuzela_pc.sh /sciezka/do/pendrive` otwiera karuzelę w oknie. Gry się nie uruchamiają. Ulubione, filtry i ustawienia zapisują się na wskazanym pendrivie.
