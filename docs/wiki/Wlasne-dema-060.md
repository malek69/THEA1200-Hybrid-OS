# Własne dema na 060

[← Powrót do Home](Home.md)

## Co działa teraz (2027-01-02)
Na 060 uruchamiają się:
- **obrazy dysku `.hdf`** (z `cpu_model=68060` w `.cfg`),
- **luźne pliki `.lha` z samym `.exe` (bez `.slave`)** — oznaczane znaczkiem `060` w karuzeli.

Pliki `.adf` i WHDLoad ze `.slave` na 060 nie pójdą (idą przez `STOCK` / `FULL`).

### Biblioteki użytkownika
Najprościej wrzucić raz swoje własne pliki do `HybridOS/060/`:
```
HybridOS/060/SetPatch         (z Twojego AmigaOS 3.1)
HybridOS/060/68060.library    (z MMULib)
HybridOS/060/mmu.library      (z MMULib)
```
Wtedy `run060.sh` sam dołoży je zarówno do `.lha` z samym `.exe`, jak i do `.hdf` bez wbudowanych bibliotek (np. TBL), razem z przypisaniem `T:` i przywróceniem praw `RWED` (`HBUnprot`).

### Własny HDF
1. Skopiuj obraz do `Demos/`, np. `Demos/MojeDemo.hdf`.
2. Obok utwórz `Demos/MojeDemo.cfg` z linią `cpu_model=68060` (albo w ustawieniach tytułu wybierz profil `A1200 + 68060 (demo HDF)`).
3. `MENU → Odśwież USB` i uruchom.

### Warto wiedzieć
- Pamięć: 2 MB Chip, 8 MB Fast, **128 MB Zorro III**.
- Obraz `.hdf` / `.lha` do 64 MB ładuje się do RAM, więc **zapisy na nim znikają po wyjściu**.
- Domyślnie włącza się turbo `1800 MHz` (strażnik zbija przy `80 °C`); plik `HybridOS/060/turbo.off` wyłącza.
- Kickstart bierze się z konsoli.
- Log per tytuł: `HybridOS/060/log_<nazwa>.log`.
- Wyjście: mały przycisk pada przez 1 s, `L`+`R` przez 2 s albo `F10`.

## A `.lha`?
- `.lha` ze `.slave` → `STOCK` (najwyżej 68040): [Zapisy i LHA](Zapisy-i-LHA.md).
- `.lha` z samym `.exe` (bez `.slave`) → automatycznie **`060`** (`run060.sh`, o ile masz pliki w `HybridOS/060/`).
