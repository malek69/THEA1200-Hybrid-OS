# Wiki — THEA1200 Hybrid OS (`0.0.4-alpha`)

Kompletna, uporządkowana dokumentacja projektu **THEA1200 Hybrid OS** — lekkiego, 100% odwracalnego softmodu z USB (`TimeMachine`, zero zapisów na eMMC) z własnym kodem na licencji **`MIT`**.

## Spis treści (6 modułów)
1. **[Instrukcja obsługi](Instrukcja.md)** — instalacja, sterowanie, `CD32`, filtry, zapisy gier, `.lha`, własne gry i okładki
2. **[Emulatory i wydajność](Emulatory-i-wydajnosc.md)** — `STOCK`, `FULL`, `060`, własne dema `.hdf`/`.lha`, benchmarki i chłodzenie
3. **[THEA1200 — dane techniczne, testy i wytyczne](THEA1200-dane-techniczne.md)** — sprzęt, `Amiberry-Lite`, pełna tabela testów (`STOCK`/`FULL`/`060`) oraz aktualne wytyczne
4. **[Architektura i techniczne](Techniczne.md)** — `TimeMachine`, bootstrap i pułapki, struktura repo/USB, moduły i opcjonalny Linux `aarch64`
5. **[Rozwiązywanie problemów](Rozwiazywanie-problemow.md)** — szybka tabela problem → rozwiązanie i logi diagnostyczne
6. **[Kronika projektu](Kronika.md)** — decyzje architektoniczne (ADR), przełomy, pułapki i kierunek rozwoju

## Szybkie linki
- [README](../../README.md) • [Changelog](../../CHANGELOG.md) • [Jak uruchomić](../../JAK_URUCHOMIC.md) • [Licencje](../../THIRD_PARTY_NOTICES.md) • [Wydania (Releases)](https://github.com/malek69/THEA1200-Hybrid-OS/releases)
- [Wirtualna THEA1200 (`qemu-arm`)](../../virtual/README.md) • [Zrzuty pamięci konsoli](../../virtual/DUMPS.md)

## Najważniejsze fakty
- **Sprzęt:** `THEA1200` (`Allwinner H6`, `4× Cortex-A53`, `471 MB RAM`, `Mali-T720`, `Linux 3.10.65`, `sun50iw6p1`).
- **Karuzela:** `32-bit armhf`, sprzętowe **`EGL/GLESv2` (`Mali-T720`)**, okładki `IFF/ILBM` + `stb_image.h`.
- **Ekstraktor offline:** skan `AGS` (`4 909`), `AMiNIMiga` (`1 459`–`2 338`), `AmigaVision` (`4 075`), `covers_ags.tar` (`4 251` okładek).
- **Bezpieczeństwo:** `TimeMachine` — **zero zapisów na `/dev/nandb` / eMMC**. Wyjmujesz pendrive → wraca stan fabryczny.
- **Licencja:** własny kod `MIT`, opcjonalne emulatory `FULL` i `060` w paczce na `GPL-3.0`; zero ROM-ów i paczek gier.
