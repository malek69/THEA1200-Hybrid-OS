# Wydajność na THEA1200: wyniki testów i zalecenia

[← Powrót do Home](Home.md)

Stan na 2027-01-02. Liczby z konsoli pochodzą z logów, PAL = 50 klatek/s.

## Który emulator
| Emulator | Status | Kiedy |
|---|---|---|
| **STOCK** | podstawowy | domyślnie; jedyny z zapisami stanu |
| **FULL** | zoptymalizowany pod THEA1200 | tytuły na 68020/68040, które nie działają lub zwalniają na STOCK |
| **060** | **eksperymentalny** | dema na 68060; pełnej płynności ta konsola nie daje |

## Zalecenia
- **Chłodzenie (zalecane przy 060).** Przy 80°C skrypt obniża zegar z 1800 na 1488 MHz, a w ciężkich demach dzieje się to często. Zapewnij przepływ powietrza; radiator lub wentylator mogą pomóc (zysku jeszcze nie zmierzono, w najlepszym razie ok. 20%).
- Po zmianie plików na pendrivie wysuwaj go bezpiecznie.
- Na FULL nie używaj zapisów stanu.

## FULL: bezpośredni dostęp JIT do pamięci
Amiberry-Lite nigdzie nie włączał `canbang`, więc JIT zawsze sięgał do pamięci okrężnie. Łata `hybrid_os/build/amiberry-lite-thea1200-jit.patch` to włącza.

Test w emulatorze ARM (`qemu-arm`), program `hybrid_os/build/jitbench.s` (kopiowanie pamięci + odczyty i zapisy rejestrów sprzętu):

| | czas (1/50 s) | suma kontrolna |
|---|---|---|
| przed (indirect) | 151 | 5C13C6C0 |
| po (direct) | 79 | 5C13C6C0 |

To test syntetyczny, mocno obciążający pamięć. W grach i demach zysk będzie mniejszy.

### Wyniki z konsoli (2027-01-02)
- **`Nah_Supersonic_AGA_040` (`FULL`, `68040 + FPU`, `JIT=16384`, `Z3=64 MB`, `1800 MHz`, czysty `PAL 50 Hz`):**
  | Tryb | Czas | Temp start | `hybvideo` (kl/s) | `ALSA underrun` |
  |---|---:|---:|---:|---:|
  | **`JIT direct`** | `201 s` | `57 °C` | **`49.3–49.6`** (`19` próbek) | **`5`** |
  | `JIT indirect` | `223 s` | `59 °C` | `49.3–49.7` (`21` próbek) | `17` |

  Oba tryby dochodzą do sufitu `PAL 50 Hz`, więc różnica w `kl/s` jest niewidoczna — na `direct` było jednak ponad 3× mniej underrunów `ALSA` (`5` vs `17`), co wskazuje na większy zapas CPU. Zero zawieszeń i błędów przez ponad 3 minuty.
- **`AstralFrontier_Solaris_AGA_PL` (`FULL`, `68040 + FPU`, `JIT=16384`, `Z3=32 MB`, `1800 MHz`, `55–56 °C`):**
  - `direct` (`46 s`): `hybvideo 20.6/20.4/20.4 kl/s`, `NTSC mode dblscan` ×869, `ALSA underrun` ×15.
  - `indirect` (`42 s`): `hybvideo 20.5/20.5/20.4 kl/s`, `NTSC mode dblscan` ×808, `ALSA underrun` ×11.
  - **Przyczyna (naprawiona w `amiberry-lite-thea1200-beamcon.patch`):** silnik bare-metal użytkownika (`Solaris` i `Aura3D_Battle_AGA`) świadomie ustawia `BEAMCON0=1B88` (`VTOTAL=01F9`, `HTOTAL=0079`, `57.548 Hz`, `824x483`). `Amiberry-Lite` (`FULL`) w `init_hz()` ustawiał `varsync_changed = true` dla `beamcon0 & 0x80` i nigdy tej flagi nie zerował, przez co co klatkę robił pełny `init_hz_normal()` / `reset_drawing()` (`2–4 FPS` na ekranie).
  - **Po naprawie (potwierdzone na konsoli):** `NTSC mode dblscan` **4722 → 2** razy, `SNDRATE` **4724 → 4**, `RTGFREQ` **4723 → 3**, `ALSA underrun` **40 → 2**, płynne wyjście `HOME` (`rc=0`).
