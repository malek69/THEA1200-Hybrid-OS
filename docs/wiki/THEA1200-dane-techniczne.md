# THEA1200 — dane techniczne, testy i wytyczne

[← Powrót do Home](Home.md) • [Emulatory i wydajność →](Emulatory-i-wydajnosc.md)

## 1. Sprzęt i system konsoli
| Element | Specyfikacja |
|---|---|
| SoC / CPU | `Allwinner H6` (`sun50iw6p1`), `4× Cortex-A53` (`480–1800 MHz`) |
| RAM | `471 MB`, **brak swapu** |
| GPU / wideo | `Mali-T720`, bezpośredni **`malifb` / `libmalifb.so`** (`32-bit armhf`, brak Xorg/Wayland) |
| Jądro / audio | `Linux 3.10.65` (`aarch64`), `ALSA sndhdmi` |
| System plików USB | `exFAT` (bywa montowany z `noexec` → kopia `FULL` do `/tmp/hyb_amiberry_full`) |
| Pad | `Retro Games LTD THEGamepad` |

---

## 2. `Redquark Amiberry-Lite` (`STOCK`) — parametry z dumpa konsoli
- **Kickstarty (wyłącznie z kropką `.`!):**
  - `THEA1200/Kickstarts/kick40068.A1200` (A1200/AGA)
  - `THEA1200/Kickstarts/kick40060.CD32` + `kick40060.CD32_EXT` (`CD32`)
  - `kick34005.A500` / `kick37175.A500` / `kick40063.A600` (`68000`)
- **Geometria `.hdf`:** nagłówek `RDSK` → `0,0,0,512`; zwykła partycja `DOS\1` → `32,1,2,512`.
- **Wyjście padem:** nie nadpisywać przycisku `guide` (blokuje wyjście z emulatora).
- **Ważne flagi CLI:** `--model A1200R310`, `--config-overlay <plik>`, `--autoload <plik>`, `-G`, `-ssoe`, `-W DEVNAME:hardfile`, `-r <kick>`, `-K <ext>`, `-c <512KB>`, `-F <MB>`, `-Z <MB>`.
- **Odkrycia z `RetroIsTheNewBlack/thea1200` (`v3.5`):** `z3mem_start=0x40000000`, `cpu_no_unimplemented=true`, `fpu_no_unimplemented=true`, `amiberry.open_gui=F10`.

### Tabela kompatybilności `STOCK` (`qemu-arm` + konsola, `2027-01-02`)
| Ustawienie | Wynik |
|---|---|
| `CPU 68000 / 68020 / 68030 / 68040` | **działa** |
| `CPU 68010` (z kickstartem A1200) | nie startuje (`rc=23`) |
| `CPU 68060` | nie działa (`rc=1` na konsoli; użyj `060`) |
| `JIT` (`cachesize + force_jit`) na `68020/68040` | **działa** (`8192` log pokazuje jako `16384`) |
| `cycle_exact=true`, `cpu_cycle_exact=true` | **wywala** (*no CPU emulation cores available*) — karuzela je usuwa |
| `cpu_memory_cycle_exact`, `blitter_cycle_exact`, `cpu_compatible` | start działa |
| `Chip 1 / 2 / 4 MB` (`chipmem_size=2/4/8`) | **działa** (`Chip 8 MB` na konsoli dawało `rc=1`) |
| `Fast 8 MB` | **działa** |
| `Zorro III 16 / 32 MB` (`cpu_24bit_addressing=false`) | **działa** (bez `cpu_24bit_addressing=false` na `68020` po cichu ignorowane!) |
| `Zorro III 64 / 256 MB` | w `qemu-arm` **Segmentation Fault** — karuzela ucina `STOCK` do `32 MB` |
| `RTG 8 MB` (`gfxcard_size=8`) | pamięć się mapuje; obraz niesprawdzony |
| `Chipset ECS / AGA`, model `CD32` | **działa** |
| `--model A4000` | w `argv[]` na konsoli dawało `rc=1` (w `qemu` z kick A1200 rusza) — używaj `A1200R310` |
| `joyport cd32joy / mouse`, `bsdsocket_emu` | start działa, zachowanie niesprawdzone |

*(Nieznane opcje, nawet `cpu_model=68999`, są przyjmowane bez błędu.)*

---

## 3. Potwierdzone testy na żywym `THEA1200` (`0.0.4-alpha`)

