# Wiki — THEA1200 Hybrid OS v0.0.1

Kompletny przewodnik użytkownika i dewelopera.

> **100% bezpiecznie (TimeMachine):** zero zapisów na eMMC konsoli.
> **100% czysta licencja MIT:** zero kodu `AGM`/`GPLv3`, zero ROM-ów i zero paczek gier w repozytorium.

---

## 1. Układ katalogów na USB

```text
USB:/
├── THEA1200_Hybrid_OS.adf          ← start z Media Access
├── THEA1200_Hybrid_OS.cfg
├── HybridOS/                       ← rozpakowane z THEA1200_Hybrid_OS_v0.0.1.zip (~2 MB)
│   ├── boot/run.sh
│   ├── carousel/launcher           ← 32-bit armhf (MIT, Cortex-A53 + NEON, EGL/GLESv2)
│   ├── metadata.db.gz              ← rozpakuje się samo przy 1. starcie (13 254 wpisów)
│   ├── whdload_db.xml.gz           ← rozpakuje się samo + podmieni bazę Retro (11 454 gier)
│   ├── index/                      ← generowane offline na THEA1200 (*.idx)
│   ├── covers_ags.tar              ← okładki IFF wyciągnięte offline z AGS
│   ├── covers/                     ← opcjonalne własne okładki (.png / .jpg / .iff)
│   ├── favourites.txt              ← Twoje ulubione (nietknięte przy aktualizacjach)
│   ├── setup_done.txt              ← znacznik ukończonego kreatora 1. startu
│   └── packs_detected.txt          ← raport ostatniego skanu USB
│
├── THEA1200/                       ← oficjalna paczka WHDLoad od Retro Games Ltd.
│   └── whdboot/game-data/whdload_db.xml.retro_orig   ← automatyczny backup oryginału
│
├── AGS/        (lub MegaAGS/)      ← opcjonalnie (wykryje dowolny *.cfg)
├── AMiNIMiga/                      ← opcjonalnie (wykryje dowolny *.cfg)
├── AmigaVision/                    ← opcjonalnie (wykryje dowolny *.cfg)
│
├── Games/                          ← Twoje luźne gry (.hdf / .adf / .lha)
├── Demos/                          ← Twoje luźne dema (.hdf / .adf / .lha)
├── ADF/                            ← Twoje obrazy dyskietek (.adf)
├── WHDLoad/                        ← Twoje luźne archiwa (.lha)
├── Programs/                       ← programy i użytki
└── Covers/                         ← opcjonalne własne okładki (.png / .jpg / .iff)
```

---

## 2. Pierwsze uruchomienie na THEA1200 (100% offline)

1. Wrzuć oficjalną paczkę **`THEA1200`** (WHDLoad od Retro Games Ltd.) na USB.
2. Rozpakuj **`THEA1200_Hybrid_OS_v0.0.1.zip`** prosto do katalogu głównego tego samego USB.
3. Opcjonalnie dodaj swoje paczki (`AGS`/`MegaAGS`, `AMiNIMiga`, `AmigaVision`).
4. W `Media Access` wybierz **`THEA1200_Hybrid_OS.adf`**.
5. Skrypt `HybridOS/boot/run.sh`:
   - wyłącza demon OSD (zero kolizji z `malifb`) i uruchamia `fast_boot_opt.sh`,
   - rozpakowuje `metadata.db.gz` → `metadata.db` i `whdload_db.xml.gz` → `whdload_db.xml.bak`,
   - zachowuje kopię oryginalnego `whdload_db.xml` jako `whdload_db.xml.retro_orig` i podmienia go na świeższą bazę (`11 454` gier),
   - montuje opcjonalne `HybridOS/covers_amiga.sqxz` (lub `Pandory/pandorythumbs.sqxz`) `ro` pod `/tmp/covers_amiga`.
