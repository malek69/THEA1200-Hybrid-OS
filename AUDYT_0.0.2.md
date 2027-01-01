# Audyt przed wydaniem 0.0.2 (2027-01-01)

Stan: commit `fa217f2`. Przegląd kodu i plików z pendrive. **Na konsoli nic z tego nie testowałem.**

## Werdykt
Nie wydawać jeszcze. Najpierw blokery (1–6), potem test na konsoli na czystym pendrive.

## Blokery

| # | Problem | Skutek | Naprawa |
|---|---------|--------|---------|
| 1 | `covers_ags.tar` (185 MB) jest przy każdym starcie rozpakowywany do `/tmp`, czyli do RAM. Konsola ma 471 MB i nie ma swapu | mało pamięci dla emulatora, zwłaszcza 060; możliwe zabicie procesu; wolny start | czytać okładki prosto z tar albo zrobić z nich `covers_amiga.sqxz` i montować |
| 2 | ZIP 0.0.1 ma w `HybridOS/boot/` tylko `run.sh`; brakuje `start.sh` i `busybox`, których szuka starter z ADF | może nie wystartować na czystym pendrive | dodać do paczki (busybox z notą GPLv2) |
| 3 | Nie ma jednego skryptu budującego. `Makefile` wskazuje nieistniejący `thea_launcher.c`; karuzela, `libhybvideo.so` i `libthea_fb060.so` budowane ręcznie | wydania nie da się odtworzyć | `build_release.sh`: kompilacja + ZIP |
| 4 | Nazwa gry trafia do `echo '...'` w powłoce uruchamianej jako root | apostrof psuje log, spreparowana nazwa pliku wykona polecenie | nagłówek przez `fprintf`, reszta przez `>>` |
| 5 | Kopia oryginalnego `whdload_db.xml` może się nie udać (`\|\| true`), a plik i tak jest nadpisywany | utrata oryginału | nadpisywać tylko po udanej kopii |
| 6 | Nowe `metadata.db` i `whdload_db.xml` nie zastąpią starych (rozpakowanie tylko, gdy pliku brak) | aktualizacja z 0.0.1 zostawia stare bazy | porównywać wersję bazy |

## System ustawień
- **Nie da się zapisać „AUTO”.** Wybór „Źródło: AUTO” i Zapisz wymusza z powrotem konfig użytkownika (`g_ed.src_mode = 1`).
- **Każdy zapis przypina Arch i Kategorię** do `db_overrides.tsv`, także „Przywróć z Bazy”, które ich nie usuwa.
- **W trybie 060 większość opcji nie działa.** `run060.sh` bierze tylko dysk, tryb pada i NTSC. Chip, Fast, Z3, JIT, blitter i OC są pomijane bez informacji.
- **Znaczek 060** widać także przy WHDLoad/ADF, które startują na 68040 (bez komunikatu na ekranie). Nie widać go przy demie z 060 ustawionym w `.cfg` (`Nah_Supersonic_AGA_060`).
- **Domyślne dla formatu HDF** nadpisują `.cfg` każdego dema, również 060.
- Limit 4 MB Chip na Stock można obejść: funkcja dostaje `want_full` zamiast `use_full`.
- Geometria HDF dopisuje drugą linię `hardfile2=...DH0` zamiast zastąpić pierwszą.
- `favourites.txt` i profile są nadpisywane bezpośrednio; wyłączenie zasilania może je wyzerować.

## Bazy danych
| Paczka | Tytuły | Z opisem | Z okładką |
|--------|-------:|---------:|----------:|
| AGS | 4909 | 3804 (77%) | 3212 (65%) |
| AMiNIMiga | 1459 | 1146 (79%) | 930 (64%) |
| AmigaVision | 4075 | 3257 (80%) | 2696 (66%) |

- `metadata.db`: 13 254 wpisy, bez duplikatów i pustych kluczy. Narzędzie budujące tnie klucz do 48 znaków, karuzela do 63 (dotyczy 26 wpisów).
- `whdload_db.xml`: po poprawce AGS pasuje 4775/4909, AMiNIMiga 1412/1459, AmigaVision 3903/4075.
- Z bazy nie są używane m.in. ustawienia ekranu (`SCREEN_*`), `CLOCK` i adresowanie 24-bit.
- Z3 jest zawsze co najmniej 64 MB, a brak `CHIPSET` oznacza AGA.
- `metadata.db` i `whdload_db.xml` nie są wymienione w `THIRD_PARTY_NOTICES.md`.

## Pierwsze uruchomienie
- **Dema AMiNIMiga nigdy nie są indeksowane:** skrypt szuka `DH5:WHD1:Demo/`, a to niepoprawna ścieżka AmigaDOS. W indeksie jest 0 dem.
- **Brak limitu czasu i anulowania.** Jeśli `AmiQuit` nie zadziała, konsola zostaje w emulatorze.
- **Stary indeks jest kasowany na początku skanu**, więc przerwanie zostawia niepełny.
- **Konfiguracja jest oznaczana jako zrobiona także po nieudanym skanie.**
- Nazwy dysków paczek (`DH3:`, `DH5:`, `DH1:WHD`) są wpisane na sztywno.
- AmigaVision: dema spoza WHDLoad (np. Hexel-060) są pomijane.

## Paczka i wydanie
- Wersja `0.0.1` jest wpisana w kilku miejscach karuzeli, w `VERSION`, README i `JAK_URUCHOMIC.md`.
- CHANGELOG nie opisuje FULL ani 060 i mówi, że 060 nie działa.
- 060 i FULL wymagają plików spoza ZIP-a (Amiberry 8, Amiberry-Lite, biblioteki). Amiberry jest na GPL, więc dołączenie go wymaga udostępnienia źródeł.
- **Nie pakować:** Kickstartów, `SetPatch`, okładek i dysków dem. `68060.library` i `mmu.library` tylko po sprawdzeniu licencji MMULib.
- 060 i FULL oznaczyć jako eksperymentalne. FULL z WHDLoad nie ma potwierdzonego działania.
- Lokalne commity nie są wypchnięte na GitHub.

## Proponowana kolejność
1. Blokery 1, 4, 5, 6 oraz błędy ustawień i `WHD1:`.
2. Skrypt wydania i ZIP (blokery 2, 3).
3. Test na konsoli: czysty pendrive, pierwsze uruchomienie, STOCK, FULL, 060.
4. Dopiero potem tag `v0.0.2` jako wydanie testowe.
