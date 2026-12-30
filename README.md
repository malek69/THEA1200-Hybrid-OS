# THEA1200 Hybrid OS

**Lekki, amigowo-linuxowy system i launcher z USB dla THEA1200 (Allwinner H6)** — inspirowany filozofią *Emu68* (zero zbędnego balastu, kompilacja prosto pod `Cortex-A53 + NEON`), łączący świat klasycznej **Amigi** (`.hdf`, `.lha`, `.adf`) ze światem **natywnego Linuxa ARM** (`SDL3`, `Mali GPU`, `Wi-Fi`, `Bluetooth`, `SSH/SFTP`).

> **100% bezpiecznie z USB:** nie modyfikuje pamięci flash (eMMC) konsoli. Po wyjęciu pendrive'a THEA1200 wraca do stanu fabrycznego.

---

## Struktura projektu

- `hybrid_os/`
  - `sysprobe/` — diagnostyka Warstwy 1 THEA1200 (`THEA1200_SysProbe.hdf` -> `thea1200_sysinfo.txt` na USB)
  - `launcher/` — docelowy frontend amigowo-linuxowy (`1280×720 @ 50 Hz`, `Pandory Mali framebuffer`)
  - `scripts/` — skrypty startowe (`turbo_boot.sh`: `performance` governor, `taskset`, `nice`, Wi-Fi/BT/SSH)
  - `squashfs/` — budowa lekkiego obrazu `thea1200_os.sqxz` (`SquashFS 4.0`, `xz`, blok `128 KB`)
- `docs/`
  - `THEA1200_ARCHITECTURE.md` — analiza warstw THEA1200 i mechanizmów Pandory1200
  - `pandory_ref/` — pliki referencyjne wyciągnięte z `Pandory1200` (do analizy)
- `engine/`, `src/`, `tools/`, `data/`, `releases/` — eksperyment `Quake Aura3D AGA` (M68020 / Aura3D v2.1.0)

## Plan rozwoju (3 etapy)

1. **Etap 1 — Diagnostyka (`THEA1200_SysProbe.hdf`):**
   - Zrzut realnych parametrów z Twojej THEA1200 na USB: `uname -a`, architektura (`armv7l`/`aarch64`), wersja `glibc`, dostępne zegary `cpufreq`, RAM, `lsmod`, `lsusb` (pod przyszły dongle Wi-Fi/BT), `/dev/mali*`, `/dev/dri*`, `/dev/fb*`.
2. **Etap 2 — Lekki userspace `thea1200_os.sqxz` + `turbo_boot.sh`:**
   - Minimalny runtime Linux `armhf` skompilowany pod `Allwinner H6`: `-O3 -mcpu=cortex-a53 -mfpu=neon-vfpv4 -mfloat-abi=hard -flto`.
   - Tuning systemu: `cpufreq = performance`, `taskset`, priorytety, usługi sieciowe (SSH/SFTP, Wi-Fi, Bluetooth).
3. **Etap 3 — Amigowo-linuxowy launcher (`1280×720 @ 50 Hz`):**
   - Sekcje: **Turbo Amiga** (`.hdf`, `.lha`, `.adf`), **Natywne ARM** (np. port `Aura3D` / gry / narzędzia), **System / Wi-Fi / BT / SSH**.
