# Testy na żywym `THEA1200`, logi i Roadmap

[← Powrót do Home](Home.md)

## Potwierdzone na żywym `THEA1200` (`amiberry rc=0`)
- `EGL/GLESv2 OK: 1280x720, Mali-T720` + pad `Retro Games LTD THEGamepad`.
- Ekstraktor offline (`AGS`: `4 909`, `AMiNIMiga`: `1 459`, `AmigaVision`: `4 075`, `covers_ags.tar`: `4 251` okładek `.iff`).
- Automatyczna podmiana `whdload_db.xml` z backupem `whdload_db.xml.retro_orig`.
- **Aura3D Battle AGA** — śmiga (`rc=0`, `56–57 °C`) na profilu `--model A1200R310` + `cpu_model=68040` + `JIT`.
- **Astral Frontier – Solaris (AGA PL)** — `16–24 FPS` (`rc=0`, `56–58 °C`).
- **Eon (The Black Lotus)** — pełny ekran, płynnie (`rc=0`, `57–59 °C`).
- **Desert Dream**, **Captured Dreams AGA**, **9 Fingers**, **IK+ CD32**, **LoveAGA (`AGS`)** — `rc=0`.
- **Darkage BookInAir AGA**, **Loonies BendBlitter AGA**, **Mystic LupusAnimus AGA**, **Scoopex Stingray AGA** — `rc=0` (`58–59 °C`).

## Stan `0.0.3-alpha` (2027-01-01)
- **Na konsoli:** zapis na STOCK, dema `.lha` z bazy WHDLoad.
- **Niesprawdzone na konsoli:** własny start `.lha` spoza bazy, FULL bez zapisów, zakładka i filtr LHA.

## Stan `0.0.2-alpha` (2027-01-01)
- **Na konsoli:** `Nah Supersonic` na 68060 startuje (obraz 19–30 klatek/s w starszej wersji; wyjście padem wtedy nie działało, poprawione, czeka na potwierdzenie).
- **Tylko na PC / symulacji:** nowe filtry, tabelka, pomoc, zapis ustawień.
- **Niesprawdzone:** nowa karuzela na konsoli, pierwsze uruchomienie na czystym pendrive, skan paczek, FULL z paczki ZIP (brak w niej Amiberry-Lite i bibliotek).
- Log 060: `HybridOS/amiberry060.log`.

## Znane ograniczenia / do potwierdzenia (`v0.0.2`)
- **Commit `2182e38` (czeka na wgranie na `HYBRIDOS64`):** `cpu_model=68040 + JIT` zamiast `68060`, `kick40068.A1200` dla `AmigaVision`, `sound_max_buff=16384`.
- **`Nah_Supersonic_AGA`**, **`TBL_Starstruck_AGA`**, **`TBL_Rift_AGA`** — wymagają usunięcia `cpu_model=68060` i zmiany `z3mem_size=64` → `32` w `Demos/*.cfg` oraz ponownego testu.
- **`LastTrainToDanzigAGA`** — startuje (`rc=0`), zgłasza brak `expmem`.
- **`BansheeAGA`** — test po odblokowaniu przycisku `guide` (wyjście z emulatora).
- **`Fav`** — po zmianie na `source<TAB>name` w `favourites.txt` sprawdzenie braku duplikatów.
- **Wygląd UI:** pigułki pod górną belką, nowe okna `FILTRY`, `MENU`, `WELCOME` oraz `SZUKAJ` (usuwanie pojedynczych chipów padem + `B = Gotowe`).

## Diagnostyka i logi na USB
- **`HybridOS/hybridos_boot.log`** — start systemu, rozpakowanie `.gz`, podmiana `whdload_db.xml`.
- **`HybridOS/carousel_stdout.log`** — `EGL/GLESv2`, pad, liczba okładek/metadanych, **`launch: ... | model= | cfg=`**, **`amiberry rc=`**, temperatura `TURBO 1800 MHz`.
- **`HybridOS/game_last.cfg`** — dokładna kopia ostatnio wygenerowanego `game.cfg`.
- **`HybridOS/amiberry_last.log`** — `stdout`/`stderr` ostatniego uruchomienia `amiberry`.
- **`HybridOS/packs_detected.txt`** — raport ostatniego skanu USB.
