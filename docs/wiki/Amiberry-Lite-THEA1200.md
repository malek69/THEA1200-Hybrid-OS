# Ustawienia `Redquark Amiberry-Lite` na `THEA1200`

[← Powrót do Home](Home.md)

Wszystkie poniższe zasady zostały **zweryfikowane zarówno z dumpa konsoli** (`backups/dump_20260102_102044/carousel/`), jak i **na żywym `THEA1200`**.

## Złoty profil startowy (potwierdzony na żywym sprzęcie)
```ini
--model A1200R310
chipmem_size=4
fastmem_size=8
z3mem_size=32
cpu_model=68040
cpu_speed=max
cachesize=16384
amiberry.force_jit=true
immediate_blits=true
waiting_blits=disabled
fast_copper=true
sound_output=normal
sound_max_buff=16384
```

## Kickstarty (rzeczywiste ścieżki)
Systemowe ROM-y na `THEA1200` używają **kropki `.`**, a nie podkreślenia `_`:

| Zastosowanie | Ścieżka |
|---|---|
| Standardowo (`A1200` / wszystkie paczki) | `/usr/share/amiberry/kickstarts/kick40068.A1200` (fallback: `THEA1200/Kickstarts/kick40068.A1200`) |
| Gry `CD32` | `THEA1200/Kickstarts/kick40060.CD32` + `kickstart_ext_rom_file=THEA1200/Kickstarts/kick40060.CD32_EXT` |
| Uwaga: `AmigaVision.rom` | Część dem (np. `LoveAGA`) daje czarny ekran — ujednolicone na `kick40068.A1200`. |

## Macierz zgodności: co działa vs co nie działa
| Parametr / funkcja | Status na żywym `THEA1200` | Uwagi |
|---|---|---|
| `--model A1200R310` | **DZIAŁA (`rc=0`)** | Jedyny pewny model startowy. |
| `--model A4000` | **NIE DZIAŁA (`rc=1`)** | Wywala nawet `AstralFrontier` i `Aura3D`. |
| `cpu_model=68020` / `68040` | **DZIAŁA (`rc=0`)** | `68040 + JIT` to najszybszy pewny profil (`Aura3D` śmiga, `AstralFrontier` `16–24 FPS`). |
| `cpu_model=68060` | **NIE DZIAŁA (`rc=1`)** | Potwierdzone na `TBL_Starstruck_AGA` i `Nah_Supersonic_AGA`. |
| `cachesize=16384` + `amiberry.force_jit=true` | **DZIAŁA (`rc=0`)** | Daje pełne przyspieszenie 3D (`Aura3D`, `AstralFrontier`). |
| `cpu_24bit_addressing=false` | **NIE DZIAŁA (`rc=1`)** | Wywala każdą grę i demo w `--config-overlay`. |
| `chipmem_size=4` (`2 MB`) | **DZIAŁA (`rc=0`)** | Poprawny standard AGA (krok = `512 KB`). |
| `chipmem_size=16` (`8 MB`) | **NIE DZIAŁA (`rc=1`)** | Kończy emulator błędem. |
| `fastmem_size=8` + `z3mem_size=32` | **DZIAŁA (`rc=0`)** | Potwierdzone w oryginalnych `.cfg` (`Aura3D`, `AstralFrontier`). |
| `kick40068.A1200` | **DZIAŁA (`rc=0`)** | Jedyna pewna nazwa pliku systemowego (z kropką `.`). |
| `kick40068_A1200.rom` / `kick40068_A4000.rom` | **NIE ISTNIEJE** | `access()` zwraca `-1`. |
| `kick40060.CD32` + `kick40060.CD32_EXT` | **DZIAŁA (`rc=0`)** | Potwierdzone na `IK+ CD32`. |
| `AmigaVision.rom` | **CZĘŚCIOWO** | Część dem (np. `LoveAGA`) daje czarny ekran — lepiej `kick40068.A1200`. |
| `sound_max_buff=16384` | **ZALECANE** | Mniej krzaczenia audio niż `8192`. |
| `hardfile2=...` z `RDSK` → `0,0,0,512` | **DZIAŁA (`rc=0`)** | Zwykła partycja `DOS\1` → `32,1,2,512`. |
| `joyport1_amiberry_custom_none_guide=...` | **NIE STOSOWAĆ** | Blokuje wyjście z emulatora przyciskiem `guide` (`BansheeAGA`). |

