#!/usr/bin/env python3
"""Wyciąga okładki (-1.iff) z lokalnej paczki AGS (.AGS_Drive.hdf) w trybie read-only
przez fs-uae (z automatycznym UAEQUIT), konwertuje je przez ffmpeg do PNG i pakuje
do jednego pliku covers_amiga.sqxz (squashfs gzip kompatybilny z Linux 3.10.65).

Wymagania na PC: fs-uae, ffmpeg, mksquashfs, własny Kickstart 3.1 (A1200) i paczka AGS.
"""

import argparse
import concurrent.futures
import glob
import os
import re
import shutil
import subprocess
import tempfile


def norm_key(s: str) -> str:
    s = (s or "").lower()
    s = re.sub(r"\([^)]*\)|\[[^\]]*\]", "", s)
    return re.sub(r"[^a-z0-9]", "", s)[:48]


def run_fsuae_copy(ags_dir: str, kickstart: str, out_dir: str, timeout_s: int) -> None:
    with tempfile.TemporaryDirectory(prefix="thea_ags_cov_") as tmp:
        boot_s = os.path.join(tmp, "boot", "S")
        os.makedirs(boot_s, exist_ok=True)
        os.makedirs(os.path.join(out_dir, "demos_iff"), exist_ok=True)
        os.makedirs(os.path.join(out_dir, "games_iff"), exist_ok=True)

        with open(os.path.join(boot_s, "Startup-Sequence"), "w", encoding="ascii") as f:
            f.write(
                'FailAt 21\n'
                'DH0:C/Copy "DH2:AGS2/-  Demos - 0-Z.ags/#?/#?-1.iff" OUT:demos_iff/ QUIET\n'
                'DH0:C/Copy "DH2:AGS2/+  Games - 0-Z.ags/#?/#?-1.iff" OUT:games_iff/ QUIET\n'
                'UAEQUIT\n'
            )

        cfg_path = os.path.join(tmp, "cov.fs-uae")
        with open(cfg_path, "w", encoding="utf-8") as f:
            f.write(
                f"[fs-uae]\n"
                f"amiga_model = A1200\n"
                f"kickstart_file = {kickstart}\n"
                f"fast_memory = 8192\n"
                f"zorro_iii_memory = 32768\n"
                f"cpu = 68020\n"
                f"jit_compiler = 1\n"
                f"uae_cpu_speed = max\n"
                f"uae_cachesize = 16384\n"
                f"hard_drive_0 = {os.path.join(ags_dir, 'Amiga Game Selector.hdf')}\n"
                f"hard_drive_0_read_only = 1\n"
                f"hard_drive_1 = {os.path.join(ags_dir, '.AGS_Drive.hdf')}\n"
                f"hard_drive_1_read_only = 1\n"
                f"hard_drive_2 = {os.path.join(ags_dir, '.WHDLoad.hdf')}\n"
                f"hard_drive_2_read_only = 1\n"
                f"uae_filesystem2 = ro,HBOOT0:HBOOT:{os.path.join(tmp, 'boot')},10\n"
                f"uae_filesystem2 = rw,HOUT0:OUT:{out_dir},0\n"
            )

        env = os.environ.copy()
        env["SDL_AUDIODRIVER"] = "dummy"
        try:
            subprocess.run(["fs-uae", cfg_path], env=env, timeout=timeout_s, check=False)
        except subprocess.TimeoutExpired:
            pass


def convert_iffs(iff_dirs: list, png_dir: str) -> tuple:
    os.makedirs(png_dir, exist_ok=True)
    iffs = []
    for d in iff_dirs:
        iffs.extend(sorted(glob.glob(os.path.join(d, "*.iff"))))
    existing = {norm_key(os.path.splitext(f)[0]) for f in os.listdir(png_dir) if f.lower().endswith(".png")}

    def conv(p):
        base = re.sub(r"-1$", "", os.path.basename(p)[:-4]).strip()
        k = norm_key(base)
        if len(k) < 2 or k in existing:
            return "skip"
        dst = os.path.join(png_dir, base.replace("/", "_") + ".png")
        r = subprocess.run(
            ["ffmpeg", "-y", "-loglevel", "error", "-i", p, "-frames:v", "1", dst],
            capture_output=True, timeout=10,
        )
        if r.returncode == 0 and os.path.exists(dst) and os.path.getsize(dst) > 100:
            return "ok"
        if os.path.exists(dst):
            os.remove(dst)
        return "fail"

    counts = {"ok": 0, "skip": 0, "fail": 0}
    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
        for res in ex.map(conv, iffs):
            counts[res] += 1
    return counts["ok"], counts["skip"], counts["fail"]


def main():
    ap = argparse.ArgumentParser(description="Ekstrakcja okładek z AGS do covers_amiga.sqxz")
    ap.add_argument("--ags-dir", required=True, help="Katalog AGS na USB/dysku")
    ap.add_argument("--kickstart", required=True, help="Ścieżka do kick40068.A1200")
    ap.add_argument("--out", required=True, help="Plik wynikowy covers_amiga.sqxz")
    ap.add_argument("--timeout", type=int, default=180, help="Limit czasu fs-uae w sekundach")
    args = ap.parse_args()

    with tempfile.TemporaryDirectory(prefix="thea_cov_work_") as work:
        iff_out = os.path.join(work, "iff")
        png_out = os.path.join(work, "png")
        run_fsuae_copy(args.ags_dir, args.kickstart, iff_out, args.timeout)
        ok, skip, fail = convert_iffs(
            [os.path.join(iff_out, "demos_iff"), os.path.join(iff_out, "games_iff")],
            png_out,
        )
        print(f"Konwersja IFF->PNG: ok={ok}, pominięto={skip}, błędy={fail}")
        if ok == 0:
            raise SystemExit("Brak skonwertowanych okładek.")
        if shutil.which("mksquashfs") is None:
            raise SystemExit("Brak mksquashfs.")
        subprocess.run(
            ["mksquashfs", png_out, args.out, "-comp", "gzip", "-noappend", "-quiet"],
            check=True,
        )
        print(f"OK: zapisano {args.out}")


if __name__ == "__main__":
    main()
