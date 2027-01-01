# Bootstrap i pułapki starego systemu (`Linux 3.10.65` / `AmigaDOS` / `malifb`)

[← Powrót do Home](Home.md)

## 1. Pełny łańcuch bootstrapu (krok po kroku)

1. **`Media Access` (`THEA1200`)** uruchamia `AutoStart_HybridOS.adf` + `AutoStart_HybridOS.cfg` z USB (zero zmian na eMMC — `TimeMachine`).
2. **Etap `m68k` (`hybridos_starter.c` + `hybridos_boot_start.sh`):** wywołuje skrypt po stronie Linuxa z USB i kończy pracę emulatora startowego.
3. **`HybridOS/boot/run.sh` (`hybridos_boot_run.sh`):**
   - wyłącza demon OSD (zwalnia `malifb`),
   - uruchamia `fast_boot_opt.sh` (porządki w RAM / CPU),
   - automatycznie rozpakowuje `metadata.db.gz` → `metadata.db` i `whdload_db.xml.gz` → `whdload_db.xml.bak`,
   - zachowuje oryginał Retro Games jako `whdload_db.xml.retro_orig` i podmienia `whdload_db.xml`,
   - opcjonalnie montuje `ro` `HybridOS/covers_amiga.sqxz` (lub `Pandory/pandorythumbs.sqxz`) do `/tmp/covers_amiga`,
   - uruchamia **`HybridOS/carousel/launcher`**.
4. **Karuzela (`hybridos_carousel.c`, `32-bit armhf`):**
   - ładuje dynamicznie `libEGL.so` i `libGLESv2.so` (`Mali-T720`),
   - otwiera `THEGamepad` (`gamecontrollerdb.txt` + fallback `SDL_Joystick`),
   - wczytuje `metadata.db`, indeksy `HybridOS/index/*.idx` (jeśli dana paczka istnieje) oraz okładki z `/tmp/covers_amiga`, `covers_ags.tar`, `Covers/`, `HybridOS/covers/`,
   - pętla `while :;` w `run.sh` obsługuje wyjście z karuzeli: kod **`0`** przerywa pętlę (trap `EXIT` wznawia fabryczne menu `THEA1200` i zapisuje `hybridos_boot.log`), a kod **`77`** uruchamia `run_fb_launcher.sh` (opcjonalny **Linux 64-bit `aarch64`**) i wraca do karuzeli.

## 2. Pułapki starego Linuxa (`3.10.65`) i sprzętu `THEA1200`

| Pułapka | Objaw | Rozwiązanie w projekcie |
|---|---|---|
| **Stare jądro `Linux 3.10.65`** | Nowsze biblioteki i syscalle (np. `clone3`, `statx`, zbyt nowe `glibc`) potrafią wywalać binarki. | Cross-kompilacja `armhf` i `aarch64` pod **`glibc <= 2.31`** (`ubuntu:20.04` = dokładnie `glibc 2.31` jak na `THEA1200` lub `debian:buster` = `glibc 2.28`) i weryfikacja `readelf -V` (binarki z `GLIBC_2.34` kończą się błędem **`rc=127`**). |
| **`libmalifb.so` jest 32-bitowa** | Próba uruchamiania Amiberry `64-bit aarch64` kończy się software renderingiem (`~3 FPS`). | Do Amigi i karuzeli używamy wyłącznie **`32-bit armhf`** z bezpośrednim `EGL/GLESv2`. `64-bit` służy tylko do opcjonalnego desktopu/dev/media. |
| **`SDL_CreateRenderer` na `malifb`** | Natychmiastowy **`SIGSEGV (139)`**. | Własny backend `dlopen("libEGL.so")` + `dlopen("libGLESv2.so")` z `fbdev_window` (`1280×720`). |
| **Demon OSD na `malifb`** | Migotanie, konflikt dostępu do bufora ekranu. | Zatrzymanie OSD w `HybridOS/boot/run.sh` przed startem karuzeli. |
| **Mało RAM (`471 MB` łącznie)** | OOM przy trzymaniu tysięcy obrazków lub ciężkich bibliotek (`ffmpeg`, GTK). | Ring-cache `16` okładek w RAM, lekki `stb_image.h`, własny dekoder `IFF/ILBM`, `drop_caches=3` i opcjonalny `zRAM`. |
| **Tysiące małych plików na `exFAT`** | Kopiowanie `4 251` plików `.iff` osobno trwa bardzo długo i zaśmieca FAT. | Kopiowanie przez RAM (`/tmp/hyb_cov_tmp`) i zapis do **jednego ciągłego archiwum `HybridOS/covers_ags.tar`**. |
| **Termika w trybie `TURBO 1800 MHz`** | Przegrzewanie przy długim obciążeniu wszystkich rdzeni. | Kontrola temperatury z bezpiecznym progiem **`82 °C`** i powrót do `1488 MHz` po wyjściu z gry. |