6. Otwiera się **Kreator pierwszego uruchomienia** — pokazuje wykryte paczki (`[OK]`). Wybierz **`Wyciagnij dane i okladki z paczek (offline)`** (`A`):
   - szybki skan po literach **`0..Z`** (bez wolnego `List ALL DIRS`),
   - jawne **`DH0:C/Assign`**, **`DH0:C/Path`**, **`DH0:C/MakeDir`** (z `>NIL:`, brak `Assign: Unknown command`), `RAM:T` + `RAM:ENV`, `Resident DH0:C/Copy PURE`, `DH0:C/Execute` + automatyczne zamykanie przez **`HBOOT0:AmiQuit`**,
   - okładki `-1.iff` z `AGS` idą przez RAM (`/tmp/hyb_cov_tmp`) i zapisują się **jednym ciągłym plikiem `HybridOS/covers_ags.tar`**.

---

## 3. Jak dodawać własne gry, okładki, konfiguracje i opisy

### Gry, dema, programy
Wrzuć pliki do `Games/`, `Demos/`, `ADF/`, `WHDLoad/` lub `Programs/`.

### Okładki (`.png`, `.jpg`, `.jpeg`, amigowe `.iff`)
Wrzuć obrazek o **tej samej nazwie** do **`Covers/`** lub **`HybridOS/covers/`**:
```text
Demos/MojeDemo.hdf
Covers/MojeDemo.png     (albo .jpg / .iff)
```
Dopasowanie używa **`norm_key()` + fallback `norm_key_base()`** — wielkość liter, spacje, nawiasy i sufiksy (`_AGA`, `_ECS`, `_NTSC`, `_PAL`, `_v1.2`, `DE/FR/PL`…) nie przeszkadzają.

### Własne ustawienia (`.cfg` dla `.hdf`)
Plik **`.cfg`** o tej samej nazwie **obok** pliku `.hdf` ma **najwyższy priorytet** i jest przepisywany **1:1**:
```text
Demos/MojeDemo.hdf
Demos/MojeDemo.cfg
```

### Własne opisy, rok, gatunek, wydawca/grupa
Dopisz linię do **`HybridOS/metadata.db`** (oddzieloną tabulatorem `TAB`):
```text
klucz	rok	gatunek	wydawca	opis
```
Przykład:
```text
mojedemo	2026	Demo AGA	MojaGrupa [PL]	Pierwsze demo na THEA1200!
```
Hurtowe budowanie `metadata.db` z `LaunchBox Metadata.zip`, `Demos/*.nfo` i `demozoo-export.sql.gz`:
```bash
python3 tools/build_metadata_db.py --launchbox Metadata.zip --nfo-dir Demos --demozoo demozoo-export.sql.gz --out metadata.db
```

Po wrzuceniu nowych plików na THEA1200 naciśnij **`MENU → Odswiez USB / przebuduj dane`** (lub **`F5`**).

---

## 4. Jak działa system baz i uruchamianie gier

| Priorytet | Źródło | Co ustawia |
|---|---|---|
| **1** | `<nazwa>.cfg` obok `.hdf` | Przepisywane **1:1** (np. dema `A4000`/`68040`). |
| **2** | `whdload_db.xml` (`11 454` gier) | `CHIPSET`, `PORT0`/`PORT1` (`CD32`/`JOY`), `BLITTER`, `FAST_COPPER`, `NTSC`, `Z3_RAM`. |
| **3** | Paczka `.cfg` (`AGS`/`AMiNIMiga`/`AmigaVision`) | Dyski `hardfile2=` / `filesystem2=`, `cpu_model`, **`cpu_24bit_addressing=false`**, `z3mem_size=64` (minimum), pełne mapowanie pada `CD32`. |
| **4** | Fallback `.hdf` (bez `.cfg`) | Auto-detekcja **RDB (`RDSK` → `0,0,0,512`, inaczej `32,1,2,512`)**, `chipmem_size=4` (`2 MB` Chip), `fastmem_size=8`, `z3mem_size=64`, **`cpu_24bit_addressing=false`**. |
| **5** | `HybridOS/metadata.db` (`13 254` wpisów) | Rok (`11 623` z rokiem!), gatunek, wydawca/grupa, kraj `[PL]`/`[DE]`/`[FI]`…, `Top200`, opis. |

