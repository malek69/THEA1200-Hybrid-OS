# Emulatory i wydajność (`STOCK`, `FULL`, `060`)

[← Powrót do Home](Home.md) • [Dane techniczne i testy →](THEA1200-dane-techniczne.md)

## Który emulator wybrać
| Emulator | Co to jest | Kiedy używać | Zapisy stanu |
|---|---|---|---|
| **STOCK** | fabryczny `Amiberry-Lite` konsoli | domyślnie (gry `WHDLoad`, `A500`/`A1200`, `CD32`, `.lha` ze `.slave`) | **TAK** (4 sloty) |
| **FULL** | `Amiberry-Lite 5.9.7` (`32-bit armhf`, `JIT direct` + łata `beamcon`) | cięższe dema `68020`/`68040`, `Z3 64 MB`, silnik bare-metal (`BEAMCON0=1B88`) | nie |
| **060** | `64-bit Amiberry 8` (`run060.sh`, **eksperymentalny**) | dema wymagające `MC68060` (`.hdf` i `.lha` z samym `.exe`) | nie |

### Zasady przełączania
- Globalny wybór: `MENU → Emulator: Stock / Full (USB)` (zapis w `HybridOS/emu_mode.txt`).
- Per tytuł: edytor ustawień gry (`Globalna` / `STOCK` / `FULL`).
- Ręczny wybór **`STOCK`** dla `.lha` z samym `.exe` jest respektowany (`68040` + domyślnie `2M Chip + 8M Fast + 32M Z3`).
- `FULL` automatycznie odświeża `/tmp/hyb_amiberry_full` po zmianie binarki na USB.

---

## `FULL`: **JIT `direct`** i naprawa **`BEAMCON0=1B88`**

### JIT `direct` (`canbang`)
Łata `hybrid_os/build/amiberry-lite-thea1200-jit.patch` włącza bezpośredni dostęp JIT do pamięci (wyłącznik awaryjny: pusty plik `HybridOS/full_indirect.on`). Linia **`THEA: JIT direct ON/OFF`** wypisywana jest na `stderr` i widoczna na początku `HybridOS/amiberry_full.log`.

- **Test syntetyczny (`qemu-arm`, `jitbench.s`):** `151 → 79` (`1/50 s`, **1,9× szybciej**, ta sama suma `5C13C6C0`).
- **Konsola — `Nah_Supersonic_AGA_040` (`68040 + FPU`, `JIT=16384`, `Z3=64 MB`, `1800 MHz`):**

| Tryb | Czas | `hybvideo` (kl/s) | `ALSA underrun` |
|---|---:|---:|---:|
| **`JIT direct`** | `201 s` | **`49.3–49.6`** (`19` próbek) | **`5`** |
| `JIT indirect` | `223 s` | `49.3–49.7` (`21` próbek) | `17` |

*(Oba tryby dochodzą do sufitu `PAL 50 Hz`, ale `direct` ma ponad 3× mniej underrunów dźwięku.)*

### Naprawa `BEAMCON0=1B88` (`amiberry-lite-thea1200-beamcon.patch`)
Własny silnik bare-metal (*Astral Frontier: Solaris*, *Aura3D Battle*) świadomie programuje `BEAMCON0=1B88` (`57.548 Hz`, `824×483`). `Amiberry-Lite` nigdy nie zerował flagi `varsync_changed` dla `beamcon0 & 0x80` i co klatkę robił pełny reset wideo i dźwięku.

| `AstralFrontier_Solaris_AGA_PL` (`FULL`) | Przed łatą | Po łacie |
|---|---:|---:|
| `NTSC mode dblscan` | `4722` | **`2`** |
| `SNDRATE` | `4724` | **`4`** |
| `RTGFREQ` | `4723` | **`3`** |
| `ALSA underrun` | `40` | **`2`** |

`Aura3D_Battle_AGA_THEA1200` na `FULL` (`68040 + FPU`, `JIT direct`, `Z3=32 MB`, `1800 MHz`, `62 °C`): **`49.3 / 49.3 / 49.3 kl/s`**, `NTSC mode dblscan`: **`0`**, `rc=0`.

---

## `060`: dema na `MC68060` (eksperymentalne)

### Jak uruchomić własne dema `.hdf` i `.lha`
Wrzuć **raz** swoje własne pliki do katalogu `HybridOS/060/`:
```text
HybridOS/060/SetPatch         (z Twojego AmigaOS 3.1)
HybridOS/060/68060.library    (z MMULib)
HybridOS/060/mmu.library      (z MMULib)
```
Wtedy `HybridOS/run060.sh` obsługuje:
- obrazy **`.hdf`** (z `cpu_model=68060` w `.cfg` — także bez wbudowanych bibliotek 060, np. TBL: sam dokłada `SetPatch`, `68060.library`, `mmu.library`, `T:` i `HBUnprot`),
- luźne **`.lha` z samym `.exe`** (bez `.slave`, oznaczane znaczkiem `060`).

Pamięć: `2 MB Chip`, `8 MB Fast`, **`128 MB Zorro III`**. Wyjście: mały przycisk pada przez `1 s`, `L+R` przez `2 s` albo `F10`.

### Zalecenia i chłodzenie
- Turbo **`1800 MHz`** jest domyślne dla `060` (wyłącznik: pusty plik `HybridOS/060/turbo.off`).
- Przy `80 °C` strażnik zbija zegar na `1488 MHz` i przywraca od `74 °C` w dół.
- **Chłodzenie realnie pomaga:** utrzymanie temperatury poniżej `80 °C` podniosło *Nah Supersonic (`.lha`)* z `32.5` do **`45.2 kl/s` (+39%)**.

### Pomiary z konsoli (`060`, wszystkie `rc=0`)
| Demo | Śr. FPS (min–max) | Temp (°C) | Uwagi |
|---|---:|---:|---|
| `nah-supersonic-compo.lha` (chłodna, `231 s`) | **`45.2`** (27–50) | `54–75` | `45/45` próbek na `1800 MHz` (0 throttlingu) |
| `nah-supersonic-compo.lha` (ciepła) | `32.5` (27–43) | `64–80` | częsty throttling |
| `TBL_Rift_AGA.hdf` | **`44.2`** (34–50) | `61–81` | z dołożonym `SetPatch` + `68060.library` |
| `TBL_Starstruck_AGA.hdf` | `48–49` → `27–32` | `71–83` | cięższa scena po ~55 s + throttling |

### Benchmark 5 wariantów (`TBL_Starstruck_AGA`)
| Wariant | Lżejsza część | Cięższa część |
|---|---:|---:|
| **`1baza`** (`cpu_no_unimplemented=true`, `cache=16 MB`) | **`48–49`** | **`30–31`** |
| bez dźwięku (`sound_output=none`) | `49` | `29–32` |
| bufor JIT `8 MB` | `46–49` | `27–32` |
| emulacja brakujących rozkazów 060 | `46–49` | `27–29` |
| procesor na osobnym wątku (`cpu_threaded=true`) | `19–24` | `16–24` |

Pomiar `PROFILE_UNTRANSLATED_INSNS` w `qemu`: JIT tłumaczy prawie wszystko (`~10–20` rozkazów/klatkę poza JIT; bufor nie jest w kółko czyszczony; wyjątek w późnej scenie: `MOVE CCR`). Wąskim gardłem `060` jest pojedynczy rdzeń `Cortex-A53` i temperatura.
