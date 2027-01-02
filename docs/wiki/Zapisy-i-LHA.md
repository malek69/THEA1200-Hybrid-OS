# Zapisy gier i pliki LHA (`0.0.3-alpha`)

[← Powrót do Home](Home.md)

## Zapisy (tylko STOCK)
1. W grze naciśnij **HOME**. Karuzela pyta „Zapisać grę?”.
2. Wybierz slot (4 na tytuł) i naciśnij `A`. `B` wraca bez zapisu.
3. Przy następnym starcie wybierz slot albo „Graj od początku”.

![Zapisać grę](img/09-zapisz-gre.png)
![Zapisane gry](img/10-zapisane-gry.png)

Zapisy leżą w `HybridOS/saves/` na pendrivie. FULL i 060 nie mają zapisów stanu.

## Pliki `.lha`
Skopiuj do `Games/`, `Demos/` albo `WHDLoad/` (mogą być w podfolderze), potem `MENU → Odśwież USB`. Znajdziesz je w zakładce **LHA**.

| Co jest w archiwum | Co się dzieje |
|---|---|
| tytuł z bazy WHDLoad | rusza tak jak w menu konsoli |
| folder z `.slave`, spoza bazy | własny start (eksperymentalny) |
| sam `.exe`, bez `.slave` | uruchamia się na **`060`** (`run060.sh`, wymaga plików w `HybridOS/060/`) |

`.lha` ze `.slave` działa na `STOCK` (najwyżej 68040). `.lha` z samym `.exe` idzie na `060` — szczegóły: [Własne dema na 060](Wlasne-dema-060.md).
