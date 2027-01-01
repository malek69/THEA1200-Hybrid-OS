# Jak uruchomić — THEA1200 Hybrid OS 0.0.3-alpha

Pełna, zawsze aktualna dokumentacja projektu została skonsolidowana w jednym miejscu:

👉 **[docs/wiki/Home.md](docs/wiki/Home.md)** (instrukcja ze zrzutami: [docs/wiki/Instrukcja.md](docs/wiki/Instrukcja.md))

## Skrót (3 kroki)
1. Rozpakuj `THEA1200_Hybrid_OS_0.0.3-alpha.zip` na katalog główny pendrive'a USB z oficjalną paczką [THEA1200 WHDLoad](https://retrogames.biz/support/thea1200/whdload/) (wymagana; pendrive exFAT albo FAT32 MBR).
2. Opcjonalnie dodaj paczki `AGS`/`MegaAGS`, `AMiNIMiga`, `AmigaVision` oraz własne gry/dema do `Games/`, `Demos/`, `ADF/`, `WHDLoad/`.
3. Uruchom `AutoStart_HybridOS.adf` z `Media Access` i wybierz **`Wyciagnij dane i okladki z paczek (offline)`**.

**Przy pełnych paczkach (`AGS`, `AMiNIMiga`, `AmigaVision`) pierwsze uruchomienie, z budową bazy i okładek, trwa około 10 minut.** To jednorazowe, nie wyłączaj konsoli.

## Aktualizacja do nowej wersji (np. z 0.0.2)

1. Pobierz `THEA1200_Hybrid_OS_0.0.3-alpha_aktualizacja.zip`.
2. Rozpakuj na główny katalog pendrive'a i zgódź się na zastąpienie plików.
3. Bezpiecznie usuń pendrive. Pierwszego uruchomienia nie trzeba powtarzać.

Zostają: zapisy gier, ustawienia, ulubione, filtry, okładki, indeks i bazy gier.

Na Linuksie można też uruchomić `sh tools/aktualizuj.sh` z katalogu projektu: przed podmianą kopiuje zapisy i ustawienia do `HybridOS/backup/`.
