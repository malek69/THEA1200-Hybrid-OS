# Wiki — THEA1200 Hybrid OS (`0.0.4-alpha`)

Kompletna dokumentacja projektu **THEA1200 Hybrid OS** — lekkiego, 100% odwracalnego softmodu z USB (`TimeMachine`, zero zapisów na eMMC) z własnym kodem na licencji **`MIT`**.

## Spis treści i indeks dokumentacji
- **[Instrukcja obsługi ze zrzutami](Instrukcja.md)** — instalacja, pierwsze uruchomienie, sterowanie, filtry, ustawienia
- **[Zapisy gier i pliki LHA](Zapisy-i-LHA.md)**
- **[Emulatory STOCK, FULL, 060](Emulatory.md)**
- **[Wydajność, wyniki testów i zalecenia](Wydajnosc-i-zalecenia.md)**
- **[Rozwiązywanie problemów](Rozwiazywanie-problemow.md)**
- **[Demka na 68060](060.md)** — jak działają, wyjście, wydajność, log
- **[Własne dema na 060](Wlasne-dema-060.md)** — jak uruchamiać `.hdf` i `.lha` z samym `.exe`
- **[Raport z testów `STOCK` (`2027-01-02`)](../TEST_STOCK_2027-01-02.md)** • **[Wydanie `0.0.4-alpha`](../RELEASE-0.0.4-alpha.md)**
- [Audyt przed 0.0.2](audyty/AUDYT_0.0.2.md) • [Audyt wcześniejszy](audyty/AUDYT.md)
- [Wirtualna THEA1200](../../virtual/README.md) • [Zrzuty pamięci konsoli](../../virtual/DUMPS.md)
- [Architektura systemu i startu](Architecture.md) — `TimeMachine`, `malifb` / `EGL+GLESv2`, ekstraktor offline AmigaDOS, priorytety konfiguracji
- [Bootstrap i pułapki starego systemu](Bootstrap-and-Pitfalls.md) — łańcuch startu, `Linux 3.10.65`, `glibc`, `malifb`, `AmigaDOS`, `Amiberry-Lite`
- [Struktura repozytorium i USB](Structure.md) — pełne drzewo plików repozytorium i układ pendrive'a `HYBRIDOS`
- [Moduły i użyte technologie](Modules.md) — opis wszystkich katalogów, skryptów i bibliotek (oraz po co są użyte)
- [Ustawienia `Redquark Amiberry-Lite` na `THEA1200`](Amiberry-Lite-THEA1200.md) — dane z dumpa konsoli, Kickstarty, pamięć, RDB `RDSK`, flagi CLI
- [Sterowanie, wyszukiwarka i pad `CD32`](Controls-and-CD32.md) — `THEGamepad`, klawiatura ekranowa `SZUKAJ`, filtry `AND`, tabela `CD32 → THEGamepad`, skróty
- [Własne gry, okładki, `.cfg` i opisy](Custom-Games-and-Covers.md) — jak dodawać własną kolekcję i budować `metadata.db`
- [Opcjonalny 64-bitowy Linux (`aarch64`)](Optional-Linux-aarch64.md) — wszystkie moduły `.sqxz` (`desktop`, `dev`, `media`, `amiberry8`)
- [Testy na żywym `THEA1200`, logi i Roadmap](Tests-and-Logs.md) — aktualne wyniki `FULL`, `060`, `STOCK` i diagnostyka

## Szybkie linki do repozytorium
- [README projektu](../../README.md) | [Changelog](../../CHANGELOG.md) | [Licencje](../../THIRD_PARTY_NOTICES.md) | [LICENSE](../../LICENSE)
- [Wydania (Releases)](https://github.com/malek69/THEA1200-Hybrid-OS/releases)

## Najważniejsze fakty
- **Sprzęt docelowy:** `THEA1200` (`Allwinner H6`, `4× Cortex-A53`, `471 MB RAM`, `Mali-T720`, `Linux 3.10.65`).
- **Karuzela:** `32-bit armhf`, `134 KB` (`-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4`), sprzętowy backend **`EGL/GLESv2` (`Mali-T720`)**, ring-cache `16` okładek w RAM, dekodery `stb_image.h` + własny `IFF/ILBM`.
- **Ekstraktor 100% offline:** szybki skan `0..Z` na samym `THEA1200` (`AGS`: `4 909`, `AMiNIMiga`: `1 459`, `AmigaVision`: `4 075`, `covers_ags.tar`: `4 251` okładek `.iff`).
- **Bazy danych:** `metadata.db` (**`13 254` wpisów**: `LaunchBox` + `AGS` + `Demozoo` + `Top200`) oraz `whdload_db.xml` (**`11 454` gier**) z automatycznym backupem `whdload_db.xml.retro_orig`.
- **Bezpieczeństwo:** `TimeMachine` — **zero zapisów na `/dev/nandb` / eMMC**. Po wyjęciu pendrive'a konsola wraca do stanu fabrycznego.
- **Licencja:** kod projektu `MIT`, emulatory FULL i 060 w paczce `GPL-3.0`; zero ROM-ów i paczek gier.
