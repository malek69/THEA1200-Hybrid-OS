# THEA1200 Hybrid OS (0.0.4-alpha)

**Lekki, odwracalny softmod z USB dla konsoli THEA1200 (`Allwinner H6`, `4× Cortex-A53`, `471 MB RAM`, `Mali-T720`, `Linux 3.10.65`).**

> **100% bezpiecznie (`TimeMachine`):** zero zapisów na eMMC konsoli. Po wyjęciu pendrive'a THEA1200 wraca do stanu fabrycznego.
> **Kod projektu na licencji `MIT`.** Dołączone w paczce emulatory FULL i 060 są na `GPL-3.0`. Bez ROM-ów i paczek gier.
> **Wersja alfa:** karuzela działa na konsoli, 060 jest eksperymentalne (zalecane chłodzenie), [wyniki testów](docs/wiki/Emulatory-i-wydajnosc.md).

## Aktualizacja z wcześniejszej wersji

Pobierz plik `..._aktualizacja.zip` z Releases, rozpakuj na pendrive i zastąp pliki. Zapisy, ustawienia i bazy gier zostają.

## Cała dokumentacja w jednym miejscu

Wszystkie instrukcje (układ USB, pierwsze uruchomienie offline, dodawanie własnych gier/okładek/opisów, ustawienia `Redquark Amiberry-Lite` z dumpa `THEA1200`, mapowanie pada `CD32`, logi i roadmap) znajdują się wyłącznie w:

👉 **[docs/wiki/Home.md](docs/wiki/Home.md)**

---

## Zrzuty ekranu

| | |
|---|---|
| **Lista i opis gry**<br>![Lista i opis gry](docs/wiki/img/01-lista.png) | **Filtr 060**<br>![Filtr 060](docs/wiki/img/02-filtr-060.png) |
| **Filtry i własne zestawy**<br>![Filtry i własne zestawy](docs/wiki/img/03-filtry.png) | **Menu**<br>![Menu](docs/wiki/img/04-menu.png) |
| **Ustawienia proste**<br>![Ustawienia proste](docs/wiki/img/05-ustawienia-proste.png) | **Ustawienia zaawansowane**<br>![Ustawienia zaawansowane](docs/wiki/img/06-ustawienia-zaawansowane.png) |
| **Pomoc**<br>![Pomoc](docs/wiki/img/07-pomoc.png) | **Pierwsze uruchomienie**<br>![Pierwsze uruchomienie](docs/wiki/img/08-pierwsze-uruchomienie.png) |

## Nowe w 0.0.3: zapisy gier i LHA

| | |
|---|---|
| ![Zapisać grę](docs/wiki/img/09-zapisz-gre.png) | ![Zapisane gry](docs/wiki/img/10-zapisane-gry.png) |

Zapisy są na STOCK, 4 sloty na tytuł. Opis: [Instrukcja obsługi](docs/wiki/Instrukcja.md).

## Szybki start

1. Pobierz paczkę `THEA1200_Hybrid_OS_0.0.4-alpha.zip` z [Releases](https://github.com/malek69/THEA1200-Hybrid-OS/releases) i rozpakuj ją do katalogu głównego pendrive'a USB z oficjalną paczką [THEA1200 WHDLoad](https://retrogames.biz/support/thea1200/whdload/) (**wymagana**: bez niej konsola nie widzi zawartości pendrive'a).
2. Opcjonalnie wrzuć swoje paczki (`AGS` / `MegaAGS`, `AMiNIMiga`, `AmigaVision`) oraz luźne gry/dema do `Games/`, `Demos/`, `ADF/`, `WHDLoad/`.
3. Uruchom `AutoStart_HybridOS.adf` z poziomu `Media Access` na THEA1200 i przejdź przez kreator pierwszego uruchomienia (100% offline).

**Przy pełnych paczkach (`AGS`, `AMiNIMiga`, `AmigaVision`) pierwsze uruchomienie, z budową bazy i okładek, trwa około 10 minut.** To jednorazowe, nie wyłączaj konsoli.

## Trzy emulatory
| Emulator | Do czego |
|---|---|
| **STOCK** | wbudowany w konsolę, domyślny |
| **FULL** | Amiberry-Lite z paczki, gdy coś nie działa na STOCK |
| **060** | Amiberry 8 z paczki, dema na 68060 (HDF) |

Opis i wymagania: [Emulatory i wydajność](docs/wiki/Emulatory-i-wydajnosc.md). Kłopoty: [Rozwiązywanie problemów](docs/wiki/Rozwiazywanie-problemow.md).

## Najważniejsze cechy

- **Natywna karuzela `32-bit armhf` (`EGL/GLESv2`, `Mali-T720`, `~134 KB`, `MIT`)** — płynna praca, ring-cache `16` okładek w RAM, dekoder PNG/JPG (`stb_image.h`) oraz amigowego IFF/ILBM.
- **Pełna obsługa pada `THEGamepad`** — zakładki `All | Fav | Games | Demos | Apps | WHD | LHA | ADF | HDF`, klawiatura ekranowa `SZUKAJ`, wielokrotne filtry `AND`, mapowanie pada `CD32 → THEGamepad` (`GUIDE = Play`).
- **Ekstraktor 100% offline na THEA1200** — szybkie indeksowanie `0..Z` (`AGS`, `AMiNIMiga`, `AmigaVision`) i archiwum okładek `covers_ags.tar`.
- **Bazy danych:** `metadata.db` (`13 254` wpisów: `LaunchBox` + `AGS` + `Demozoo` + `Top200`) oraz `whdload_db.xml` (`11 454` gier) z automatycznym backupem `whdload_db.xml.retro_orig`.

---

## Pozostałe pliki repozytorium
- [docs/wiki/Home.md](docs/wiki/Home.md) — **kompletna dokumentacja**
- [CHANGELOG.md](CHANGELOG.md) — historia zmian
- [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) — licencje, w tym emulatorów
- [LICENSE](LICENSE) — licencja `MIT`
