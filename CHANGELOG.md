# Changelog — THEA1200 Hybrid OS

Wszystkie istotne zmiany w projekcie (najnowsze na górze). Pełna dokumentacja: [docs/WIKI.md](docs/WIKI.md).

## Po 0.0.3-alpha (niewydane)

- FULL: JIT sięga do pamięci bezpośrednio (w teście syntetycznym w qemu ok. 1,9x szybciej; na konsoli do sprawdzenia).
- 060: dema TBL (`.hdf` bez bibliotek) startują; oznaczone jako eksperymentalne.

## 0.0.3-alpha — zapisy gier i LHA (2027-01-01)

- STOCK: po wyjściu z gry (HOME) pytanie „Zapisać grę?”, 4 sloty na tytuł; przy starcie wybór slotu.
- Nowa zakładka i filtr **LHA**: gry i dema `.lha`, także z podfolderów `Games/`, `Demos/`, `WHDLoad/`.
- `.lha` z bazy WHDLoad rusza przez loader konsoli; spoza bazy, z plikiem `.slave` w środku, własnym startem (eksperymentalne).
- Kolory podpowiedzi jak na padzie: A czerwony, B niebieski, X zielony, Y żółty.
- Szybkie przewijanie przy trzymaniu kierunku.
- Gry z paczek: WHDLoad z paczki Retro Games i 68020 zamiast ustawień systemu paczki.
- FULL: HOME od razu wraca do karuzeli; poprawka wywalania się przy grach z 68040/060.
- Na konsoli potwierdzone: zapis na STOCK oraz dema `.lha` z bazy WHDLoad.

## 0.0.2-alpha — karuzela i 060 (2027-01-01)

- Ustawienia: `A` zmienia wartość, `Y` zapisuje z dowolnego miejsca, kursor nie zawija się na ZAPISZ.
- Podkręcanie do 1800 MHz pisze do właściwej ścieżki (`cpu0/cpufreq`) - wcześniej nie działało.
- 060: demo wczytywane do RAM, strażnik temperatury, taktowanie w logu.
- Komunikat, gdy na pendrivie nie ma Linuxa.
- Znane błędy: intro `Nah_Supersonic_AGA` na 060 tnie; `LastTrainToDanzigAGA` na FULL zgłasza ExpMem; `Nah_Supersonic_AGA` (bez `_060`) nie startuje na 060. FULL i 060 są w paczce ZIP, nadal eksperymentalne.
- Kickstarty (także CD32) brane z konsoli; w paczce ich nie ma.
- Turbo 1800 MHz tylko po ręcznym włączeniu; ustawienia nie pozwalają na 060 przy STOCK.
- Więcej okładek: dopasowanie także po pełnych tytułach z AGS.
- Filtry: "tylko / bez / wyłączony", nowe 060, WHD, HDF, ADF, Ulubione; 5 własnych filtrów.
- Tabelka z opisem produkcji; opcja samego opisu zamiast okładki.
- Menu w dwóch poziomach, pomoc z ikonkami pada, jedno okno potwierdzeń.
- Płynniejsze przewijanie (okładki i komunikaty nie rysują się bez potrzeby).
- 060: wyjście padem naprawione, skalowanie obrazu na osobnych rdzeniach, niższa rozdzielczość.
- Bez plików 060 na pendrive tytuł rusza na 68040.
- Start: `AutoStart_HybridOS.adf`.

## [Unreleased] — kandydat na `0.0.2`
### 2027-01-01 (sprawdzone w emulatorze, nie na konsoli)
- **Eksperymentalnie:** 68060 dla dem HDF (64-bit Amiberry 8, `run060.sh`) i obraz FULL na Mali (`libhybvideo.so`).
- Okładki czytane prosto z `covers_ags.tar` (koniec rozpakowywania ~185 MB do RAM).
- Baza `whdload_db` dopasowywana po katalogu gry; używane też `CPU` i `JIT`.
- Wykluczające się ustawienia poprawiane automatycznie; da się zapisać `AUTO`.
- Skan paczek: limit czasu, przerwanie `SELECT+START`/`F12`, stary indeks zostaje po nieudanym skanie; naprawione dema AMiNIMiga.
- Bezpieczniejsze zapisy plików, aktualizacja baz po nowej paczce, nazwa gry nie trafia do powłoki.
- `tools/build_release.sh` buduje paczkę z źródeł.

