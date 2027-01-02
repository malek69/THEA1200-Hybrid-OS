# Kronika projektu — THEA1200 Hybrid OS

[← Powrót do Home](Home.md) • [Emulatory i wydajność](Emulatory-i-wydajnosc.md) • [Dane techniczne i testy](THEA1200-dane-techniczne.md)

Zwięzła retrospektywa decyzji architektonicznych (ADR), przełomów i wniosków inżynierskich na drodze od pierwszego startu z USB do **`0.0.4-alpha`** (`2027-01-02`).

---

## 1. Jak projekt ewoluował

```mermaid
flowchart LR
    A["v0.0.1: TimeMachine USB + karuzela EGL"] --> B["v0.0.2-alpha: edytor, filtry AND, 060"]
    B --> C["v0.0.3-alpha: zapisy STOCK + zakładka LHA"]
    C --> D["v0.0.4-alpha: JIT direct, BEAMCON0 fix, 060 .lha + TBL"]
```

1. **`v0.0.1` — Fundament (`TimeMachine`):**
   - Start wyłącznie z USB (zero zapisów na `/dev/nandb` / eMMC), własna karuzela `32-bit armhf` z `EGL/GLESv2` (`Mali-T720`), ekstraktor offline paczek (`AGS`, `AMiNIMiga`, `AmigaVision`), licencja `MIT`.
2. **`v0.0.2-alpha` — Użyteczność i pierwszy `060`:**
   - Wyszukiwarka na żywo, filtry `AND`, edytor ustawień per tytuł i per format, przełącznik `STOCK / FULL` oraz eksperymentalny `060` (`64-bit Amiberry 8` + `libthea_fb060.so`).
3. **`v0.0.3-alpha` — Zapisy stanu i `.lha`:**
   - Zapisy stanu na `STOCK` (`4` sloty na tytuł, pytanie przy `HOME`), zakładka/filtr **LHA** (`--autoload` dla bazy `WHDLoad` oraz własny start dla `.slave` spoza bazy).
4. **`v0.0.4-alpha` — Optymalizacje i twarde pomiary (`2027-01-02`):**
   - `FULL`: włączony **`JIT direct` (`canbang`)** + naprawiona pętla **`varsync_changed` dla `BEAMCON0=1B88`**.
   - `060`: obsługa `.lha` z samym `.exe` i `.hdf` bez bibliotek 060 (`TBL`), `HBUnprot`, `T:`, `128 MB Z3`, domyślne turbo `1800 MHz` z ochroną termiczną i logami per tytuł.
   - `STOCK`: usunięcie `cycle_exact`, limit `Z3 ≤ 32 MB`, respektowanie ręcznego wyboru `STOCK` dla `.lha` z `.exe`, `DH2:Sys:boot-data.zip` i pełna ścieżka `"DH1:<exe>"`.
   - Dokumentacja skonsolidowana do **6 czystych polskich modułów** w `docs/wiki/`.

---

## 2. Kluczowe decyzje architektoniczne (ADR)

| Decyzja | Dlaczego |
|---|---|
| **`TimeMachine` (100% USB)** | Zero ryzyka uszkodzenia eMMC konsoli; po wyjęciu pendrive'a wraca stan fabryczny. |
| **Kopia `FULL` do `/tmp` + stempel `size+mtime`** | `exFAT` na `THEA1200` bywa montowany z `noexec`; stempel zapobiega uruchamianiu starej binarki z RAM po podmianie na USB. |
| **Główny cel optymalizacji: `FULL` (`32-bit armhf`)** | `68040 + FPU + JIT direct` mieści się w jednym rdzeniu `Cortex-A53` i trzyma stałe **`49.3–49.6 kl/s`**. `68060` zostaje eksperymentalny. |
| **Czysta licencja `MIT` + łaty `GPL-3.0`** | Własny kod na `MIT`; modyfikacje `Amiberry-Lite` jako 4 małe, czysto aplikujące się pliki `.patch` w `hybrid_os/build/`. |
| **Współpraca wielu agentów przez `git`** | Każdy temat to osobny, szczegółowo opisany commit po polsku; zero ukrytych zmian i zero dublowania pracy. |