- **`Aura3D_Battle_AGA_THEA1200` (`FULL`, `68040 + FPU`, `JIT=16384`, `Z3=32 MB`, `1800 MHz`, `62 °C`, `45 s`):**
  - `hybvideo`: **`49.3 / 49.3 / 49.3 kl/s`** (stałe pełne `PAL 50 Hz`), `NTSC mode dblscan`: **`0`**, `SNDRATE`: **`2`**, `RTGFREQ`: **`1`**, `ALSA underrun`: **`5`**, czyste wyjście `HOME` (`rc=0`).

*(Uwaga diagnostyczna: linii `THEA: JIT direct ON/OFF` nie widać w `amiberry_full.log`, bo `alloc_AmigaMem()` woła `write_log` przed `INFO: config reset`, ale `strings` potwierdza obecność łaty w binarce.)*

Wyłączenie (powrót do starego zachowania): utwórz pusty plik `HybridOS/full_indirect.on`.

## 060: dema TBL
`Starstruck` i `Rift` działają na konsoli. Czego wymagały (robi to teraz `run060.sh`):
1. `SetPatch`, `68060.library`, `mmu.library` z katalogu `HybridOS/060/` (Twoje własne pliki).
2. Przypisanie `T:` przed `Execute`.
3. Przywrócenie prawa odczytu plikom `.exe` (`hbunprot.s`).
4. 128 MB pamięci Zorro III.

### Pomiary z konsoli
| Demo | Klatki/s | Uwagi |
|---|---|---|
| Starstruck | 48–49 przez pierwszą minutę, potem 27–32 | throttling `1800 → 1488 MHz` przy `80 °C` |
| Rift | 34–50 | `61–81 °C` |
| Nah Supersonic (`.lha`) — ciepła konsola | 32.5 śr. (27–43) | `64–80 °C`, częsty throttling |
| Nah Supersonic (`.lha`) — chłodna konsola (`231 s`) | **45.2 śr. (27–50)** | `54–75 °C`, `45/45` próbek na `1800 MHz` (0 throttlingu) |

Temperatura do 83°C w ciepłych warunkach. Utrzymanie temperatury poniżej `80 °C` podnosi średnią płynność *Nah Supersonic* na `060` o ok. **+39%** (`32.5 → 45.2 kl/s`).

### Warianty ustawień (Starstruck)
| Wariant | Lżejsza część | Cięższa część |
|---|---|---|
| obecne ustawienia | 48–49 | 30–31 |
| emulacja brakujących rozkazów 060 | 46–49 | 27–29 |
| procesor na osobnym wątku | 19–24 | 16–24 |
| bez dźwięku | 49 | 29–32 |
| bufor JIT 8 MB | 46–49 | 27–32 |

### Co ogranicza
- Procesor 68060 z chipsetem to jeden wątek i zajmuje prawie cały rdzeń. Grafika AGA i dźwięk mają osobne wątki, ale wolne rdzenie nie przyspieszą samego 68060.
- Pomiar w qemu: JIT tłumaczy prawie wszystko (poza nim ok. 10–20 rozkazów na klatkę), bufor nie jest w kółko czyszczony. Wyjątek w późnym fragmencie: `MOVE CCR` (szacunkowo kilka procent).

## Nah Supersonic: STOCK lepszy niż 060

Według testu na konsoli (2027-01-02) Supersonic na STOCK chodzi prawie w pełnym fps. Dla tego dema zalecany jest STOCK.

