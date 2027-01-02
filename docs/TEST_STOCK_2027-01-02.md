# Test STOCK w emulatorze (2027-01-02, Claude)

Stockowe Amiberry z dumpa konsoli w qemu-arm, configi wygenerowane prawdziwym kodem karuzeli (z limitem Zorro III 32 MB, commit e20c975).
Kryterium: emulator nie wywala sie przez ok. 60 s. Obrazu, dzwieku, pada i szybkosci test nie sprawdza.

## Wyniki
- 22 tytuly (dema i gry z osobnych plikow na pendrivie, w tym 3 z Demos/test_lha) nie wywalily emulatora.
- Nie do sprawdzenia w emu: .lha startowane przez systemowy WHDLoad (--autoload), m.in. Bad Apple, Fluke, Median, Gravity, Dennis, tbl-glow.
- Paczki (AGS, AmigaVision, AMiNIMiga) nie byly testowane.
- Przed limitem 32 MB: TBL_Starstruck z 64 MB Zorro III konczyl sie w emu Segmentation Fault.
- Tabela pojedynczych opcji: docs/wiki/Amiberry-Lite-THEA1200.md.

## Do poprawki (naprawione w kolejnym commicie)
.lha z samym .exe (ScoopexCyberia, tbl-darkside, CNCD_Killer) karuzela zawsze kierowala na emulator 060, takze gdy dla tytulu
wybrano STOCK (prepare_lha060, lha_mode 3 wylaczalo ustawienia uzytkownika). Na STOCK z 68040 w emu startuja bez wywalenia.
Naprawione w `hybridos_carousel.c`: gdy `stock_chosen` (recznie wybrany STOCK dla tytulu), `lha_mode == 3` nie zeruje `has_ucfg` i przechodzi na `68040` na STOCK.

## Potwierdzone na konsoli (2027-01-02)
- `TBL_Starstruck_AGA` na STOCK (karuzela z limitem 32 MB, `e20c975`): `game_last.cfg` ma `z3mem_size=32`, `cpu_model=68040`, `cpu_24bit_addressing=false`; **3× czyste `rc=0`** (`7 s`, `7 s`, `9 s`, `60 °C`), zero segfaultu.