**Kickstarty (zweryfikowane z dumpa `THEA1200` `amiberry.conf`):**
- Standardowo (A1200): `/usr/share/amiberry/kickstarts/kick40068_A1200.rom` (fallback `kick40068.A1200` lub `THEA1200/Kickstarts/kick40068.A1200`).
- Dema/konfigi `A4000` (`68040`/`68060`): `/usr/share/amiberry/kickstarts/kick40068_A4000.rom`.
- Gry `CD32`: `THEA1200/Kickstarts/kick40060.CD32`.
- Paczka `AmigaVision`: `AmigaVision/AmigaVision.rom`.

**Ważne dla `Redquark Amiberry-Lite` na `THEA1200`:**
- `chipmem_size` liczone jest w krokach po `512 KB`: **`chipmem_size=4` = `2 MB` Chip RAM** (standard AGA/A4000 — wartości typu `16` potrafią kończyć emulator kodem `1`).
- Zawsze ustawiaj **`cpu_24bit_addressing=false`**, gdy używasz **`z3mem_size=64`** — inaczej `68EC020` ignoruje pamięć Zorro III (`cant allocate expmem` / `not enough memory available`).
- Wspierane `--model`: `A1000`, `A500`, `A500P`, `A600`, `A2000`, `A3000`, `A1200`, `A4000`, `CD32`, `CDTV` (oraz `A500R130`, `A1200R310`).
- Specyficzne klucze `THEA1200`: `amiberry.gfx_scale`, `amiberry.gfx_dynamic_safe_zone`, `amiberry.ignore_gui`, `amiberry.joyport_allow_quit`, `amiberry.force_jit`, `amiberry.force_fpu_jit`, `manhattan.amiga_model`, `manhattan.cpu_speed`.

**Wydajność:**
- Kompilacja karuzeli: `32-bit armhf`, `-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4 -mfloat-abi=hard`, `EGL/GLESv2` (`Mali-T720`), ring-cache `16` okładek w RAM, `SDL_WaitEventTimeout` (`~0%` CPU w spoczynku).
- Podczas gry: **`TURBO 1800 MHz` (`performance`)** + `drop_caches=3` + `nice -10` + ochrona termiczna **`82 °C`**.

---

## 5. Sterowanie

### Pad `THEGamepad` (D-pad, osie analogowe, `HAT`, fallback `Joystick`, płynny `auto-repeat`)
- **Na liście:** `↑`/`↓` wybór • `←`/`→` strona (`±12`) • `L`/`R` zakładka • **`A`** start • **`Y`** Ulubione • **`X`** okno `SZUKAJ` • **`MENU` (`START`)** menu główne
- **W oknie `SZUKAJ` (klawiatura ekranowa `QWERTY`):** aktywne chipy filtrów i licznik wyników na żywo • krzyżak wybór znaku • **`A`** wpisz/kliknij • **`Y`** usuń znak (albo ostatni filtr, gdy pole jest puste) • **`B`** anuluj • **`MENU`** zatwierdź i dodaj jako chipy `AND`
- **W Panelu Filtrów (`MENU → Filtry`):** krzyżak wybór kafelka • **`A`** dodaj/usuń chip (`Demo`, `Game`, `App`, `AGA`, `CD32`, `A500–A4000`, `80s–2020s`, `2023–2026`, `AGS`, `AMiNIMiga`, `AmigaVision`, `Demos`) • **`Y`** wyczyść • **`X`** wpisz tekst • **`B`** gotowe