### Do przekompilowania (`armhf`) i przetestowania na żywym `THEA1200`
- **Złoty profil `Redquark Amiberry-Lite`:** zawsze `--model A1200R310`, `chipmem_size=4`, `cpu_model=68040 + JIT` (`cachesize=16384`) zamiast niedziałających `--model A4000`, `cpu_model=68060` i `cpu_24bit_addressing=false`.
- **AmigaDOS (`DH0:C/Assign`):** jawne wywołania `DH0:C/Assign`, `DH0:C/Path`, `If EXISTS DH0:C/MakeDir` z `>NIL:` oraz `RAM:T` / `RAM:ENV` (naprawa `Assign: Unknown command`).
- **Auto-detekcja RDB (`RDSK`) dla `.hdf`:** `0,0,0,512` dla obrazów RDB, `32,1,2,512` dla zwykłej partycji + auto-dopisywanie brakującego `hardfile2=`.
- **Ujednolicenie paczek i audio:** `kick40068.A1200` (także dla `AmigaVision`), `kick40060.CD32` + `kick40060.CD32_EXT` dla `CD32`, `sound_max_buff=16384`.
- **Jawne mapowanie pada `CD32 → THEGamepad`:** `manhattan.joyport1_is_default=false`, `A=Red`, `B=Blue`, `X=Green`, `Y=Yellow`, `L=RWD`, `R=FFW` (bez blokowania `GUIDE` = wyjście z emulatora).
- **UI & `SZUKAJ`:** pigułki `X`/`MENU` pod górną belką, redesign okien `FILTRY`, `MENU` i `WELCOME`, filtrowanie na żywo po każdej literze, usuwanie pojedynczych chipów filtrów padem (`↑ → ←/→ → A`), `B = Gotowe` (zostawia wyniki), `favourites.txt` z `source<TAB>name` (bez duplikatów).
- **Sprzątanie repo i dokumentacja:** modułowe [docs/wiki/](docs/wiki/Home.md) (10 stron + `Home.md`), usunięte stare `docs/*.md`, `docs/pandory_ref/`, `Quake Aura3D` (`engine/`, `src/`, `run_quake.sh`) i archiwalne pliki C z `gui/`.

## [0.0.1] — 2026-12-31 (prerelease, 100% MIT)
- Czysta licencja **`MIT`** w całym repozytorium (zero kodu `AGM`/`GPLv3`, zero ROM-ów, zero paczek gier).
- Natywna karuzela **`hybrid_os/launcher/gui/hybridos_carousel.c`** (`32-bit armhf`, `EGL/GLESv2` na `Mali-T720`, `~134 KB`, ring-cache 16 okładek, dekodery `stb_image.h` oraz `IFF/ILBM`).
- Pełna obsługa `Retro Games LTD THEGamepad` (krzyżak/osie/hat, `auto-repeat`, klawiatura ekranowa `SZUKAJ` z chipami filtrów `AND`, nowa górna belka z pigułkami `L/R`).
- Ekstraktor **100% offline** na `THEA1200` (szybki skan `0..Z`: `AGS`, `AMiNIMiga`, `AmigaVision`, `covers_ags.tar`).
- Bazy danych: `metadata.db` (`13 254` wpisów: `LaunchBox` + `AGS` + `Demozoo` + `Top200`) oraz `whdload_db.xml` (`11 454` gier) z automatycznym backupem `whdload_db.xml.retro_orig`.
- Własny boot-starter `hybrid_os/launcher/hybridos_starter.c` (`m68k`, `MIT`) i skrypt startowy `HybridOS/boot/run.sh`.
