# Potwierdzone wyniki benchmarków i dane sprzętowe THEA1200

Wszystkie dane pochodzą z uruchomienia natywnego, statycznego **`thea_fb_launcher_aarch64`** (`Workbench 1.2`) bezpośrednio na prawdziwej konsoli **THEA1200** (`redquarksix`) w trybie **TimeMachine** (zero zapisu na `/dev/nandb`).

## Specyfikacja potwierdzona na żywo
- **SoC / CPU:** Allwinner H6 (`sun50iw6`), **4× ARM Cortex-A53** (`aarch64`), domyślnie **`1488 MHz` (`performance`)**, dostępny zegar **`1800 MHz`**.
- **Jądro:** `Linux 3.10.65 #1 SMP PREEMPT aarch64` (`29` załadowanych modułów w lekkim trybie).
- **Biblioteka C:** `libc-2.31.so` (Buildroot 2020).
- **GPU i sterownik:** **ARM Mali-T720** (`mali_kbase`), wersja **`r14p0-01rel0 (UK version 10.6)`**.
- **API graficzne:** `EGL` + `OpenGL ES 2.0` (`libmali.so`), `SDL2 2.0.9`, `SDL3 3.4.20`, `/dev/fb0` **`1280×720@32bpp`**. Brak `Vulkan` i brak `DRM/DRI`.
- **Audio:** ALSA `0 [sndhdmi]: sndhdmi`.
- **Kontrolery:** `5` urządzeń `/dev/input/event*`.
- **Pamięć wewnętrzna:** `/dev/nandb` montowane **`ext4 ro`**.
- **USB (`HYBRIDOS`):** `/dev/sda1` (`vfat rw`), `7576 / 7663 MB` wolne.

## Wyniki wydajności (1488 MHz, lekki tryb Hybrid OS)
| Test | Wynik | Temperatury |
|---|---|---|
| **CPU 4 rdzenie** (`20 mln op/rdzeń`) | **`1162,3 MOPS`** (`68,8 ms`) | CPU **`55 → 57 °C`**, GPU **`54 → 55 °C`** |
| **RAM zapis (`32 MB`)** | **`983 MB/s`** (`32,6 ms`) | — |
| **RAM odczyt (`32 MB`)** | **`1068 MB/s`** (`29,9 ms`) | — |
| **Zużycie RAM (idle)** | **`105 / 471 MB` (`22%`)** | bufory `136 MB` |

*(Uwaga: w Workbench 1.2 test 1 rdzenia został zoptymalizowany przez GCC `-O2` do `0.0 ms`; od Workbench 1.3 dodana jest bariera `__asm__ volatile("" : "+r"(x))` zapewniająca w pełni miarodajny wynik `1C` vs `4C`.)*
