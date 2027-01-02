# Emulatory: STOCK, FULL, 060

[← Powrót do Home](Home.md)

| Emulator | Co to jest | Skąd | Kiedy wybrać |
|---|---|---|---|
| **STOCK** | Amiberry wbudowany w konsolę | konsola | domyślnie, do wszystkiego |
| **FULL** | Amiberry-Lite 5.9.7 (32-bit, Mali) | paczka ZIP | tytuły na 68020/68040, które nie działają lub zwalniają na STOCK |
| **060** | Amiberry 8 (64-bit, JIT) | paczka ZIP | dema na 68060 z obrazu HDF (eksperymentalny) |

## Jak wybrać
- Dla wszystkiego: `MENU → Emulator` przełącza STOCK / FULL.
- Dla jednego tytułu: `MENU → Ustawienia tej gry → Emulator`.
- 060: ustaw procesor `68060` (HDF), miej `cpu_model=68060` w `.cfg`, albo wrzuć `.lha` z samym `.exe` (bez `.slave`). Przy ustawionym STOCK 060 nie jest dostępne.

Wyniki testów i zalecenia (chłodzenie): [Wydajność i zalecenia](Wydajnosc-i-zalecenia.md).

## Zapisy
Zapisy stanu ma tylko STOCK, zob. [Zapisy i LHA](Zapisy-i-LHA.md). Na FULL **HOME** od razu wraca do karuzeli, bez zapisu.

## Wymagania
- **Kickstarty** biorą się z konsoli (`/usr/share/amiberry/kickstarts/`), także CD32. W paczce ich nie ma.
- **060:** na dysku dema muszą być Twoje własne `SetPatch`, `68060.library`, `mmu.library` (MMULib). Szczegóły: [Demka na 68060](060.md).

## Znane ograniczenia (`0.0.4-alpha`)
- FULL: brak zapisów stanu; nie otwiera `.lha`. `LastTrainToDanzigAGA` zgłasza błąd ExpMem.
- 060: intro `Nah_Supersonic_AGA` przycina; wersja obrazu bez `_060` w nazwie nie startowała.
- Obrazy płyt CD32 (`.iso`, `.cue`, `.chd`) nie są jeszcze widoczne w karuzeli.

## Logi
`HybridOS/amiberry_full.log` (FULL), `HybridOS/060/log_<nazwa>.log` (060). STOCK na konsoli nie zapisuje własnego logu.

## Licencje
FULL i 060 to programy na GPL-3.0, nie są częścią kodu MIT tego projektu. Źródła i wersje: [THIRD_PARTY_NOTICES](../../THIRD_PARTY_NOTICES.md).
