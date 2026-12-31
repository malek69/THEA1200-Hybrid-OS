# Struktura repozytorium i układu USB

[← Powrót do Home](Home.md)

## 1. Układ katalogów na pendrive'ie USB (`HYBRIDOS`)

```text
USB:/
├── THEA1200_Hybrid_OS.adf          ← start z Media Access
├── THEA1200_Hybrid_OS.cfg
├── HybridOS/                       ← rozpakowane z THEA1200_Hybrid_OS_v0.0.1.zip (~2 MB)
│   ├── boot/run.sh
│   ├── carousel/launcher           ← 32-bit armhf (MIT, Cortex-A53 + NEON, EGL/GLESv2)
│   ├── metadata.db.gz              ← rozpakuje się samo przy 1. starcie (13 254 wpisów)
│   ├── whdload_db.xml.gz           ← rozpakuje się samo + podmieni bazę Retro (11 454 gier)
│   ├── index/                      ← generowane offline na THEA1200 (*.idx)
│   ├── covers_ags.tar              ← okładki IFF wyciągnięte offline z AGS
│   ├── covers/                     ← opcjonalne własne okładki (.png / .jpg / .iff)
│   ├── favourites.txt              ← Twoje ulubione (nietknięte przy aktualizacjach)
│   ├── setup_done.txt              ← znacznik ukończonego kreatora 1. startu
│   ├── packs_detected.txt          ← raport ostatniego skanu USB
│   ├── hybridos_boot.log           ← log startu systemu
│   └── carousel_stdout.log         ← log karuzeli, EGL, pada i uruchamianych pozycji
│
├── THEA1200/                       ← oficjalna paczka WHDLoad od Retro Games Ltd.
│   └── whdboot/game-data/whdload_db.xml.retro_orig   ← automatyczny backup oryginału
│
├── AGS/        (lub MegaAGS/)      ← opcjonalnie (wykryje dowolny *.cfg)
├── AMiNIMiga/                      ← opcjonalnie (wykryje dowolny *.cfg)
├── AmigaVision/                    ← opcjonalnie (wykryje dowolny *.cfg)
│
├── Games/                          ← Twoje luźne gry (.hdf / .adf / .lha)
├── Demos/                          ← Twoje luźne dema (.hdf / .adf / .lha)
├── ADF/                            ← Twoje obrazy dyskietek (.adf)
├── WHDLoad/                        ← Twoje luźne archiwa (.lha)
├── Programs/                       ← programy i użytki
└── Covers/                         ← opcjonalne własne okładki (.png / .jpg / .iff)
```

## 2. Struktura repozytorium GitHub

```text
THEA1200-Hybrid-OS/
├── docs/wiki/                      ← pełna, modułowa dokumentacja (jedyne źródło prawdy)
├── docs/WIKI.md                    ← przekierowanie do docs/wiki/Home.md
├── README.md                       ← krótka wizytówka projektu i szybki start
├── JAK_URUCHOMIC.md                ← skrót 3 kroków (przekierowanie do wiki)
├── CHANGELOG.md                    ← historia zmian (0.0.1 i Unreleased / 0.0.2)
├── THIRD_PARTY_NOTICES.md          ← audyt licencji (100% MIT)
├── LICENSE                         ← licencja MIT
├── VERSION                         ← numer wersji (0.0.1)
│
├── hybrid_os/
│   ├── launcher/                   ← karuzela, skrypty bootujące i starter m68k
│   ├── build/                      ← Containerfile i skrypty paczek armhf / aarch64
│   ├── scripts/                    ← optymalizacja startu, zRAM, Wi-Fi MT7601U, benchmarki
│   ├── squashfs/                   ← budowanie bazowego obrazu thea1200_os.sqxz
│   ├── tools/                      ← indeksowanie PFS3/PDS3 i narzędzia Linux
│   └── sysprobe/                   ← sonda sprzętowa THEA1200 (tylko odczyt)
│
├── tools/                          ← skrypty offline PC (Python 3)
├── engine/ + src/ + data/          ← autorski silnik 3D Aura3D (m68k asm) i zasoby dema
└── run_quake.sh                    ← uruchomienie testowego dema Quake Aura3D AGA
```
