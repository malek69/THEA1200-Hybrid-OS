# Rozwiązywanie problemów

[← Powrót do Home](Home.md)

| Objaw | Co zrobić |
|---|---|
| Konsola nie widzi pendrive'a | Musi na nim być oficjalna paczka [THEA1200 WHDLoad](https://retrogames.biz/support/thea1200/whdload/); format exFAT albo FAT32 z MBR. |
| Lista ma tylko kilkanaście pozycji | Uruchom wyciąganie danych z paczek (pierwsze uruchomienie). |
| Część gier bez okładki | Okładki pochodzą z paczki AGS i dopasowują się po nazwie. Własną okładkę dodasz wg [Własne gry](Custom-Games-and-Covers.md). |
| Tytuł wraca do listy z kodem błędu | Przywróć ustawienia z bazy (`Ustawienia tej gry → ZAPISZ (jak zapisac) → Przywroc`), spróbuj STOCK, potem FULL. |
| Tytuł się zawiesza | Sprawdź, czy podkręcanie 1800 MHz nie jest włączone dla tego tytułu. |
| Demo 060 rusza na 68040 | Brak `HybridOS/thea_amiberry8_a53.sqxz` albo tytuł nie jest obrazem HDF. |
| Wyjście z dema 060 | Mały przycisk pada przez 1 s, `L`+`R` przez 2 s albo `F10`. |
| `.lha` wychodzi do DOS | W archiwum musi być `.slave` albo tytuł musi być w bazie WHDLoad: [Zapisy i LHA](Zapisy-i-LHA.md). |
| Chcę wrócić do stanu fabrycznego | Wyjmij pendrive. |

Logi leżą w katalogu `HybridOS/` na pendrivie: `carousel_stdout.log`, `linux_diag.log`, `amiberry_full.log`, `060/log_<nazwa>.log`.
