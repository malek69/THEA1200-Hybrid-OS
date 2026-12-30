# Zasady bezpieczeństwa: TimeMachine (tylko softmod z USB)

**THEA1200 Hybrid OS** działa wyłącznie w modelu **softmod + TimeMachine (100% odwracalny)**.

## Twarde zasady projektu (NEVER BREAK)

1. **Zero zapisu na pamięć wewnętrzną (eMMC / flash)**
   - Żaden skrypt, launcher ani narzędzie nie montuje eMMC w trybie `rw`, nie modyfikuje `/etc`, `/usr`, `/lib`, partycji bootloadera (U-Boot) ani jądra Linux (`.dtb` / `zImage`).
2. **Read-Only runtime z USB**
   - Obraz systemu `thea1200_os.sqxz` oraz paczki `.app` są zawsze montowane jako **`SquashFS read-only` (`losetup -r`, `mount -o ro`)**.
   - Wszystkie zmiany tymczasowe żyją wyłącznie w **RAM (`/tmp`, `/run`)**.
3. **Pełna odwracalność („TimeMachine”)**
   - Wyjęcie pendrive'a USB i restart konsoli przywraca THEA1200 w 100% do stanu fabrycznego.
   - Przed każdym testem nowych ustawień (np. `cpufreq`, audio, rozdzielczość) zapisywane są oryginalne wartości w `/tmp/thea1200_restore.state`, a `trap cleanup EXIT` przywraca je przy wyjściu z sesji.
4. **Bezpieczeństwo GitHub**
   - Do repozytorium **nie trafiają**: pliki `Kickstart ROM`, `PAK0.PAK`, gry `.hdf`/`.lha`/`.adf`, zrzuty prywatne ani hasła Wi-Fi / klucze SSH.
5. **Diagnostyka zawsze read-only**
   - Skrypt `hybrid_os/sysprobe/sysprobe.sh` wyłącznie **odczytuje** parametry sprzętu i jądra i zapisuje pojedynczy raport tekstowy `thea1200_sysinfo.txt` na pendrive USB.
