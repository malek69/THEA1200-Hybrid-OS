# Jak uruchomić i jak działa — THEA1200 Hybrid OS v0.0.1

> **100% bezpiecznie (TimeMachine):** zero zapisów na eMMC konsoli. Po wyjęciu pendrive'a THEA1200 wraca do stanu fabrycznego. **100% licencja MIT** (zero kodu `AGM`/`GPLv3`, zero ROM-ów, zero paczek gier w repozytorium).

---

## 1. Jak uruchomić (4 kroki)

1. Wrzuć na pendrive (USB) oficjalną paczkę **`THEA1200`** (WHDLoad od Retro Games Ltd. — wymagana przez samą konsolę).
2. Rozpakuj **`THEA1200_Hybrid_OS_v0.0.1.zip`** (`~2 MB`) prosto do katalogu głównego tego samego USB:
   ```text
   USB:/
   ├── THEA1200_Hybrid_OS.adf       ← start z Media Access
   ├── THEA1200_Hybrid_OS.cfg
   ├── HybridOS/
   │   ├── boot/run.sh
   │   ├── carousel/launcher        ← 32-bit armhf (MIT, Cortex-A53 + NEON)
   │   ├── metadata.db.gz           ← rozpakuje się samo przy 1. starcie
   │   └── whdload_db.xml.gz        ← rozpakuje się samo + podmieni bazę Retro
   ├── THEA1200/                    ← oficjalna paczka WHDLoad od Retro Games Ltd.
   ├── AGS/        (opcjonalnie)    ← wykryje dowolny *.cfg (także MegaAGS/)
   ├── AMiNIMiga/  (opcjonalnie)    ← wykryje dowolny *.cfg
   ├── AmigaVision/(opcjonalnie)    ← wykryje dowolny *.cfg
   ├── Demos/, Games/, WHDLoad/, ADF/, Programs/   ← Twoje luźne pliki
   └── Covers/     (opcjonalnie)    ← własne okładki (.png / .jpg / .iff)
   ```
3. Włóż USB do THEA1200 i wybierz w `Media Access` → **`THEA1200_Hybrid_OS.adf`**.
4. Przy pierwszym uruchomieniu kliknij **`A`** na **`Wyciagnij dane i okladki z paczek (offline)`** — konsola sama zeskanuje obecne paczki i otworzy gotową listę.

---

## 2. Jak działa (krok po kroku)

### A. Start systemu (`HybridOS/boot/run.sh`)
1. Zastosowuje `fast_boot_opt.sh` i **wyłącza demon OSD** (zero kolizji z `malifb`).
2. Przy pierwszym starcie automatycznie rozpakowuje:
   - `HybridOS/metadata.db.gz` → `HybridOS/metadata.db` (`13 254` wpisów: rok, gatunek, wydawca/grupa, kraj `[PL]`/`[DE]`/`[FI]`…, `Top200`, opis).
   - `HybridOS/whdload_db.xml.gz` → `HybridOS/whdload_db.xml.bak` (`11 454` gier z dzisiejszego `db.amiberry.com/whdload_db.json`).
3. Jeśli wykryje `THEA1200/whdboot/game-data/whdload_db.xml` od Retro Games Ltd., robi kopię oryginału **`whdload_db.xml.retro_orig`** i podmienia go na świeższą bazę.
4. Jeśli istnieje `HybridOS/covers_amiga.sqxz` (lub opcjonalny `Pandory/pandorythumbs.sqxz`), montuje go `ro` pod `/tmp/covers_amiga`.
5. Uruchamia karuzelę `HybridOS/carousel/launcher` (kod wyjścia `77` przełącza na opcjonalny 64-bitowy Linux Desktop).

