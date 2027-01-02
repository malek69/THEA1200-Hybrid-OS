# THEA1200 Hybrid OS 0.0.4-alpha — JIT direct, naprawa BEAMCON0 i testy na konsoli

**100% USB (`TimeMachine`), zero zapisów na eMMC, kod projektu `MIT`, bez ROM-ów i paczek gier.**

## Aktualizacja z 0.0.3-alpha
Pobierz `THEA1200_Hybrid_OS_0.0.4-alpha_aktualizacja.zip`, rozpakuj na główny katalog pendrive'a i zastąp pliki.
Zapisy, ustawienia, ulubione, okładki, indeks i bazy gier zostają.

Nowa instalacja: pełna paczka `THEA1200_Hybrid_OS_0.0.4-alpha.zip`.

---

## Najważniejsze wyniki z prawdziwego `THEA1200` (`2027-01-02`)

### 1. `FULL` (`Amiberry-Lite`, 32-bit `armhf`) — **JIT `direct`** + naprawa **`BEAMCON0=1B88`**
- **JIT `direct` (`canbang`):**
  - Test syntetyczny pamięci (`qemu-arm`, `jitbench.s`): **`151 → 79` (`1/50 s`)** — **1,9× szybciej**, identyczna suma kontrolna `5C13C6C0`.
  - Na konsoli (`Nah_Supersonic_AGA_040`, `68040 + FPU`, `JIT=16384`, `Z3=64 MB`, `1800 MHz`):
    | Tryb | Czas | `hybvideo` (kl/s) | `ALSA underrun` |
    |---|---:|---:|---:|
    | **`JIT direct`** | `201 s` | **`49.3–49.6`** (`19` próbek) | **`5`** |
    | `JIT indirect` | `223 s` | `49.3–49.7` (`21` próbek) | `17` |
  - Oba tryby trafiają w sufit `PAL 50 Hz`, ale **`direct` ma ponad 3× mniej underrunów dźwięku (`5` vs `17`)**.
  - Linia **`THEA: JIT direct ON`** jest teraz widoczna bezpośrednio w `HybridOS/amiberry_full.log` (`stderr`).
  - Bezpieczny wyłącznik: pusty plik `HybridOS/full_indirect.on`.
- **Naprawa pętli `varsync_changed` dla `BEAMCON0=1B88`** (`amiberry-lite-thea1200-beamcon.patch`):
  - Silnik bare-metal (*Astral Frontier: Solaris*, *Aura3D Battle*) świadomie ustawia `BEAMCON0=1B88` (`57.548 Hz`, `824×483`). `Amiberry-Lite` nigdy nie zerował `varsync_changed` dla `beamcon0 & 0x80` i co każdą klatkę resetował wideo i dźwięk.
  - **`AstralFrontier_Solaris_AGA_PL` po naprawie (na żywym `THEA1200`):**
    | Metryka | Przed łatą | Po łacie |
    |---|---:|---:|
    | `NTSC mode dblscan` | `4722` | **`2`** (redukcja **2361×**) |
    | `SNDRATE` | `4724` | **`4`** |
    | `RTGFREQ` | `4723` | **`3`** |
    | `ALSA underrun` | `40` | **`2`** |
  - **`Aura3D_Battle_AGA_THEA1200` na `FULL` (`68040 + FPU`, `JIT direct`, `Z3=32 MB`, `1800 MHz`, `62 °C`):**
    - **`49.3 / 49.3 / 49.3 kl/s`** (stałe pełne `PAL 50 Hz`), `NTSC mode dblscan`: **`0`**, `ALSA underrun`: **`5`**, `rc=0`.

### 2. `STOCK` (wbudowany emulator konsoli + zapisy stanu)
- Automatyczne usuwanie `cycle_exact=true` / `cpu_cycle_exact=true` (brak rdzenia CPU cycle-exact w binarce konsoli).
- Limit **`Zorro III ≤ 32 MB`** ze wszystkich źródeł (baza, paczki, `.cfg` przy grze, edytor) — potwierdzone na konsoli na **`TBL_Starstruck_AGA`** (`z3mem_size=32`, **`3× rc=0`**, zero segfaultu).
- Ręczny wybór **`STOCK`** w edytorze dla `.lha` z samym `.exe` jest respektowany (`68040` + domyślnie `2M Chip + 8M Fast + 32M Z3`, potwierdzone na **`tbl-darkside.lha`**, `73 s`, `rc=0`).
- Raport z macierzy testów w `qemu-arm` (`22` tytuły bez crasha): [docs/TEST_STOCK_2027-01-02.md](TEST_STOCK_2027-01-02.md).

