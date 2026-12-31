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
   - `Assign C: / T: / ENV:` + `Resident DH0:C/Copy PURE` + `DH0:C/Execute` + automatyczne zamykanie przez **`HBOOT0:AmiQuit`**,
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
| **3** | Paczka `.cfg` (`AGS`/`AMiNIMiga`/`AmigaVision`) | Dyski `hardfile2=` / `filesystem2=`, `cpu_model` + gwarantowane minimum **`8 MB Chip + 8 MB Fast + 64 MB Z3`**. |
| **4** | `HybridOS/metadata.db` (`13 254` wpisów) | Rok (`11 623` z rokiem!), gatunek, wydawca/grupa, kraj `[PL]`/`[DE]`/`[FI]`…, `Top200`, opis. |

**Kickstarty (oryginalne z THEA1200):**
- Standardowo: `/usr/share/amiberry/kickstarts/kick40068.A1200` (fallback `THEA1200/Kickstarts/kick40068.A1200`).
- Gry `CD32`: `THEA1200/Kickstarts/kick40060.CD32`.
- Paczka `AmigaVision`: `AmigaVision/AmigaVision.rom`.

**Wydajność:**
- Kompilacja karuzeli: `32-bit armhf`, `-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4 -mfloat-abi=hard`, `EGL/GLESv2` (`Mali-T720`), ring-cache `16` okładek w RAM, `SDL_WaitEventTimeout` (`~0%` CPU w spoczynku).
- Podczas gry: **`TURBO 1800 MHz` (`performance`)** + `drop_caches=3` + `nice -10` + ochrona termiczna **`82 °C`**.

---

## 5. Sterowanie

### Pad `THEGamepad` (D-pad, osie analogowe, `HAT`, fallback `Joystick`, płynny `auto-repeat`)
- **Na liście:** `↑`/`↓` wybór • `←`/`→` strona (`±12`) • `L`/`R` zakładka • **`A`** start • **`Y`** Ulubione • **`X`** okno `SZUKAJ` • **`MENU` (`START`)** menu główne
- **W oknie `SZUKAJ` (klawiatura ekranowa `QWERTY`):** krzyżak wybór znaku • **`A`** wpisz/kliknij • **`Y`** usuń znak • **`B`** anuluj • **`MENU`** zatwierdź i dodaj jako chipy `AND`
- **W Panelu Filtrów (`MENU → Filtry`):** krzyżak wybór kafelka • **`A`** dodaj/usuń chip (`Demo`, `Game`, `App`, `AGA`, `CD32`, `A500–A4000`, `80s–2020s`, `2023–2026`, `AGS`, `AMiNIMiga`, `AmigaVision`, `Demos`) • **`Y`** wyczyść • **`X`** wpisz tekst • **`B`** gotowe

### Przykłady wyszukiwań (`X` / `F2`)
- **`demo 2024`** • **`demo [PL]`** • **`demo [FI]`** • **`Top200`** • **`Spaceballs`** • **`Nah-Kolor`** • **`Banshee`**

### Skróty klawiszowe
`F1` Ulubione • `F2` szukaj • `F4` sortowanie • `F5` odśwież USB • `F8` panel filtrów • `F9` usuń ostatni filtr • `F10` ekstrakcja paczek offline • `Tab`/`Shift+Tab` zakładki • `PageUp`/`PageDown` strona

---

## 6. Opcjonalne pakiety 64-bitowego Linuxa (`aarch64`)

Do samej Amigi **nie są potrzebne** (Wi-Fi, BT i pady obsługuje jądro `Linux 3.10.65`). Do pobrania opcjonalnie z GitHub Releases:
- `thea_desktop_a53.sqxz` (~`30 MB`) — lekki pulpit
- `thea_dev_a53.sqxz` (~`51 MB`) — narzędzia deweloperskie
- `thea_media_a53.sqxz` (~`177 MB`) — kodeki i multimedia
- `thea_amiberry8_a53.sqxz` (~`19 MB`) — Amiberry 8 (64-bit)

---

## 7. Diagnostyka i logi na USB
- **`HybridOS/hybridos_boot.log`** — start systemu, rozpakowanie `.gz`, podmiana `whdload_db.xml`
- **`HybridOS/carousel_stdout.log`** — `EGL/GLESv2`, wykryty pad, liczba okładek/metadanych, uruchamiane `.slave`/`.hdf`, temperatura `TURBO 1800 MHz`
- **`HybridOS/packs_detected.txt`** — raport ostatniego skanu USB
