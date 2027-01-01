# Wirtualna THEA1200

Oryginalny system konsoli (z `nandb.img`) uruchomiony na PC: `qemu-arm` tłumaczy instrukcje ARM, `bwrap` daje izolację (bez roota i sieci), a atrapy zastępują sprzęt. To **nie jest** emulacja płytki H6: nie nadaje się do pomiaru wydajności ani temperatur.

```bash
sudo pacman -S qemu-user-static qemu-user-static-binfmt bubblewrap e2fsprogs libarchive curl
sh virtual/setup.sh                 # raz; pobiera SDL2 i Mesa (armhf) z ports.ubuntu.com
sh virtual/run.sh carousel          # albo: stock | full | shell
USB=/inna/sciezka sh virtual/run.sh carousel
```

Pendrive jest montowany tylko do odczytu. Zapisy trafiają do `virtual/work/usb`.

| Tryb | Stan (sprawdzone w chmurze, Ubuntu 24.04, ekran Xvfb, mały testowy pendrive) |
|---|---|
| `carousel` | startuje i rysuje ekran powitalny |
| `full` (Amiberry z pendrive) | pokazuje ekran Kickstart 3.1 |
| `stock` (Amiberry z konsoli) | działa 35 s, **bez widocznego obrazu** (patrz niżej) |

Nie sprawdzone: uruchomienie na CachyOS, start gry z karuzeli (wymaga `binfmt`), pad, dźwięk (wyłączony).

**Stock i obraz:** atrapa `libfakemali.so` przechwytuje EGL i `/dev/disp` i zapisuje klatkę do `/tmp/fb.rgba`, a nie do okna. Klatka jest prawie czarna, bo warstwy układu obrazu (`DISP_LAYER_*`) nie są jeszcze odwzorowane.

Przebudowa atrapy: `arm-linux-gnueabihf-gcc -shared -fPIC -O2 -U_TIME_BITS -U_FILE_OFFSET_BITS fakemali.c -o libfakemali.so -ldl`

`libs.urls` wskazuje konkretne wersje paczek Ubuntu. Gdy znikną z serwera, listę trzeba odświeżyć.
