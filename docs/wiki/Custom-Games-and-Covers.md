# Własne gry, okładki, konfiguracje i opisy

[← Powrót do Home](Home.md)

## 1. Dodawanie własnych gier, dem i programów
Wrzuć pliki (`.hdf`, `.adf`, `.lha`) do odpowiednich katalogów na pendrive'ie USB:
- `Games/` — gry
- `Demos/` — dema
- `ADF/` — dyskietki
- `WHDLoad/` — archiwa WHDLoad
- `Programs/` — programy i użytki

Po wrzuceniu nowych plików uruchom w karuzeli **`MENU → Odswiez USB / przebuduj dane`** (lub klawisz **`F5`**).

## 2. Dodawanie własnych okładek (`.png`, `.jpg`, `.jpeg`, `.iff`)
Wrzuć obrazek o **tej samej nazwie** do katalogu **`Covers/`** lub **`HybridOS/covers/`**:
```text
Demos/MojeDemo.hdf
Covers/MojeDemo.png     (albo .jpg / .iff)
```
Dopasowanie używa **`norm_key()` + fallback `norm_key_base()`** — wielkość liter, spacje, nawiasy i sufiksy (`_AGA`, `_ECS`, `_NTSC`, `_PAL`, `_v1.2`, `DE/FR/PL`…) są automatycznie ignorowane.

## 3. Własne ustawienia (`.cfg` dla `.hdf`)
Plik **`.cfg`** o tej samej nazwie **obok** pliku `.hdf` ma **najwyższy priorytet** i jest przepisywany **1:1**:
```text
Demos/MojeDemo.hdf
Demos/MojeDemo.cfg
```
Zalecane bezpieczne ustawienia bazowe dla dem `AGA`/`A4000` (potwierdzone na żywym `THEA1200`):
```ini
chipset=aga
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
sound_max_buff=16384
```
*(Nie wpisuj `cpu_24bit_addressing=false`, `cpu_model=68060` ani `kick40068_A4000.rom` — powodują `amiberry rc=1`.)*

## 4. Własne opisy, rok, gatunek, wydawca/grupa (`metadata.db`)
Dopisz linię do **`HybridOS/metadata.db`** (kolumny oddzielone tabulatorem `TAB`):
```text
klucz	rok	gatunek	wydawca	opis
```
Przykład:
```text
mojedemo	2026	Demo AGA	MojaGrupa [PL]	Pierwsze demo na THEA1200!
```

Hurtowe budowanie `metadata.db` offline na PC (`LaunchBox Metadata.zip`, `Demos/*.nfo`, `demozoo-export.sql.gz`):
```bash
python3 tools/build_metadata_db.py \
  --launchbox Metadata.zip \
  --nfo-dir Demos \
  --demozoo demozoo-export.sql.gz \
  --out metadata.db
```