## Co **NIE** działa na `Redquark Amiberry-Lite` (sprawdzone `rc=1`)
- **`--model A4000`** w `argv[]` → zawsze **`amiberry rc=1`**. Używaj wyłącznie **`--model A1200R310`**.
- **`cpu_model=68060`** → **`rc=1`** (potwierdzone na `TBL_Starstruck_AGA`). Najwyższy działający profil to **`cpu_model=68040` + `JIT`**.
- **`cpu_24bit_addressing=false`** → wcześniej dawało `rc=1` w części konfiguracji; po testach z `2027-01-02` (`qemu-arm` i `TBL_Starstruck_AGA` na konsoli `3× rc=0`) jest **wymagane pod `Zorro III` na `68020+`** (bez niego `z3mem_size` jest po cichu ignorowane).
- **`chipmem_size=16`** (`8 MB` Chip) → **`rc=1`**. Poprawny standard AGA to **`chipmem_size=4`** (`2 MB`, krok = `512 KB`).
- **`joyport1_amiberry_custom_none_guide=Joy2 CD32 Play`** → blokuje wyjście z emulatora przyciskiem `guide` (`BansheeAGA`).

## Wnioski z testów `MC68060` na `THEA1200`
1. **Dump `usr__bin__amiberry` vs rzeczywistość:** parser i komunikaty pomocy w binarce wspominają `68060` (`"Can be 68000, 68010, 68020, 68030, 68040, 68060"` oraz `"24-bit address space is not supported with 68040/060 configurations."`), ale **menu `usr__bin__manhattan` nie udostępnia opcji `68060`** (ma tylko `A1200R310` i `A4000`).
2. **Testy na żywym `THEA1200`:** ustawienie `cpu_model=68060` w `--config-overlay` zwróciło **`amiberry rc=1`** (potwierdzone m.in. na `TBL_Starstruck_AGA` i `Nah_Supersonic_AGA`).
3. **Praktyczny wniosek dla `THEA1200 Hybrid OS`:**
   - **Najwyższy realnie działający profil** to **`--model A1200R310` + `cpu_model=68040` + `cpu_speed=max` + `cachesize=16384` + `amiberry.force_jit=true` + `z3mem_size=32`**.
   - Automatyczne mapowanie dem z tagiem `060` w nazwie / `slave` (m.in. `13` pozycji w `AmigaVision.idx` oraz `Breathless AGA060`) zostało celowo ustawione na **`cpu_model=68040 + JIT`** zamiast `68060`.
   - Dema ściśle wymagające prawdziwego `MC68060` (np. `TBL Starstruck`, `TBL Rift`, `Nah Supersonic` `.lha`) można uruchamiać eksperymentalnie przez osobny emulator **`060`** ([Demka na 68060](060.md)). Wariant `Nah_Supersonic_AGA_040` świetnie działa też na `FULL` (`68040 + JIT direct`, `49.3–49.6 kl/s`).