### Mapowanie pada `CD32` → `THEGamepad` (`THEA1200`)
Dla gier z `PORT1=CD32` w `whdload_db.xml` lub `CD32` w nazwie/architekturze ustawiane jest `manhattan.joyport1_is_default=false` oraz jawne mapowanie:

| `THEGamepad` | `CD32 Pad` |
|---|---|
| Krzyżak | `Joy2 Up / Down / Left / Right` |
| **`A`** | `Joy2 CD32 Red` (główny / fire) |
| **`B`** | `Joy2 CD32 Blue` (drugi / back) |
| **`X`** | `Joy2 CD32 Green` |
| **`Y`** | `Joy2 CD32 Yellow` |
| **`L`** | `Joy2 CD32 RWD` |
| **`R`** | `Joy2 CD32 FFW` |
| **`GUIDE`** | `Joy2 CD32 Play` |

### Przykłady wyszukiwań (`X` / `F2`)
- **`demo 2024`** • **`demo [PL]`** • **`demo [FI]`** • **`Top200`** • **`Spaceballs`** • **`Nah-Kolor`** • **`Banshee`**

### Skróty klawiszowe
`F1` Ulubione • `F2` szukaj • `F4` sortowanie • `F5` odśwież USB • `F8` panel filtrów • `F9` usuń ostatni filtr • `F10` ekstrakcja paczek offline • `Tab`/`Shift+Tab` zakładki • `PageUp`/`PageDown` strona

---

## 6. Opcjonalne pakiety 64-bitowego Linuxa (`aarch64`)

Do samej Amigi **nie są potrzebne** (Wi-Fi, BT i pady obsługuje jądro `Linux 3.10.65`, więc działają też z `32-bit armhf`). Każdy obraz to moduł **SquashFS 4.0 (`xz`)** uruchamiany **z USB bez zapisów na eMMC** (`TimeMachine`), montowany w trybie tylko do odczytu (`ro`).

Przełączanie z karuzeli: **`MENU → Linux Desktop & Settings (64-bit)`** (karuzela kończy się kodem **`77`**, a `HybridOS/boot/run.sh` uruchamia dostępny moduł Linuxa).

| Plik `.sqxz` | Rozmiar | Baza | Zawartość i zastosowanie |
|---|---|---|---|
| **`thea1200_os.sqxz`** | `~1,7 MB` | `aarch64` | Minimalny bazowy userland (`busybox_aarch64`, skrypty startowe) pod moduły 64-bit. |
| **`thea_desktop_a53.sqxz`** | `~30 MB` | Debian Bullseye `arm64` (`glibc 2.31`) | Ultralekki pulpit graficzny: **`Xorg`** (`fbdev` `/dev/fb0` `1280×720@32bpp`), **`JWM`** (`~2 MB` RAM), przeglądarki **`Dillo`** i **`Links2`**, **`mc`**, **`htop`**, **`nano`**, **`xterm`**. |
| **`thea_dev_a53.sqxz`** | `~51 MB` | Debian Bookworm `arm64` (`glibc 2.36`) | Zestaw narzędzi CLI/dev: **`btop`**, **`micro`**, **`neovim`**, **`tmux`**, **`git`**, **`openssh-client`**, **`curl`**, **`jq`**, **`ripgrep`**, **`fd`**, **`fzf`**, **`bat`**, **`python3`**. |
| **`thea_media_a53.sqxz`** | `~177 MB` | Debian Bookworm `arm64` (`glibc 2.36`) | Pełniejszy pulpit + multimedia: **`Xorg`**, **`JWM`**, **`pcmanfm`**, **`geany`**, **`netsurf-gtk`**, **`feh`**, **`mpv`**, **`openmpt123`** (moduły Amigi `.mod`/`.xm`/`.it`), **`x11vnc`**, **`mc`**, **`htop`**, **`nano`**. |
| **`thea_amiberry8_a53.sqxz`** | `~19 MB` | `aarch64` | Opcjonalny, eksperymentalny **Amiberry 8 (64-bit)** (software — znacznie wolniejszy od wbudowanego `32-bit armhf` z `malifb`). |
| **`thea_amiberry_a53.sqxz`** | `~9,7 MB` | `aarch64` | Starszy wariant Amiberry 64-bit do testów porównawczych. |

