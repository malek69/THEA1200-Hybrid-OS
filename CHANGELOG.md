# Changelog — THEA1200 Hybrid OS

Wszystkie istotne zmiany w projekcie (najnowsze na górze). Pełna dokumentacja: [docs/wiki/Home.md](docs/wiki/Home.md).

## 0.0.4-alpha — JIT direct, naprawa BEAMCON0 i 060/STOCK (2027-01-02)

- **FULL (`Amiberry-Lite`, 32-bit `armhf`):**
  - Włączony **JIT `direct` (`canbang`)** (`amiberry-lite-thea1200-jit.patch`, wyłącznik `HybridOS/full_indirect.on`) — w teście syntetycznym `qemu-arm` 151 → 79 (`1/50 s`); na konsoli w `Nah_Supersonic_AGA_040` stałe `49.3–49.6 kl/s` i ponad 3× mniej underrunów ALSA (`5` vs `17` na `indirect`). Log `THEA: JIT direct ON/OFF` wypisywany także na `stderr`.
  - **Naprawiona pętla `varsync_changed` dla `BEAMCON0=1B88`** (`amiberry-lite-thea1200-beamcon.patch`) — w `AstralFrontier_Solaris_AGA_PL` liczba `NTSC mode dblscan` spadła z `4722` do `2` (`ALSA underrun` `40 → 2`), a `Aura3D_Battle_AGA_THEA1200` trzyma stałe `49.3 kl/s` (`NTSC mode dblscan`: `0`).
- **STOCK:**
  - Karuzela nie wysyła `cycle_exact` (brak rdzenia w binarce konsoli) i ogranicza `Zorro III` do `32 MB` ze wszystkich źródeł (`562cd59`, `932e6c6`, `e20c975`).
- **Karuzela:**
  - Automatyczne odświeżanie `/tmp/hyb_amiberry_full` po zmianie binarki na USB (stempel `st_size + st_mtime` w `/tmp/hyb_amiberry_full.ver`).
  - Poprawka tablicy `chips[]` (`{0,1,2,4,8,16}` — `8 MB Chip RAM` na `FULL` ustawia realne `chipmem_size=16`) oraz etykiet `2M Chip` dla presetów pamięci `4` i `5` w `ED_MEMS`.
  - Dla `.lha` z samym `.exe` ręczny wybór **`STOCK`** w edytorze jest teraz respektowany (`68040` + domyślnie `2M Chip / 8M Fast / 32M Z3`), a `prepare_lha060()` montuje `DH2:Sys:boot-data.zip` (`C:Execute`, `Assign C:/Libs: ADD`, `T: RAM:`) i wywołuje `"DH1:<exe>"`.
- **060 (eksperymentalne):**
  - Dema `.lha` z samym `.exe` (bez `.slave`) oraz `.hdf` bez bibliotek 060 (np. TBL) startują z `SetPatch`, `68060.library`, `mmu.library` z `HybridOS/060/`, przypisaniem `T:`, `HBUnprot` i `128 MB Zorro III`.
  - Domyślne turbo `1800 MHz` ze strażnikiem temperatury (`80 °C` / `74 °C`, wyłącznik `060/turbo.off`) oraz osobne logi `HybridOS/060/log_<nazwa>.log`.
  - Na chłodnej konsoli (`54–75 °C`, 0 throttlingu) `nah-supersonic-compo.lha` wyciąga średnio `45.2 kl/s` (`27–50`).
- **Dokumentacja:** konsolidacja wiki do 5 czystych modułów w [docs/wiki/](docs/wiki/Home.md) (`Home`, `Instrukcja`, `Emulatory-i-wydajnosc`, `THEA1200-dane-techniczne`, `Techniczne`, `Rozwiazywanie-problemow`).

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