### B. Karuzela `32-bit armhf` (`hybrid_os/launcher/gui/hybridos_carousel.c`)
- **Grafika:** sprzętowy backend **`EGL / GLESv2` (`Mali-T720`, `1280×720`)** przez `dlopen("libEGL.so")`/`libGLESv2.so` — zero segfaultów na `malifb`, wysyłanie tekstury tylko przy zmianie klatki (`dirty`).
- **Szybkość:** kompilacja **`-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4 -mfloat-abi=hard`** (`122 KB`), pętla `SDL_WaitEventTimeout` (`~0%` CPU w spoczynku), **ring-cache `16` okładek w RAM**.
- **Okładki bez `ffmpeg` i bez internetu:** wbudowany natywny dekoder **`IFF/ILBM`** (`1–8 bpp`, `ByteRun1`) + **`stb_image.h`** (`PNG`/`JPEG`) + dopasowanie **`norm_key()` + fallback `norm_key_base()`** (obcina sufiksy `v1.2`, `AGA`, `ECS`, `NTSC`, `PAL`, `DE/FR/PL`…).
- **Ekstraktor offline (`AGS`, `AMiNIMiga`, `AmigaVision`):**
  - `find_first_cfg()` automatycznie znajduje dowolną nazwę `*.cfg` w folderze paczki.
  - Szybki skan po literach **`0..Z`** (bez wolnego `List ALL DIRS`).
  - `Assign C: / T: / ENV:` + `Resident DH0:C/Copy PURE` + `DH0:C/Execute` + automatyczne zamykanie emulatora przez **`HBOOT0:AmiQuit`**.
  - Okładki `-1.iff` z `AGS` kopiują się do szybkiego bufora w **RAM (`/tmp/hyb_cov_tmp`)** i zapisują **jednym ciągłym plikiem `HybridOS/covers_ags.tar`**.
- **Uruchamianie gier i dem (`Redquark-Amiberry-Lite 5.8.10`):**
  - `.hdf` z sąsiednim `.cfg` (automatyczne `--model A4000` dla `68040`/`68060`) lub auto-konfiguracja `A1200/AGA`.
  - Pojedyncze tytuły z paczek (`prepare_pack_slave()`): wyszukuje prawdziwy `#?.slave` przez `List + Execute` i zawsze używa pewnego Kickstartu (`kick40068.A1200` lub `AmigaVision.rom`).
  - **Tryb `TURBO 1800 MHz` (`performance`)** + `drop_caches=3` + `nice -10` z **ochroną termiczną (`82 °C`)**.

---

## 3. Sterowanie

### Pad `THEGamepad` (obsługa D-pad, osi analogowych, `HAT` i fallback `Joystick`)
- **`↑` / `↓`**: wybór tytułu • **`←` / `→`**: skok o stronę (`±12`)
- **`L` / `R`**: zmiana zakładki (`All | Fav | Games | Demos | Apps | WHD | ADF | HDF`)
- **`A`**: uruchom (zatwierdź) • **`B`**: wstecz / zamknij
- **`Y`**: dodaj/usuń z Ulubionych (w panelu filtrów: wyczyść wszystkie filtry)
- **`X`**: wyszukiwarka (np. `demo 2024`, `demo [PL]`, `Top200` — rozbija na osobne chipy `AND`)
- **`MENU` (`START`)**: Menu główne (`Filtry`, `Wyciagnij dane z paczek (offline)`, `Odswiez USB`, `Sortowanie`, `Wyszukaj`, `Linux Desktop 64-bit`)

### Klawiatura
`F1` Ulubione • `F2` szukaj • `F4` sortowanie • `F5` odśwież USB • `F8` panel filtrów • `F9` usuń ostatni filtr • `F10` ekstrakcja paczek offline • `Tab`/`Shift+Tab` zakładki • `PageUp`/`PageDown` strona

---

## 4. Pliki użytkownika i logi
- **Ulubione:** `HybridOS/favourites.txt` (nietknięte przy aktualizacjach)
- **Zapisy WHDLoad:** `THEA1200/whdboot/save-data/`
- **Backup oryginalnej bazy Retro:** `THEA1200/whdboot/game-data/whdload_db.xml.retro_orig`
- **Logi diagnostyczne:** `HybridOS/hybridos_boot.log`, `HybridOS/carousel_stdout.log`, `HybridOS/packs_detected.txt`