> **Dlaczego do grania na Amidze używamy `32-bit armhf`, a nie `64-bit aarch64`?**
> Natywny **`Redquark Amiberry-Lite`** (`armhf`) i nasza karuzela korzystają ze sprzętowego **`libmalifb.so` + `Mali-T720`** (pełny FPS i mały RAM). Obrazy `64-bit` służą jako opcjonalny desktop, terminal deweloperski, odtwarzacz multimediów/modów i środowisko testowe.

---

## 7. Diagnostyka i logi na USB
- **`HybridOS/hybridos_boot.log`** — start systemu, rozpakowanie `.gz`, podmiana `whdload_db.xml`
- **`HybridOS/carousel_stdout.log`** — `EGL/GLESv2`, wykryty pad, liczba okładek/metadanych, uruchamiane `.slave`/`.hdf`, temperatura `TURBO 1800 MHz`
- **`HybridOS/packs_detected.txt`** — raport ostatniego skanu USB

---

## 8. Bezpieczeństwo (`TimeMachine`) i architektura sprzętu

- **Zasada `TimeMachine`:** `THEA1200 Hybrid OS` działa wyłącznie z pendrive'a USB — **zero zapisów na `/dev/nandb` / eMMC**. Po wyjęciu USB konsola uruchamia się fabrycznie.
- **Sprzęt docelowy:** `THEA1200` (`Allwinner H6`, `4× Cortex-A53`, `471 MB RAM`, `Mali-T720`, `Linux 3.10.65`).
- **Dlaczego `32-bit armhf` do Amigi:** natywna karuzela (`hybridos_carousel.c`, `100% MIT`) i `Redquark Amiberry-Lite` korzystają bezpośrednio z `malifb` + `libEGL`/`libGLESv2` (`Mali-T720`), co daje pełną płynność i niskie zużycie RAM.

---

## 9. Potwierdzone testy na żywym THEA1200 i Roadmap

**Potwierdzone na żywym sprzęcie:**
- `EGL/GLESv2 OK: 1280x720, Mali-T720` + pad `Retro Games LTD THEGamepad`.
- Ekstraktor offline (`AGS`: `4 909`, `AMiNIMiga`: `1 459`, `AmigaVision`: `4 075`, `covers_ags.tar`: `4 251` okładek `.iff`).
- Automatyczna podmiana `whdload_db.xml` z backupem `whdload_db.xml.retro_orig`.
- **Eon (The Black Lotus)** — pełny ekran, płynne działanie.
- **Astral Frontier – Solaris (AGA PL)** — `16–24 FPS` (`TURBO 1800 MHz`, `56–57 °C`).
- **9 Fingers**, **IK+ CD32** — uruchamiają się poprawnie.

**Do potwierdzenia / następne kroki:**
- Przekompilowanie najnowszych poprawek z `origin/main` (`DH0:C/Assign`, `cpu_24bit_addressing=false`, mapowanie `CD32`, RDB `RDSK`, pigułki UI pod górną belką) do binarki `armhf`.
- Testy po poprawce `.cfg` (`chipmem_size=4`, `kick40068_A4000.rom` / `kick40068_A1200.rom`): `Nah_Supersonic_AGA`, `Nah_Artillery_AGA`, `Mystic_LupusAnimus_AGA`, `Mystic_LupusReditus_AGA`, `VNom_Symbionyx_AGA`, `Loonies_BendBlitter_AGA`.
- Test `LastTrainToDanzigAGA` z `cpu_24bit_addressing=false`.
- Test mapowania pada `CD32` (`GUIDE = Play`) na `IK+ CD32` i `Banshee`.
- Opcjonalne wygładzone fonty TTF (`stb_truetype.h`, `MIT`).