---

## 3. Najważniejsze odkrycia i przełomy

1. **Bug `varsync_changed` w `Amiberry-Lite` (`BEAMCON0=1B88`):**
   - `init_hz()` ustawiało `varsync_changed = true` dla `beamcon0 & 0x80` i nigdy flagi nie zerowało (`varsync_changed--` było zakomentowane).
   - Skutek: `Solaris` i `Aura3D` (własny tryb bare-metal `MULTISCAN` `57.548 Hz`) resetowały wideo i dźwięk co każdą klatkę (`~2–4 FPS` na ekranie).
   - Efekt naprawy (`amiberry-lite-thea1200-beamcon.patch`): `NTSC mode dblscan` **`4722 → 2`**, `ALSA underrun` **`40 → 2`**, a `Aura3D_Battle_AGA` leci **`49.3 kl/s`** (`NTSC mode dblscan: 0`).
2. **JIT `direct` (`canbang`) był wyłączony w `Amiberry-Lite`:**
   - Włączenie dało **`151 → 79` (`1,9×`)** w `jitbench.s` i **>3× mniej underrunów `ALSA`** (`5` vs `17`) w `Nah_Supersonic_AGA_040` przy stałym suficie `PAL 50 Hz`.
3. **Throttling termiczny to główny hamulec `060`:**
   - W *Starstrucku* brakujące rozkazy JIT (`PROFILE_UNTRANSLATED_INSNS`) nie tłumaczyły spadku do `27–32 kl/s` (`~10–20` rozkazów/klatkę poza JIT).
   - Natomiast brak throttlingu `1800 → 1488 MHz` (`54–75 °C` vs `64–80 °C`) podniósł *Nah Supersonic (`.lha`)* z `32.5` do **`45.2 kl/s` (+39%)**.
4. **Rzeczywiste limity `STOCK` (`qemu-arm` + konsola):**
   - Brak rdzenia `CPU cycle-exact` (`cycle_exact=true` wywala emulator), `Z3 > 32 MB` kończy się segfaultem w `qemu-arm`, a `z3mem_size` bez `cpu_24bit_addressing=false` na `68020` jest po cichu ignorowane.

---

## 4. Czego się nauczyliśmy (pułapki)
- Nie wierzyć samym metrykom `SDL_RenderPresent` (`hybvideo: 20.4 kl/s` wyglądało jak `2–4 FPS` przez spam `NTSC mode dblscan`).
- Nie wierzyć brakowi błędu w `STOCK` (przyjmuje nawet `cpu_model=68999`).
- Przed testem na konsoli zawsze sprawdzać, czy karuzela faktycznie odświeżyła kopię binarki w `/tmp`.
- Trzymać dokumentację zwartą i w jednym miejscu — zamiast mnożyć luźne pliki `.md`.
- Nigdy nie używać `git push --tags` na repo z lokalnymi tagami roboczymi (`ts/*`).

---

## 5. Co dalej
- Retest `CNCD_Killer.lha` na konsoli (po poprawce `DH2:Sys` + `"DH1:<exe>"`) oraz sprawdzenie `ScoopexCyberia.lha` na `FULL`/`060`.
- Zgłoszenie łatki `amiberry-lite-thea1200-beamcon.patch` jako PR do upstream `Amiberry` / `Amiberry-Lite`.
- Odświeżanie `/tmp/hyb_lib_armhf` po `size + mtime` (jak dla `/tmp/hyb_amiberry_full`).
- Opcjonalne chłodzenie (radiator / cichy wentylator 5 V) do stabilnego `1800 MHz` w długich sesjach.
