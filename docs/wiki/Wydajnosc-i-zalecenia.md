# Wydajność na THEA1200: wyniki testów i zalecenia

[← Powrót do Home](Home.md)

Stan na 2027-01-02. Liczby z konsoli pochodzą z logów, PAL = 50 klatek/s.

## Który emulator
| Emulator | Status | Kiedy |
|---|---|---|
| **STOCK** | podstawowy | domyślnie; jedyny z zapisami stanu |
| **FULL** | zoptymalizowany pod THEA1200 | tytuły na 68020/68040, które nie działają lub zwalniają na STOCK |
| **060** | **eksperymentalny** | dema na 68060; pełnej płynności ta konsola nie daje |

## Zalecenia
- **Chłodzenie (zalecane przy 060).** Przy 80°C skrypt obniża zegar z 1800 na 1488 MHz, a w ciężkich demach dzieje się to często. Zapewnij przepływ powietrza; radiator lub wentylator mogą pomóc (zysku jeszcze nie zmierzono, w najlepszym razie ok. 20%).
- Po zmianie plików na pendrivie wysuwaj go bezpiecznie.
- Na FULL nie używaj zapisów stanu.

## FULL: bezpośredni dostęp JIT do pamięci
Amiberry-Lite nigdzie nie włączał `canbang`, więc JIT zawsze sięgał do pamięci okrężnie. Łata `hybrid_os/build/amiberry-lite-thea1200-jit.patch` to włącza.

Test w emulatorze ARM (`qemu-arm`), program `hybrid_os/build/jitbench.s` (kopiowanie pamięci + odczyty i zapisy rejestrów sprzętu):

| | czas (1/50 s) | suma kontrolna |
|---|---|---|
| przed (indirect) | 151 | 5C13C6C0 |
| po (direct) | 79 | 5C13C6C0 |

To test syntetyczny, mocno obciążający pamięć. W grach i demach zysk będzie mniejszy. **Na konsoli jeszcze nie sprawdzone.**

Wyłączenie (powrót do starego zachowania): utwórz pusty plik `HybridOS/full_indirect.on`.

## 060: dema TBL
`Starstruck` i `Rift` działają na konsoli. Czego wymagały (robi to teraz `run060.sh`):
1. `SetPatch`, `68060.library`, `mmu.library` z katalogu `HybridOS/060/` (Twoje własne pliki).
2. Przypisanie `T:` przed `Execute`.
3. Przywrócenie prawa odczytu plikom `.exe` (`hbunprot.s`).
4. 128 MB pamięci Zorro III.

### Pomiary z konsoli
| Demo | Klatki/s |
|---|---|
| Starstruck | 48–49 przez pierwszą minutę, potem 27–32 |
| Rift | 34–50 |
| Nah Supersonic (`.lha`) | 43, 33, 27, 27 |

Temperatura do 83°C.

### Warianty ustawień (Starstruck)
| Wariant | Lżejsza część | Cięższa część |
|---|---|---|
| obecne ustawienia | 48–49 | 30–31 |
| emulacja brakujących rozkazów 060 | 46–49 | 27–29 |
| procesor na osobnym wątku | 19–24 | 16–24 |
| bez dźwięku | 49 | 29–32 |
| bufor JIT 8 MB | 46–49 | 27–32 |

### Co ogranicza
- Procesor 68060 z chipsetem to jeden wątek i zajmuje prawie cały rdzeń. Grafika AGA i dźwięk mają osobne wątki, ale wolne rdzenie nie przyspieszą samego 68060.
- Pomiar w qemu: JIT tłumaczy prawie wszystko (poza nim ok. 10–20 rozkazów na klatkę), bufor nie jest w kółko czyszczony. Wyjątek w późnym fragmencie: `MOVE CCR` (szacunkowo kilka procent).