---

## 10. Struktura repozytorium, moduły i użyte technologie

### Drzewo modułów w repozytorium

```text
THEA1200-Hybrid-OS/
├── docs/WIKI.md                    ← jedyna, pełna dokumentacja projektu
├── README.md                       ← krótka wizytówka projektu i szybki start
├── JAK_URUCHOMIC.md                ← skrót 3 kroków (przekierowanie do docs/WIKI.md)
├── CHANGELOG.md                    ← historia zmian (0.0.1 i Unreleased / 0.0.2)
├── THIRD_PARTY_NOTICES.md          ← audyt licencji (100% MIT)
├── LICENSE                         ← licencja MIT
├── VERSION                         ← aktualny numer wersji (0.0.1)
│
├── hybrid_os/
│   ├── launcher/                   ← uruchamianie, boot i główna karuzela
│   │   ├── gui/
│   │   │   ├── hybridos_carousel.c ← główna karuzela 32-bit armhf (EGL/GLESv2, MIT)
│   │   │   ├── stb_image.h         ← dekoder PNG/JPG/BMP (MIT / Public Domain)
│   │   │   ├── fbshot.c            ← zrzuty ekranu z framebuffer (diagnostyka)
│   │   │   ├── libthea_fb_present.c← pomocniczy blitter fbdev
│   │   │   ├── thea_fb_launcher.c  ← wcześniejszy launcher fbdev (aarch64)
│   │   │   ├── thea_launcher.c     ← lekki launcher CLI/GUI
│   │   │   └── thea_osd_daemon.c   ← opcjonalny daemon OSD (wyłączany w karuzeli)
│   │   ├── hybridos_boot_run.sh    ← główny skrypt startowy na USB (HybridOS/boot/run.sh)
│   │   ├── hybridos_boot_start.sh  ← etap inicjalizacji startu z dyskietki
│   │   ├── hybridos_starter.c      ← własny boot-starter m68k (MIT)
│   │   ├── smart_amiga_launch.sh   ← pomocnicze uruchamianie Amiberry + profile
│   │   ├── build_launcher_hdf.sh   ← budowanie obrazu startowego
│   │   └── autostart.* / menu.sh   ← konfiguracja i menu trybu tekstowego/Linux
│   │
│   ├── build/                      ← przepisy budowania opcjonalnych pakietów (Podman/Docker)
│   │   ├── Containerfile.amiberry_mali_armhf
│   │   ├── Containerfile.amiberry_a53 / amiberry8_a53
│   │   ├── build_desktop_a53.sh    ← opcjonalny pulpit 64-bit Linux (thea_desktop_a53.sqxz)
│   │   ├── build_dev_cli_a53.sh    ← narzędzia dev 64-bit Linux (thea_dev_a53.sqxz)
│   │   ├── build_media_a53.sh      ← kodeki i multimedia (thea_media_a53.sqxz)
│   │   └── thea_sdl3_fb_present.c  ← prezentacja obrazu SDL3 na fbdev
│   │
│   ├── scripts/                    ← skrypty sprzętowe i diagnostyczne na THEA1200
│   │   ├── fast_boot_opt.sh        ← optymalizacja startu i odciążenie RAM
│   │   ├── turbo_boot.sh / cpu_bench_turbo.sh / cpu_profile.sh
│   │   ├── enable_zram.sh / tune_kernel.sh
│   │   ├── load_mt7601u.sh         ← opcjonalny sterownik Wi-Fi USB (MT7601U)
│   │   ├── dump_system.sh          ← bezpieczny backup eMMC do backups/ (tylko odczyt)
│   │   └── compare_amiberry.sh / compare_mali.sh / full_hw_bench.sh
│   │
│   ├── squashfs/                   ← budowanie obrazu thea1200_os.sqxz
│   │   ├── build_os_sqxz.sh / init_hybrid.sh / runtime.conf
│   │   └── rootfs_packages_aarch64.txt
│   │
│   ├── tools/                      ← indeksowanie PFS3/PDS3 i narzędzia Linux
│   │   ├── make_pfs3_indexer.sh / index_scripts/{AGS,AMiNIMiga}
│   │   └── linux_tools.sh
│   └── sysprobe/                   ← sonda sprzętowa THEA1200 (CPU/RAM/Mali/partycje)
│
├── tools/                          ← skrypty offline (PC / Python 3)
│   ├── convert_whdload_db.py       ← konwersja whdload_db.json → schemat THEA1200 XML
│   ├── build_metadata_db.py        ← budowa metadata.db (LaunchBox + AGS + Demozoo + NFO)
│   ├── extract_ags_covers.py       ← ekstrakcja okładek z AGS/.AGS_Drive.hdf
│   └── build_quake.py / quake_bsp_conv.py ← budowanie testowego dema Quake Aura3D AGA
│
├── engine/ + src/ + data/          ← autorski silnik 3D Aura3D (m68k asm) i zasoby dema
└── run_quake.sh                    ← szybkie uruchomienie testowego dema
```

