# THEA1200 Hybrid OS (`0.0.4-alpha`)

Lekki, **100% odwracalny** softmod z USB dla konsoli **THEA1200** (`TimeMachine` — **zero zapisów na eMMC**, po wyjęciu pendrive'a wraca stan fabryczny).
Sprzętowa karuzela `EGL/GLESv2` (`Mali-T720`), 3 emulatory (`STOCK`, `FULL`, `060`), zapisy stanu, wyszukiwarka, filtry `AND`, skan paczek offline i obsługa `.lha` / `.hdf` / `.adf`.

> **Wersja `0.0.4-alpha`:** `FULL` trzyma **stałe `49.3–49.6 kl/s`** na `68040 + FPU + JIT direct`, naprawia `BEAMCON0=1B88` (`4722 → 2`), a `060` jest eksperymentalny (zalecane chłodzenie).

**[Pobierz `0.0.4-alpha` (Releases)](https://github.com/malek69/THEA1200-Hybrid-OS/releases/tag/v0.0.4-alpha)** • **[Dokumentacja (`docs/wiki/`)](docs/wiki/Home.md)** • **[Dane techniczne i testy](docs/wiki/THEA1200-dane-techniczne.md)**

---

## Zrzuty z konsoli

| **Lista i opis gry**<br>![Lista i opis gry](docs/wiki/img/01-lista.png) | **Filtr 060**<br>![Filtr 060](docs/wiki/img/02-filtr-060.png) |
|---|---|
| **Filtry i własne zestawy**<br>![Filtry i własne zestawy](docs/wiki/img/03-filtry.png) | **Menu**<br>![Menu](docs/wiki/img/04-menu.png) |
| **Ustawienia proste**<br>![Ustawienia proste](docs/wiki/img/05-ustawienia-proste.png) | **Ustawienia zaawansowane**<br>![Ustawienia zaawansowane](docs/wiki/img/06-ustawienia-zaawansowane.png) |
| **Pomoc**<br>![Pomoc](docs/wiki/img/07-pomoc.png) | **Pierwsze uruchomienie**<br>![Pierwsze uruchomienie](docs/wiki/img/08-pierwsze-uruchomienie.png) |
| **Zapisać grę (`STOCK`)**<br>![Zapisać grę](docs/wiki/img/09-zapisz-gre.png) | **Zapisane gry (`STOCK`)**<br>![Zapisane gry](docs/wiki/img/10-zapisane-gry.png) |

---

## Szybki start

1. Pobierz **`THEA1200_Hybrid_OS_0.0.4-alpha.zip`** z [Releases](https://github.com/malek69/THEA1200-Hybrid-OS/releases/tag/v0.0.4-alpha) *(lub `_aktualizacja.zip`, jeśli masz już `0.0.3-alpha`)*.
2. Rozpakuj na katalog główny pendrive'a USB (`exFAT` albo `FAT32 MBR`) z oficjalną paczką [THEA1200 WHDLoad](https://retrogames.biz/support/thea1200/whdload/) (**wymagana**).
3. Włóż pendrive do konsoli, uruchom **`AutoStart_HybridOS`** z menu `WHDLoad`.
4. Do `060` wrzuć jednorazowo własne `SetPatch`, `68060.library` i `mmu.library` do `HybridOS/060/`.

Szczegółowy przewodnik: **[JAK_URUCHOMIC.md](JAK_URUCHOMIC.md)** • **[Instrukcja obsługi](docs/wiki/Instrukcja.md)**

---

## Emulatory

| Emulator | Co to jest | Kiedy używać | Zapisy stanu |
|---|---|---|---|
| **STOCK** | fabryczny `Amiberry-Lite` konsoli | domyślnie (`WHDLoad`, `A500`/`A1200`, `CD32`, `.lha` ze `.slave`) | **TAK** (4 sloty) |
| **FULL** | `Amiberry-Lite 5.9.7` (`32-bit armhf`, `JIT direct` + `beamcon`) | ciężkie dema `68020`/`68040`, `Z3 64 MB`, silnik bare-metal | nie |
| **060** | `64-bit Amiberry 8` (`run060.sh`, eksperymentalny) | dema `MC68060` (`.hdf` i `.lha` z samym `.exe`) | nie |

---

## Najważniejsze wyniki z prawdziwego `THEA1200` (`2027-01-02`)

| Test | Tryb | Wynik |
|---|---|---|
| **`Nah_Supersonic_AGA_040`** | `FULL` (`68040+FPU`, `JIT direct`, `Z3=64 MB`, `1800 MHz`) | **`49.3–49.6 kl/s`** (`201 s`), **>3× mniej** underrunów ALSA (`5` vs `17`) |
| **`Aura3D_Battle_AGA`** | `FULL` (`68040+FPU`, `JIT direct`, `Z3=32 MB`, `1800 MHz`) | **`49.3 kl/s`** (`45 s`), `NTSC mode dblscan`: **`0`**, `rc=0` |
| **`AstralFrontier_Solaris_AGA_PL`** | `FULL` (`BEAMCON0=1B88`, po łacie `beamcon`) | `NTSC mode dblscan`: **`4722 → 2`**, `ALSA underrun`: **`40 → 2`**, `rc=0` |
| **`TBL_Starstruck_AGA`** | `STOCK` (karuzela z limitem `Z3 ≤ 32 MB`) | **`3× rc=0`** (`60 °C`), zero segfaultu |
| **`nah-supersonic-compo.lha`** | `060` (chłodna konsola `54–75 °C`, `1800 MHz`) | **`45.2 kl/s` śr.** (`27–50`), `0` throttlingu (`+39%` vs ciepła) |

Pełne tabele i benchmarki: **[Emulatory i wydajność](docs/wiki/Emulatory-i-wydajnosc.md)** • **[THEA1200 — dane techniczne, testy i wytyczne](docs/wiki/THEA1200-dane-techniczne.md)**

---

## Dokumentacja (`docs/wiki/`)

- **[Home](docs/wiki/Home.md)** — indeks i najważniejsze fakty
- **[Instrukcja obsługi](docs/wiki/Instrukcja.md)** — instalacja, sterowanie, `CD32`, zapisy, `.lha`, własne gry i okładki
- **[Emulatory i wydajność](docs/wiki/Emulatory-i-wydajnosc.md)** — `STOCK`, `FULL`, `060`, benchmarki i chłodzenie
- **[THEA1200 — dane techniczne, testy i wytyczne](docs/wiki/THEA1200-dane-techniczne.md)** — sprzęt, `Amiberry-Lite`, pełna tabela testów i wytyczne
- **[Architektura i techniczne](docs/wiki/Techniczne.md)** — `TimeMachine`, pułapki, struktura repo/USB, build i Linux `aarch64`
- **[Rozwiązywanie problemów](docs/wiki/Rozwiazywanie-problemow.md)** — tabela błędów i logi diagnostyczne
- **[Kronika projektu](docs/wiki/Kronika.md)** — decyzje architektoniczne (ADR), przełomy, pułapki i co dalej
- **[Wirtualna THEA1200 (`qemu-arm`)](virtual/README.md)** • **[Changelog](CHANGELOG.md)**

---

## Licencje i zastrzeżenia
- Własny kod projektu: **[MIT](LICENSE)**.
- Opcjonalne binarki `FULL` i `060` w paczce wydania: `GPL-3.0` (komplet łat w `hybrid_os/build/` i `HybridOS/licenses/`). Szczegóły: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Repo **nie zawiera** Kickstartów, ROM-ów, paczek gier ani zastrzeżonych plików.
