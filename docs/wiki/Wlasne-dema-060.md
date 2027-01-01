# Własne dema na 060

[← Powrót do Home](Home.md)

## Co działa teraz (`0.0.2-alpha`)
Na 060 uruchamia się tylko **obraz dysku `.hdf`**, który sam startuje demo. Pliki `.lha`, `.adf` i WHDLoad na 060 nie pójdą.

### Zawartość HDF
```
C/SetPatch                 (z Twojego AmigaOS 3.1)
Libs/68060.library         (z MMULib)
Libs/68040.library         (z MMULib)
Libs/mmu.library           (z MMULib)
S/startup-sequence
twojedemo.exe              (i jego dane)
```
Najprostszy `S/startup-sequence`:
```
C:SetPatch QUIET
twojedemo.exe
```

### Na pendrivie
1. Skopiuj obraz do `Demos/`, np. `Demos/MojeDemo.hdf`.
2. Obok utwórz `Demos/MojeDemo.cfg` z linią `cpu_model=68060` (albo w ustawieniach tytułu wybierz profil `A1200 + 68060 (demo HDF)`).
3. `MENU → Odśwież USB` i uruchom.

### Warto wiedzieć
- Pamięć: 2 MB Chip, 8 MB Fast, 32 MB Zorro III.
- Obraz do 64 MB ładuje się do RAM, więc **zapisy na nim znikają po wyjściu**.
- Kickstart bierze się z konsoli.
- Nie każde demo na 060 będzie płynne.
- Wyjście: mały przycisk pada przez 1 s, `L`+`R` przez 2 s albo `F10`.

## Planowane: demo prosto z `.lha`
> **Tego jeszcze nie ma.** Plan na `0.0.3`.

Cel: ściągasz `.lha`, kopiujesz na pendrive'a i uruchamiasz, bez HDF i bez narzędzi na PC.
- Raz kopiujesz na pendrive'a `MMULib.lha` (z Aminetu).
- Każde demo wrzucasz jako `.lha` do `Demos/`.
- Karuzela rozpakowuje je, dokłada biblioteki 060, tworzy `startup-sequence` i uruchamia.

Do sprawdzenia: czy `SetPatch` da się brać z paczek użytkownika (AGS, AmigaVision). Nie może być częścią wydania.
