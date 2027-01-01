Wersja **alfa** do testów. Lekki softmod z USB dla THEA1200: własna karuzela i trzy emulatory. Nic nie jest zapisywane w pamięci konsoli.

**Emulatory**
- **STOCK** — wbudowany w konsolę (domyślny).
- **FULL** — Amiberry-Lite 5.9.7, w paczce (eksperymentalny).
- **060** — Amiberry 8 z JIT dla dem na 68060 z obrazów HDF (eksperymentalny). Potrzebne własne `SetPatch`, `68060.library`, `mmu.library` na dysku dema.

**Instalacja**
1. Na pendrive (exFAT albo FAT32 MBR) rozpakuj oficjalną paczkę [THEA1200 WHDLoad](https://retrogames.biz/support/thea1200/whdload/).
2. Rozpakuj tam `THEA1200_Hybrid_OS_0.0.2-alpha.zip`.
3. Na konsoli: Media Access → `AutoStart_HybridOS.adf`.

**Przy pełnych paczkach (`AGS`, `AMiNIMiga`, `AmigaVision`) pierwsze uruchomienie, z budową bazy i okładek, trwa około 10 minut.** To jednorazowe, nie wyłączaj konsoli.

**Nowe:** filtry i własne zestawy, tabelka z opisem, prostsze menu i pomoc z ikonami pada, więcej okładek, turbo 1800 MHz tylko na życzenie.

**Znane problemy:** FULL z WHDLoad niepotwierdzony; intro Nah Supersonic na 060 przycina; brak obsługi obrazów CD32. Ostatnie poprawki (okładki, ustawienia, turbo) nie są jeszcze sprawdzone na konsoli.

Kickstarty biorą się z konsoli; paczka ich nie zawiera. FULL i 060 są na GPL-3.0, źródła i wersje w `THIRD_PARTY_NOTICES.md`. Obraz 060 zawiera CAPSimg (licencja SPS, tylko niekomercyjnie).