### 3. `060` (eksperymentalne — `run060.sh`, `64-bit Amiberry 8`)
- Dema **`.lha` z samym `.exe`** (bez `.slave`) oraz **`.hdf` bez bibliotek 060** (np. TBL) startują automatycznie z `SetPatch`, `68060.library`, `mmu.library` z `HybridOS/060/`, przypisaniem `T:`, `HBUnprot` (`RWED`) i **`128 MB Zorro III`**.
- Domyślne turbo **`1800 MHz`** ze strażnikiem temperatury (`80 °C` / `74 °C`, wyłącznik `060/turbo.off`) oraz osobne logi `HybridOS/060/log_<nazwa>.log`.
- **Pomiary z prawdziwej konsoli (wszystkie `rc=0`, 0 pominiętych klatek):**
  | Demo | Śr. FPS (min–max) | Temp (°C) | Uwagi |
  |---|---:|---:|---|
  | `nah-supersonic-compo.lha` (chłodna, `231 s`) | **`45.2`** (27–50) | `54–75` | `45/45` próbek na `1800 MHz` (**0 throttlingu**) |
  | `nah-supersonic-compo.lha` (ciepła) | `32.5` (27–43) | `64–80` | throttling przy `80 °C` |
  | `TBL_Rift_AGA.hdf` | **`44.2`** (34–50) | `61–81` | z dołożonym `SetPatch` + `68060.library` |
  | `TBL_Starstruck_AGA.hdf` | `48–49` → `27–32` | `71–83` | cięższa scena po ~55 s + throttling |
- **Benchmark 5 wariantów (`TBL_Starstruck_AGA`):** `1baza` (`cpu_no_unimplemented=true`) wygrywa (`45.2 kl/s`); `cpu_threaded=true` jest 2× wolniejszy (`21.5 kl/s`); dźwięk kosztuje ~`1 kl/s`.

### 4. Karuzela i jakość wykonania
- Automatyczne odświeżanie `/tmp/hyb_amiberry_full` po zmianie binarki na USB (stempel `st_size + st_mtime` w `/tmp/hyb_amiberry_full.ver`).
- `prepare_lha060()` montuje `DH2:Sys:boot-data.zip` (`C:Execute`, `Assign C:/Libs: ADD`, `T: RAM:`) i wywołuje `"DH1:<exe>"` (obsługa skryptów `.exe` jak `CNCD_Killer`).
- Poprawka `chips[] = {0,1,2,4,8,16}` (`8 MB Chip RAM` na `FULL`) oraz mylących etykiet `4M Chip` → `2M Chip` w `ED_MEMS`.

---

## Ograniczenia
- Zapisy stanu działają tylko na **`STOCK`**. `FULL` i `060` ich nie mają.
- `060` jest **eksperymentalny** (pojedynczy rdzeń `Cortex-A53` i temperatura — zalecane chłodzenie).
- `CNCD_Killer.lha` (po dodaniu `DH2:Sys` i `DH1:<exe>`) czeka na retest; `ScoopexCyberia.lha` na `STOCK` zwróciło `rc=1` po `34–35 s`.
- Wersja `alpha`.

## Dokumentacja
- Pełne wyniki i zalecenia: [docs/wiki/Wydajnosc-i-zalecenia.md](wiki/Wydajnosc-i-zalecenia.md)
- Testy `STOCK`: [docs/TEST_STOCK_2027-01-02.md](TEST_STOCK_2027-01-02.md)
- Emulatory i `060`: [docs/wiki/060.md](wiki/060.md), [docs/wiki/Wlasne-dema-060.md](wiki/Wlasne-dema-060.md)
