#!/usr/bin/env python3
"""Lekki amigowo-linuxowy launcher dla THEA1200 Hybrid OS (471 MB RAM).

Zero ciężkich zależności — działa w konsoli / terminalu aarch64.
Pokazuje status sprzętu (RAM, zegar CPU, temperatura) i pozwala uruchamiać
pojedyncze paczki .app / .sqxz lub benchmark 1488 vs 1800 MHz.
"""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

# Klasyczna paleta kolorów Workbench 3.x (ANSI)
WB_BLUE = "\033[44;97m"
WB_BAR = "\033[107;30m"
WB_CYAN = "\033[96m"
WB_YELLOW = "\033[93m"
WB_GREEN = "\033[92m"
RESET = "\033[0m"


def read_text(path: str, default: str = "?") -> str:
    try:
        return Path(path).read_text(encoding="utf-8", errors="ignore").strip()
    except OSError:
        return default


def get_mem_summary() -> str:
    total = free = avail = 0
    try:
        for line in Path("/proc/meminfo").read_text(encoding="utf-8").splitlines():
            parts = line.split()
            if line.startswith("MemTotal:"):
                total = int(parts[1]) // 1024
            elif line.startswith("MemFree:"):
                free = int(parts[1]) // 1024
            elif line.startswith("MemAvailable:"):
                avail = int(parts[1]) // 1024
    except (OSError, ValueError, IndexError):
        return "?"
    if avail:
        return f"Wolne: {avail} MB / {total} MB"
    return f"MemFree: {free} MB / {total} MB"


def get_cpu_summary() -> str:
    cur = read_text("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "?")
    max_f = read_text("/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq", "?")
    gov = read_text("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "?")
    try:
        cur_mhz = f"{int(cur) // 1000}"
        max_mhz = f"{int(max_f) // 1000}"
    except ValueError:
        cur_mhz, max_mhz = cur, max_f
    return f"{cur_mhz}/{max_mhz} MHz ({gov})"


def get_temp_summary() -> str:
    best = 0
    tz_root = Path("/sys/class/thermal")
    if tz_root.is_dir():
        for tz in tz_root.glob("thermal_zone*/temp"):
            try:
                val = int(tz.read_text(encoding="utf-8").strip())
                if val > best:
                    best = val
            except (OSError, ValueError):
                continue
    return f"{best / 1000:.1f} °C" if best else "brak czujnika"


def find_usb_root() -> Path:
    for candidate in ("/run/media/usb", "/tmp/mnt/usb1", "/tmp/mnt/usb0", "/tmp/mnt/usb2"):
        p = Path(candidate)
        if p.is_dir():
            return p
    return Path(".")


def discover_apps(usb_root: Path) -> list[Path]:
    found: list[Path] = []
    for rel in ("HybridOS/apps", "Pandory/.Apps"):
        d = usb_root / rel
        if d.is_dir():
            for item in sorted(d.iterdir()):
                if item.suffix in (".app", ".sqxz") and item.is_file():
                    found.append(item)
    return found


def draw_header(usb_root: Path) -> None:
    os.system("clear")
    print(f"{WB_BAR} THEA1200 Hybrid OS Workbench 0.1   |  aarch64 TimeMachine   |  {get_mem_summary()} {RESET}")
    print(f"{WB_BLUE} CPU: {get_cpu_summary()}   |   Temp: {get_temp_summary()}   |   USB: {usb_root} {RESET}")
    print()


def main() -> int:
    usb_root = find_usb_root()
    script_dir = Path(__file__).resolve().parent
    bench_script = usb_root / "HybridOS" / "cpu_bench_turbo.sh"
    if not bench_script.is_file():
        bench_script = script_dir.parent / "scripts" / "cpu_bench_turbo.sh"

    while True:
        apps = discover_apps(usb_root)
        draw_header(usb_root)
        print(f"{WB_CYAN}=== Działania systemowe ==={RESET}")
        print(f"  {WB_YELLOW}[b]{RESET} Benchmark CPU 1488 MHz vs 1800 MHz (TimeMachine)")
        print(f"  {WB_YELLOW}[i]{RESET} Podgląd raportu pamięci / montowań")
        print(f"  {WB_YELLOW}[q]{RESET} Wyjście (powrót bez zmian na eMMC)")
        print()
        print(f"{WB_CYAN}=== Znalezione paczki (.app / .sqxz): {len(apps)} ==={RESET}")
        for idx, app in enumerate(apps[:20], start=1):
            size_mb = app.stat().st_size / (1024 * 1024)
            print(f"  {WB_GREEN}[{idx:2d}]{RESET} {app.name} ({size_mb:.1f} MB)")
        if not apps:
            print("  (brak paczek w HybridOS/apps ani Pandory/.Apps)")
        print()

        choice = input("Wybór > ").strip().lower()
        if choice == "q":
            return 0
        if choice == "b":
            if bench_script.is_file():
                subprocess.call(["sh", str(bench_script)])
            else:
                print(f"Nie znaleziono skryptu benchmarku: {bench_script}")
            input("\nNaciśnij Enter...")
        elif choice == "i":
            subprocess.call(["sh", "-c", "free -m 2>/dev/null || head -n 6 /proc/meminfo; echo '---'; mount | grep squashfs | wc -l | awk '{print \"Zamontowane SquashFS: \" $1}'"])
            input("\nNaciśnij Enter...")
        elif choice.isdigit():
            idx = int(choice) - 1
            if 0 <= idx < len(apps):
                app = apps[idx]
                print(f"\nWybrano: {app}")
                print("Montowanie przez init_hybrid.sh wymaga paczki z plikiem run.sh.")
                input("\nNaciśnij Enter...")
            else:
                print("Nieprawidłowy numer.")
                input("\nNaciśnij Enter...")


if __name__ == "__main__":
    sys.exit(main())