## Odkrycia z `RetroIsTheNewBlack/thea1200` (`v3.5`)
Źródło: [github.com/RetroIsTheNewBlack/thea1200](https://github.com/RetroIsTheNewBlack/thea1200) (`thea1200_config_tool.html` + `RTGPatch`).

- **Wymagane pod `z3mem_size > 0` (`expmem`):** `z3mem_start=0x40000000`
- **Wymagane pod `cpu_model=68060`:** `cpu_no_unimplemented=true` oraz `fpu_no_unimplemented=true`
- **Tryb kompatybilności dem (`State of the Art`, `Desert Dream`):**
  `cpu_compatible=true`, `blitter_cycle_exact=true`, `immediate_blits=false`, `waiting_blits=automatic`, `fast_copper=false`
- **Pełny `RTG` (`ZorroIII`):**
  `gfxcard_type=ZorroIII`, `gfxcard_size=<MB>`, `gfxcard_hardware_sprite=true`, `gfxcard_hardware_vblank=false`, `gfxcard_multithread=false`
  *(dla Kickstartów innych niż `3.1` wymagany amigowy `RTGPatch`)*
- **Hotkey GUI w emulatorze:** `amiberry.open_gui=F10`

## Geometria `.hdf` (RDB vs pojedyncza partycja)
- Jeśli pierwsze 4 bajty `.hdf` to **`RDSK`** (obraz RDB): **`hardfile2=rw,DH0:<path>,0,0,0,512,0,,uae0`**.
- Jeśli to zwykła pojedyncza partycja (np. `DOS\1`): **`hardfile2=rw,DH0:<path>,32,1,2,512,0,,uae0`**.
- Gdy obok `.hdf` istnieje własny `.cfg` bez linii `hardfile2=`, launcher dopisuje ją automatycznie (z auto-detekcją `RDSK`).

## Flagi CLI z binarki `usr__bin__amiberry`
- **Pamięć:** `-c <bloki 512KB>` (Chip), `-F <MB>` (Fast), `-Z <MB>` (Z3 FastRAM), `-U <MB>` (RTG), `-b <bloki 256KB>` (Bogo).
- **CPU / Chipset:** `-C <cpu>`, `-v <0..4>` (`0=OCS`, `1=ECS Agnus`, `2=ECS Denise`, `3=Full ECS`, `4=AGA`), `-w <0|-1>` (`0=Cycle Exact`, `-1=Max`), `-n` (Immediate Blits), `-i` (Illegal Memory).
- **Start / Config:** `-G` (bez GUI), `-s <opcja>=<wartość>`, `-o <amiberry cnf>=<wartość>`, `-f <plik>`, `--config <plik>`, `--config-overlay <plik>`, `--model <model>`, `-r <kick.rom>`, `-K <ext.rom>`, `-W DEVNAME:hardfile`, `--autoload <plik>`, `--cdimage <plik>`, `--statefile <plik>`, `-ssoe`.
- **Dźwięk / Obraz / Input:** `-S <sound>`, `-O <gfx>`, `-H <color>`, `-R <fps>`, `-J <xy>`, `-I <lang>`.

## Ustawienia STOCK sprawdzone w emulatorze (2027-01-02)

Stockowa binarka z dumpa konsoli, uruchomiona w qemu-arm z atrapą grafiki, start z katalogu testowego.
„Działa” znaczy: emulator wystartował i AmigaDOS wykonał skrypt (dla pamięci i CPU także log to potwierdza).
Nie sprawdza to obrazu, dźwięku, pada ani szybkości, a zachowanie na konsoli może się różnić.

| Ustawienie | Wynik w emu |
|---|---|
| CPU 68000, 68020, 68030, 68040 | działa |
| CPU 68010 (z kickstartem A1200) | nie startuje (kod 23) |
| CPU 68060 | emulator rusza, system nie dochodzi do skryptu (na konsoli wcześniej kod 1) |
| JIT (cachesize + force_jit) na 68020/68040 | działa; cachesize=8192 log pokazuje jako 16384 |
| `cycle_exact=true`, `cpu_cycle_exact=true` | **wywala** (brak rdzenia CPU cycle-exact: „no CPU emulation cores available”) |
| `cpu_memory_cycle_exact`, `blitter_cycle_exact`, `cpu_compatible` | start działa |
| Chip 1 / 2 / 4 / 8 MB | działa (8 MB: na konsoli wcześniej kod 1, emu tego nie odtwarza) |
| Fast 8 MB | działa |
| Zorro III 16 / 32 MB (`cpu_24bit_addressing=false`) | działa |
| Zorro III 64 / 256 MB (`cpu_24bit_addressing=false`) | w emu Segmentation Fault; na konsoli niesprawdzone |
| `z3mem_size` bez `cpu_24bit_addressing=false` (68020) | po cichu ignorowane, zostaje tylko Fast |
| RTG 8 MB (`gfxcard_size=8`) | pamięć się mapuje; obraz RTG niesprawdzony |
| Chipset ECS, AGA; model CD32 | działa |
| Model A4000 (z kickstartem A1200) | działa w emu (68030, JIT, 8 MB Z3); bez pliku A4000 na konsoli wcześniej kod 1 |
| joyport cd32joy / mouse, `bsdsocket_emu` | start działa, samo działanie niesprawdzone |

Uwaga: nieznane opcje (i np. `cpu_model=68999`) są przyjmowane bez błędu, więc brak komunikatu nie znaczy, że opcja działa.

Karuzela przed startem STOCK usuwa `cycle_exact=true` i `cpu_cycle_exact=true` oraz obcina Zorro III do 32 MB
(ustawienia z bazy, paczek, plików `.cfg` przy grach i edytora; same pliki zostają bez zmian).
Gdy w edytorze wybrano Zorro III (CPU 68020+), dodaje też `cpu_24bit_addressing=false`.
