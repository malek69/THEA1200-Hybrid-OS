# Architektura systemu i startu

[← Powrót do Home](Home.md)

## Zasada bezpieczeństwa (`TimeMachine`)
**THEA1200 Hybrid OS** działa wyłącznie z pendrive'a USB:
- **Zero zapisów na `/dev/nandb` / eMMC** konsoli.
- Oryginalny plik `whdload_db.xml` z paczki Retro Games na USB jest zachowywany jako `THEA1200/whdboot/game-data/whdload_db.xml.retro_orig`.
- Po wyjęciu pendrive'a `THEA1200` uruchamia się w 100% fabrycznie.

## Stos warstw uruchomieniowych
```text
Media Access (THEA1200)
  └── AutoStart_HybridOS.adf + .cfg
        └── HybridOS/boot/run.sh
              ├── wyłączenie demona OSD (brak kolizji na malifb) + fast_boot_opt.sh
              ├── auto-rozpakowanie metadata.db.gz i whdload_db.xml.gz
              ├── bezpieczna podmiana whdload_db.xml (backup: *.retro_orig)
              ├── opcjonalny montaż ro covers_amiga.sqxz → /tmp/covers_amiga
              └── HybridOS/carousel/launcher (32-bit armhf, EGL/GLESv2 Mali-T720)
                    ├── kod wyjścia 0   → powrót do menu konsoli
                    ├── kod wyjścia 77  → przełączenie na opcjonalny Linux 64-bit
                    └── uruchomienie gry/dema → Redquark Amiberry-Lite (TURBO 1800 MHz)
```

## Dlaczego `32-bit armhf` do Amigi
- Natywny **`Redquark Amiberry-Lite`** na `THEA1200` oraz karuzela `hybridos_carousel.c` korzystają bezpośrednio z `libmalifb.so` + **`libEGL`/`libGLESv2` (`Mali-T720`)**.
- Daje to pełną płynność i minimalne zużycie RAM (z `471 MB` dostępnych na konsoli).
- Standardowy `SDL_CreateRenderer` na `malifb` powodował `SIGSEGV (139)` — własny backend `EGL/GLESv2` (`dlopen`) eliminuje ten problem.

## Pierwsze uruchomienie (ekstraktor 100% offline na `THEA1200`)
1. W `Media Access` wybierz `AutoStart_HybridOS.adf`.
2. Otwiera się **Kreator pierwszego uruchomienia** pokazujący wykryte paczki (`[OK]`).
3. Przycisk **`Wyciagnij dane i okladki z paczek (offline)`** uruchamia skrypt AmigaDOS:
   - szybki skan po literach **`0..Z`** (bez wolnego `List ALL DIRS`),
   - jawne **`DH0:C/Assign`**, **`DH0:C/Path`**, **`DH0:C/MakeDir`** z `>NIL:` (brak `Assign: Unknown command`),
   - utworzenie `RAM:T` i `RAM:ENV` przed przypisaniem `T:` / `ENV:`,
   - `Resident DH0:C/Copy PURE` + `DH0:C/Execute` + automatyczne zamykanie przez **`HBOOT0:AmiQuit`**,
   - okładki `-1.iff` z `AGS` przechodzą przez RAM (`/tmp/hyb_cov_tmp`) i zapisują się jednym ciągłym archiwum **`HybridOS/covers_ags.tar`**.

## Priorytety konfiguracji przy uruchamianiu gry/dema

| Priorytet | Źródło | Co ustawia |
|---|---|---|
| **1** | `<nazwa>.cfg` obok `.hdf` | Przepisywane **1:1** (np. dema `A4000`/`68040`). |
| **2** | `whdload_db.xml` (`11 454` gier) | `CHIPSET`, `PORT0`/`PORT1` (`CD32`/`JOY`), `BLITTER`, `FAST_COPPER`, `NTSC`, `Z3_RAM`. |
| **3** | Paczka `.cfg` (`AGS`/`AMiNIMiga`/`AmigaVision`) | Dyski `hardfile2=` / `filesystem2=`, `cpu_model` (`68040+JIT` dla `060`), `kick40068.A1200` (dla `CD32`: `kick40060.CD32` + `_EXT` + pad bez blokowania `guide`), `sound_max_buff=16384`. |
| **4** | Fallback `.hdf` (bez `.cfg`) | Auto-detekcja **RDB (`RDSK` → `0,0,0,512`, inaczej `32,1,2,512`)**, `chipmem_size=4`, `fastmem_size=8`, `z3mem_size=64`, `kick40068.A1200`. |
| **5** | `HybridOS/metadata.db` (`13 254` wpisów) | Rok (`11 623` z rokiem), gatunek, wydawca/grupa, kraj `[PL]`/`[DE]`/`[FI]`…, `Top200`, opis. |

## Wydajność i termika
- **W karuzeli:** `SDL_WaitEventTimeout` (`~0%` CPU w spoczynku), ring-cache `16` okładek w RAM.
- **Podczas gry/dema:** `TURBO 1800 MHz` (`performance`) + `drop_caches=3` + `nice -10` + ochrona termiczna **`82 °C`** (po wyjściu powrót do `1488 MHz`).