## 3. Pułapki `AmigaDOS` w ekstraktorze i launcherze

| Pułapka | Objaw | Rozwiązanie |
|---|---|---|
| **Boot z `HBOOT0:` (`priority 10`)** | `SYS:` to `HBOOT0:`, w którym nie ma `C:` → **`Assign: Unknown command`**, `Execute: Unknown command`. | Na początku skryptu jawnie **`DH0:C/Assign C: DH0:C >NIL:`**, **`DH0:C/Path DH0:C ADD >NIL:`**, **`DH0:C/MakeDir`**, **`DH0:C/Execute`**. |
| **`HBOOT0:` montowany `ro`** | **`Volume HBOOT is write protected`** (gdy `Execute` pisze do `T:`). | Utworzenie **`RAM:T`** i **`RAM:ENV`** oraz `DH0:C/Assign T: RAM:T >NIL:` i `ENV: RAM:ENV >NIL:`. |
| **`Copy dir/#?/#?-1.iff`** | **`argument line invalid or too long`**. | `List ... ALL FILES PAT="#?-1.iff" LFORMAT=... >RAM:cp.sh` + `DH0:C/Execute` + `Resident DH0:C/Copy PURE`. |
| **`List ALL DIRS` na paczkach PFS3** | Wygląda jakby konsola zawisła na kilka minut. | Szybki skan po literach **`0..Z` bez `ALL`** z bieżącym paskiem postępu. |
| **Brak `UAEQUIT` na czystym `HBOOT0:`** | Emulator nie zamyka się po ekstrakcji. | Kopiowanie i wywołanie **`HBOOT0:AmiQuit`**. |

## 4. Pułapki `Redquark Amiberry-Lite` na `THEA1200` (potwierdzone na żywym sprzęcie)
- **Nazwy Kickstartów:** wyłącznie **kropka `.`** (`kick40068.A1200`), a nie podkreślenie `_`. Dla `CD32` używamy `kick40060.CD32` + `kick40060.CD32_EXT`.
- **`--model A4000` w CLI:** zawsze zwraca **`rc=1`** — zawsze przekazujemy **`--model A1200R310`**.
- **`cpu_model=68060`:** zwraca **`rc=1`** (potwierdzone na `TBL_Starstruck_AGA`) — używamy **`cpu_model=68040` + `cachesize=16384` + `amiberry.force_jit=true`**.
- **`cpu_24bit_addressing=false`:** zwraca **`rc=1`** dla wszystkich pozycji w `--config-overlay`.
- **`chipmem_size=16` (`8 MB` Chip):** kończy emulator **`kodem 1`** — poprawny standard AGA to **`chipmem_size=4`** (`2 MB`).
- **`AmigaVision.rom`:** w części dem (np. `LoveAGA`) daje czarny ekran — ujednolicone na `kick40068.A1200`.
- **Obraz `.hdf` typu RDB (`RDSK`):** wpisana na sztywno geometria `32,1,2,512` daje **`Not a DOS disk in device DH0`** — wymagane **`0,0,0,512`**.
- **Przycisk `guide` w `CD32`:** nie nadpisuj `joyport1_amiberry_custom_none_guide=Joy2 CD32 Play`, bo blokuje wyjście z emulatora.