### Jakie rzeczy zostały użyte i po co

| Technologia / komponent | Po co jest użyte |
|---|---|
| **C (`32-bit armhf`, `-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4`)** | Natywna karuzela `hybridos_carousel.c` (`~134 KB`) — minimalne zużycie RAM na `471 MB` i natychmiastowy start. |
| **`EGL` + `GLESv2` (`dlopen` na `libEGL.so` / `libGLESv2.so`)** | Sprzętowy backend graficzny pod `malifb` / `Mali-T720` (standardowy `SDL_CreateRenderer` wywoływał `SIGSEGV 139`). |
| **`SDL2` (zdarzenia i pady)** | Obsługa `Retro Games LTD THEGamepad` (krzyżak, osie analogowe, `HAT`, fallback `Joystick`, `auto-repeat`) i `SDL_WaitEventTimeout` (`~0%` CPU w spoczynku). |
| **`stb_image.h` (`MIT`/Public Domain)** | Lekki, jednopikowy dekoder PNG/JPEG/BMP dla okładek bez ciężkich bibliotek zewnętrznych. |
| **Wbudowany dekoder `IFF/ILBM` (`MIT`)** | Natywne czytanie amigowych okładek `.iff` prosto z paczki `AGS` (bez `ffmpeg`). |
| **`AmigaDOS` (`DH0:C/Assign`, `List`, `Execute`, `Resident Copy PURE`, `AmiQuit`)** | Ekstraktor 100% offline działający na samym `THEA1200` (indeksy `AGS`, `AMiNIMiga`, `AmigaVision` + `covers_ags.tar`). |
| **`Redquark Amiberry-Lite` (z konsoli)** | Wbudowany emulator Amigi na `THEA1200` uruchamiany z `--model` i `--config-overlay` (z obsługą `whdload_db.xml`, `cpu_24bit_addressing=false`, mapowania `CD32` i auto-detekcji RDB `RDSK`). |
| **`Python 3` (`tools/*.py`)** | Przygotowanie baz `metadata.db` (`13 254` wpisów) i `whdload_db.xml` (`11 454` gier) offline na PC. |
| **`SquashFS` (`.sqxz`)** | Opcjonalne pakiety 64-bit Linux (`desktop`, `dev`, `media`, `amiberry8`) oraz opcjonalny montaż okładek `covers_amiga.sqxz` w trybie `ro`. |
| **`Containerfile` (Podman/Docker)** | Powtarzalne budowanie paczek `armhf` i opcjonalnych `aarch64` poza konsolą. |
| **Licencja `MIT`** | Pełna swoboda dystrybucji — zero kodu `AGM`/`GPLv3`, zero ROM-ów i zero paczek gier w repozytorium. |
