# Rozwiązywanie problemów i logi

[← Powrót do Home](Home.md) • [Dane techniczne i testy →](THEA1200-dane-techniczne.md)

| Problem | Rozwiązanie |
|---|---|
| Czarny ekran po starcie | Sprawdź, czy pendrive ma oficjalną paczkę `THEA1200 WHDLoad` (`exFAT` albo `FAT32 MBR`). |
| Brak nowych gier na liście | `MENU → Odśwież USB`. |
| Gra nie zapisuje stanu | Zapisy działają tylko na **`STOCK`** (nie na `FULL` ani `060`). |
| Demo `060` rusza na `68040` | Brak `HybridOS/run060.sh`, `thea_amiberry8_a53.sqxz` albo plików w `HybridOS/060/` (`SetPatch`, `68060.library`, `mmu.library`). |
| Wyjście z dema `060` | Mały przycisk pada przez `1 s`, `L+R` przez `2 s` albo `F10`. |
| Wolniejsze `060` w ciężkich demach | Przy `80 °C` strażnik zbija zegar `1800 → 1488 MHz` — zapewnij chłodzenie. |
| Problemy po włączeniu `JIT direct` na `FULL` | Utwórz pusty plik `HybridOS/full_indirect.on` (wraca do trybu `indirect`). |
| `STOCK` wywala na `cycle_exact` / `Z3 > 32 MB` | Zaktualizuj karuzelę do `0.0.4-alpha` (sama usuwa `cycle_exact` i ucina `Z3` do `32 MB`). |

## Logi diagnostyczne na pendrivie (`HybridOS/`)
- **`carousel_stdout.log`** — start karuzeli, `EGL/GLESv2`, pad, linia `launch: ... | emu=... | model=...`, `amiberry rc=`, temperatura `1800 MHz`.
- **`game_last.cfg`** — ostatnio wygenerowana konfiguracja gry.
- **`amiberry_full.log`** — pełny log `FULL` (`THEA: JIT direct ON/OFF`, `hybvideo: ... klatek/s`, `ALSA underrun`).
- **`060/log_<nazwa>.log`** — osobny log każdego tytułu `060` (`[fb060]` klatki/s, temperatura, zegar).
- **`hybridos_boot.log`** — start systemu i podmiana `whdload_db.xml`.
- **`linux_diag.log`** — `free`, `mount`, `ldd`, `dmesg`.
- **`packs_detected.txt`** — raport ostatniego skanu USB.
