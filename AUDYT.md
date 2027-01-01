# Audyt THEA1200-Hybrid-OS (2027-01-01)

Stan: `main` @ `7f3abd0` (4 commity niewypchnięte na GitHub), katalog roboczy czysty przed audytem.
Przegląd statyczny. Nic nie uruchamiałem na konsoli (logi i pliki z pendrive tylko czytałem), w kodzie nic nie zmieniałem. Doszedł tylko ten plik.

## Krytyczne

### 1. Paczka v0.0.1 może nie wystartować na czystym pendrive
Sprawdzone na pendrive autora: w `HybridOS/boot/` są `run.sh`, `start.sh` (zgodne z repo) i `busybox` (kopia `releases/busybox_aarch64`), dlatego u niego działa. W ZIP-ie brakuje dwóch ostatnich.
- Binarny starter w `THEA1200_Hybrid_OS.adf` szuka w `HybridOS/boot/`: `run.sh`, `start.sh`, `busybox` (napisy w binarce, komunikat `Problem 2: could not copy`).
- `releases/THEA1200_Hybrid_OS_v0.0.1.zip` zawiera tylko `HybridOS/boot/run.sh`.
- `run.sh` używa `$H/busybox` od pierwszej komendy.
- **Naprawa:** dodać do paczki `boot/start.sh` (`hybridos_boot_start.sh`) i `boot/busybox` (z notą GPLv2 i źródłem), potem przetestować na pustym pendrive z samą oficjalną paczką.

### 2. Repozytorium nie pozwala odtworzyć wydania
- `build_all.sh` pada w kroku 2: `Makefile` buduje `thea_launcher.c`, którego nie ma (`make: No rule to make target`). Brakuje też `thea_fb_launcher.c`.
- Karuzela nie ma skryptu budowania, tylko komentarz w nagłówku. Brakuje w nim `-DHAVE_STB_IMAGE`, więc taka kompilacja **nie czyta okładek PNG/JPG**.
- `hybridos_starter.c` kopiuje do `RAM:` dwa pliki, a binarka w ADF kopiuje trzy i ma inne komunikaty. Źródło nie odpowiada binarce.
- Żaden skrypt nie buduje ADF ani ZIP.

## Błędy w kodzie

### 3. Nazwa gry trafia do powłoki (działa jako root)
`hybridos_carousel.c`, `launch_item()`, polecenie `dcmd`: `it->name` (z nazwy pliku) jest wstawiane w `echo '...'`.
Apostrof w nazwie psuje zapis `linux_diag.log`, a spreparowana nazwa pliku wykona dowolne polecenie. Dzieje się to przy emulatorze FULL lub kodzie wyjścia różnym od 0.
**Naprawa:** zapisać nagłówek przez `fprintf` i dopisywać resztę przez `>>`.

### 4. Można stracić oryginalny `whdload_db.xml`
`hybridos_boot_run.sh`: błąd kopii `.retro_orig` jest ignorowany (`|| true`), a plik i tak zostaje nadpisany. Np. przy pełnym pendrive.
**Naprawa:** nadpisywać tylko po udanej kopii (kopia do `.tmp`, potem `mv`).

### 5. Aktualizacje baz się nie zastosują
`metadata.db` i `whdload_db.xml.bak` są rozpakowywane tylko, gdy nie istnieją, a `whdload_db.xml` podmieniany tylko, gdy nie ma `.retro_orig`. Po wgraniu 0.0.2 zostaną stare dane. Przerwane rozpakowanie zostawi też na stałe ucięty plik.

### 6. Limit 4 MB Chip na Stock można obejść
`apply_user_cfg_to_file()` dostaje `want_full` zamiast `use_full`. Gdy wybrano FULL, a pliku emulatora brak, Stock może dostać 8 MB Chip.

### 7. Profil A500 w edytorze wywraca uruchomienie (potwierdzone w logach z pendrive)
`9Fingers` z profilem A500 Legacy: `game_last.cfg` kończy się `cpu_model=68000`, ale zostaje `kick40068.A1200`. `amiberry_last.log`: `The selected system ROM requires a 68EC020 or later CPU`, kod wyjścia 1.
**Naprawa:** w `apply_user_cfg_to_file()` dla profili 68000 podmienić też Kickstart na A500 (`kick34005.A500`).

## Do sprawdzenia
- Edytor, opcja geometrii HDF: dopisuje drugą linię `hardfile2=...DH0` zamiast zastąpić pierwszą. Możliwe podwójne montowanie.
- Profil WHDLoad ustawia `68020` i `cachesize=0` (JIT wyłączony poza grami „060”), a CHANGELOG opisuje `68040 + JIT`.
- `favourites.txt` i profile są nadpisywane bezpośrednio. Wyjęcie zasilania może je wyzerować (`db_overrides` robi to już dobrze przez `.tmp` i `rename`).
- `kick_line` w `prepare_pack_slave()` jest odczytywany i nieużywany, więc `kickstart_rom_file` z paczki jest ignorowany.

## Licencje i dokumentacja
- „100% MIT” dotyczy kodu w repo. ZIP zawiera też `metadata.db` (LaunchBox, AGS, Demozoo) i `whdload_db.xml`, których `THIRD_PARTY_NOTICES.md` nie wymienia. Warto sprawdzić ich warunki rozpowszechniania.
- `THIRD_PARTY_NOTICES.md` wymienia pliki C, których już nie ma.
- Są tagi `v2.0` i `v3.0`, a `VERSION` to `0.0.1`.

## Co jest w porządku
- Składnia skryptów `.sh` i `.py` bez błędów, brak CRLF.
- Nie znalazłem zapisów na eMMC: `/dev/nandb` jest montowany `ro` (obraz z backupu nie ma journala), `dd` z niego tylko czyta.
- `releases/`, `backups/`, `_stage/` są poza gitem.

## Zakres i ograniczenia
Nie kompilowałem karuzeli (brak nagłówków SDL2). Nie sprawdzałem GitHuba ani zawartości `_stage/`. Skrypty porównawcze, budujące moduły 64-bit i `tools/*.py` nie były czytane linia po linii.

## Kolejność prac
1. Punkt 1 (paczka startowa) i test na czystym pendrive.
2. Punkty 3 i 4 (małe poprawki).
3. Punkt 2 (jeden skrypt: karuzela, starter, ADF, ZIP).
4. Punkty 5 i 6, potem „Do sprawdzenia”.
