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

## Stan na 2027-01-02 (`main`)
- **`FULL` (`Amiberry-Lite`, 32-bit `armhf`, `JIT direct` + łata `beamcon`):**
  - `Nah_Supersonic_AGA_040` (`68040+FPU`, `JIT=16384`, `Z3=64 MB`, `1800 MHz`): **`49.3–49.6 kl/s`** przez `201 s` (`rc=0`, `ALSA underrun` ×5 vs ×17 na `indirect`).
  - `Aura3D_Battle_AGA_THEA1200` (`68040+FPU`, `JIT=16384`, `Z3=32 MB`, `1800 MHz`, `62 °C`): **`49.3 kl/s`** przez `45 s` (`NTSC mode dblscan`: `0`, `rc=0`).
  - `AstralFrontier_Solaris_AGA_PL` (`BEAMCON0=1B88`): po łacie `amiberry-lite-thea1200-beamcon.patch` `NTSC mode dblscan` spadł z **`4722` → `2`** (`ALSA underrun`: `40 → 2`, `rc=0`).
- **`060` (`run060.sh`, eksperymentalny):**
  - `nah-supersonic-compo.lha` (`231 s`, chłodna konsola `54–75 °C`, 0 throttlingu): **`45.2 kl/s` śr.** (`27–50`, `rc=0`).
  - `TBL_Rift_AGA.hdf`: **`44.2 kl/s` śr.** (`34–50`, `61–81 °C`, `rc=0`).
  - `TBL_Starstruck_AGA.hdf`: `48–49 kl/s` w 1. minucie, potem `27–32 kl/s` (`71–83 °C`, `rc=0`).
  - Benchmark i szczegóły: [Wydajność i zalecenia](Wydajnosc-i-zalecenia.md).
- **`STOCK`:** w `qemu-arm` (`6661035`, raport [TEST_STOCK_2027-01-02.md](../TEST_STOCK_2027-01-02.md)) i karuzeli (`562cd59`, `932e6c6`, `e20c975`, `d5b7be9`, `8854729`, `5d4d3ff`, `54b7c76`) potwierdzono brak `cycle_exact`, limit `Zorro III ≤ 32 MB` (`TBL_Starstruck_AGA` `3× rc=0` na konsoli) oraz `tbl-darkside.lha` (`rc=0`, `73 s`).
- **Logi na USB:** `HybridOS/amiberry_full.log` (`FULL`), `HybridOS/060/log_<nazwa>.log` (`060`), `HybridOS/carousel_stdout.log`, `HybridOS/game_last.cfg`, `HybridOS/hybridos_boot.log`, `HybridOS/packs_detected.txt`.