### `FULL` (`Amiberry-Lite 5.9.7`, `32-bit armhf`, `JIT direct` + łata `beamcon`)
- `THEA: JIT direct ON` potwierdzone w `HybridOS/amiberry_full.log`.
- **`Nah_Supersonic_AGA_040`** (`68040+FPU`, `JIT=16384`, `Z3=64 MB`, `1800 MHz`): **`49.3–49.6 kl/s`**, `ALSA underrun` ×5 (`direct`) vs ×17 (`indirect`), `rc=0` (`201 s`).
- **`Aura3D_Battle_AGA_THEA1200`** (`68040+FPU`, `JIT direct`, `Z3=32 MB`, `1800 MHz`, `62 °C`): **`49.3 kl/s`**, `NTSC mode dblscan`: **`0`**, `rc=0` (`45 s`).
- **`AstralFrontier_Solaris_AGA_PL`** (`BEAMCON0=1B88`): po łacie `beamcon` `NTSC mode dblscan` **`4722 → 2`**, `ALSA underrun` **`40 → 2`**, `rc=0` (`190 s`, `8 s`).

### `STOCK` (karuzela z `Z3 ≤ 32 MB`, bez `cycle_exact`)
- **`TBL_Starstruck_AGA`** na `STOCK`: `game_last.cfg` ma `z3mem_size=32`, `cpu_model=68040`, `cpu_24bit_addressing=false` → **`3× rc=0`** (`7 s`, `7 s`, `9 s`, `60 °C`), zero segfaultu.
- **`Demos/test_lha/`:**
  - `tbl-darkside.lha` (`exe darkside.exe`): **`rc=0`** (`73 s`, `60 °C`).
  - `CNCD_Killer.lha` (`Killer.exe` to 44 B skrypt AmigaDOS): dodano `DH2:Sys:boot-data.zip` + `DH1:<exe>` (`54b7c76`), czeka na retest.
  - `ScoopexCyberia.lha` (`exe Cyberia.exe`): `rc=1` po `34–35 s` na `STOCK`.
- **Inne klasyki `rc=0`:** `Eon`, `DesertDream`, `CapturedDreamsAGA`, `Darkage_BookInAir_AGA`, `Loonies_BendBlitter_AGA`, `Mystic_LupusAnimus_AGA`, `Scoopex_Stingray_AGA`, `9 Fingers`, `IK+ CD32`, `LoveAGA` (`AGS`), zapisy stanu (`4` sloty).
- **`qemu-arm` (`virtual/`):** `22` tytuły bez crasha przez ~60 s.

### `060` (`run060.sh`, eksperymentalny)
- **`nah-supersonic-compo.lha`** (`231 s`, chłodna konsola `54–75 °C`): **`45.2 kl/s` śr.** (`27–50`), `45/45` na `1800 MHz` (`rc=0`).
- **`TBL_Rift_AGA.hdf`**: **`44.2 kl/s` śr.** (`34–50`, `61–81 °C`, `rc=0`).
- **`TBL_Starstruck_AGA.hdf`**: `48–49` → `27–32 kl/s` (`71–83 °C`, `rc=0`).

---

## 4. Aktualne wytyczne projektu i współpracy
1. **Bezpieczeństwo (`TimeMachine`):** zero zapisów na `/dev/nandb` / eMMC konsoli.
2. **Licencja:** własny kod `MIT`; opcjonalne binarki `FULL`/`060` w paczce na `GPL-3.0` (z kompletem łat w `licenses/`). Zero ROM-ów i paczek gier w repozytorium.
3. **Priorytet emulatorów:** `STOCK` (domyślny + zapisy) → `FULL` (główny cel optymalizacji) → `060` (eksperymentalny + zalecane chłodzenie).
4. **Praca w repo (`git`):**
   - przed każdą zmianą i po niej: `git log -n 5` i `git status`,
   - małe, rozdzielne commity (jeden temat = jeden commit) z pełnym opisem po polsku (co, wyniki testów, co niesprawdzone, co dalej),
   - zmiany wyłącznie na pendrivie (`game_profiles.tsv`, `full_indirect.on`) zawsze jawnie opisywać,
   - zero `git push` bez zgody użytkownika.
5. **Dokumentacja:** trzymać tylko te **6 modułów w `docs/wiki/`**, aktualizować istniejące strony zamiast tworzyć nowe duplikaty.
