# Wirtualna THEA1200

Oryginalny system konsoli (z `nandb.img`) uruchomiony na PC: `qemu-arm` tłumaczy instrukcje ARM, `bwrap` daje izolację (bez roota i sieci), a atrapy zastępują sprzęt. To **nie jest** emulacja płytki H6: nie nadaje się do pomiaru wydajności ani temperatur.

```bash
sudo pacman -S qemu-user-static qemu-user-static-binfmt bubblewrap e2fsprogs libarchive curl
sh virtual/setup.sh                 # raz; pobiera SDL2 i Mesa (armhf) z ports.ubuntu.com
sh virtual/run.sh carousel          # albo: stock | full | shell
USB=/inna/sciezka sh virtual/run.sh carousel
```

Pendrive jest montowany tylko do odczytu. Zapisy trafiają do `virtual/work/usb`.

## Test gry jednym poleceniem

```bash
sudo pacman -S xorg-server-xvfb xdotool imagemagick
sh virtual/test.sh "/run/media/$USER/HYBRIDOS64/Demos/Nah_Supersonic_AGA_040.hdf" full 180
```

Skrypt robi tymczasowy pendrive z jedna gra, odpala karuzele, wciska Enter i co 30 s zapisuje zrzut do `virtual/work/test/`. Z pendrive niczego nie zmienia.

| Co (sprawdzone w chmurze, Ubuntu 24.04) | Wynik |
|---|---|
| FULL z karuzeli: ADF A500 i A1200, HDF, testowa paczka WHDLoad | Amiga startuje |
| FULL: Nah Supersonic, 68040 + FPU, JIT | intro i logo |
| FULL: Nah Supersonic, 68060 | wisi na starcie (brak `68060.library`) |
| STOCK (Amiberry z konsoli) | obrazu w symulacji brak |

Nie sprawdzone: uruchomienie na CachyOS, pad, dzwiek, szybkosc (QEMU nie mowi nic o wydajnosci konsoli).

Przebudowa atrapy: `arm-linux-gnueabihf-gcc -shared -fPIC -O2 -U_TIME_BITS -U_FILE_OFFSET_BITS fakemali.c -o libfakemali.so -ldl`

`libs.urls` wskazuje konkretne wersje paczek Ubuntu. Gdy znikną z serwera, listę trzeba odświeżyć.
