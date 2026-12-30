#!/usr/bin/env python3
"""
build_quake.py - Kompilator i pakowacz Quake Aura3D AGA dla THEA1200 / A1200 / FS-UAE
"""

import argparse
import os
import shutil
import struct
import subprocess
import sys
import zipfile


def write_lha_archive(lha_path, base_dir):
    out = bytearray()
    for r_dir, dirs, files in os.walk(base_dir):
        dirs.sort()
        for fn in sorted(files):
            fp = os.path.join(r_dir, fn)
            rel = os.path.relpath(fp, base_dir).replace("/", "\\")
            data = open(fp, "rb").read()
            sz = len(data)
            crc = 0
            for b in data:
                crc ^= b
                for _ in range(8):
                    crc = (crc >> 1) ^ 0xA001 if (crc & 1) else (crc >> 1)
            name_b = rel.encode("ascii", "ignore")
            hdr = bytearray([0, 0])
            hdr.extend(b"-lh0-")
            hdr.extend(struct.pack("<I", sz))
            hdr.extend(struct.pack("<I", sz))
            hdr.extend(struct.pack("<I", 0x26210000))
            hdr.extend(b"\x20\x00")
            hdr.append(len(name_b))
            hdr.extend(name_b)
            hdr.extend(struct.pack("<H", crc))
            hdr[0] = len(hdr) - 2
            hdr[1] = sum(hdr[2:]) & 0xFF
            out.extend(hdr)
            out.extend(data)
    out.append(0)
    with open(lha_path, "wb") as f:
        f.write(out)


def write_bootable_hdf(hdf_path, stage_dir, pkg_name):
    if os.path.exists(hdf_path):
        os.remove(hdf_path)
    total_bytes = 0
    for r_dir, _, files in os.walk(stage_dir):
        for fn in files:
            if len(fn) <= 30:
                total_bytes += os.path.getsize(os.path.join(r_dir, fn))
    part_hdf = hdf_path[:-4] + "_part.hdf"
    if os.path.exists(part_hdf):
        os.remove(part_hdf)
    part_mb = max(16, (total_bytes // (1024 * 1024)) + 8)
    rdb_mb = part_mb + 1
    with open(part_hdf, "wb") as f:
        f.truncate(part_mb * 1024 * 1024)

    startup_tmp = os.path.join(stage_dir, "_startup_tmp")
    with open(startup_tmp, "w", newline="\n") as f:
        f.write(
            "stack 65536\n"
            "If Exists Devs:Monitors/Multiscan\n"
            "  Run >NIL: Devs:Monitors/Multiscan\n"
            "EndIf\n"
            f"cd {pkg_name}\n"
            "QuakeAura3D\n"
        )

    try:
        cmds = [
            "xdftool", part_hdf,
            "format", "QuakeAura3D", "ffs",
            "+", "boot", "install",
            "+", "makedir", "S", "+", "write", startup_tmp, "S/startup-sequence",
        ]
        for r_dir, dirs, files in os.walk(stage_dir):
            dirs[:] = [d for d in sorted(dirs) if len(d) <= 30]
            rel_dir = os.path.relpath(r_dir, stage_dir)
            if rel_dir != ".":
                amiga_dir = rel_dir.replace(os.sep, "/")
                cmds.extend(["+", "makedir", amiga_dir])
            for fn in sorted(files):
                if fn == "_startup_tmp" or len(fn) > 30:
                    continue
                fp = os.path.join(r_dir, fn)
                amiga_fp = os.path.relpath(fp, stage_dir).replace(os.sep, "/")
                cmds.extend(["+", "write", fp, amiga_fp])

        subprocess.run(cmds, check=True, stdout=subprocess.DEVNULL)
        subprocess.run(
            ["rdbtool", hdf_path, "create", f"size={rdb_mb}Mi", "+", "init", "+",
             "addimg", part_hdf, "bootable=True", "max_transfer=0x1fe00"],
            check=True, stdout=subprocess.DEVNULL
        )
    finally:
        if os.path.exists(part_hdf):
            os.remove(part_hdf)
        if os.path.exists(startup_tmp):
            os.remove(startup_tmp)


def build_all(root, pak=None, map_name="maps/e1m1.bsp", cpu="-m68020"):
    data_dir = os.path.join(root, "data")
    src_dir = os.path.join(root, "src")
    eng_dir = os.path.join(root, "engine")
    rel_dir = os.path.join(root, "releases")
    os.makedirs(rel_dir, exist_ok=True)

    # 1. Przygotuj dane poziomu (z PAK0.PAK lub proceduralne E1M1)
    conv_cmd = [sys.executable, os.path.join(root, "tools", "quake_bsp_conv.py"), "--out", data_dir]
    if pak:
        conv_cmd.extend(["--pak", pak, "--map", map_name, "--max-tris", "900"])
    subprocess.run(conv_cmd, check=True)

    # 2. Kompilacja M68k: vasmm68k_mot + vlink
    pkg_name = "Quake_Aura3D_AGA"
    stage_dir = os.path.join(rel_dir, "_stage")
    shutil.rmtree(stage_dir, ignore_errors=True)
    pkg_dir = os.path.join(stage_dir, pkg_name)
    os.makedirs(pkg_dir, exist_ok=True)

    obj_path = os.path.join(pkg_dir, "QuakeAura3D.o")
    exe_path = os.path.join(pkg_dir, "QuakeAura3D")

    subprocess.run(
        ["vasmm68k_mot", cpu, "-Fhunk", "-nosym", "-I.", f"-I{eng_dir}", "quake_aura3d.s", "-o", obj_path],
        cwd=src_dir, check=True
    )
    subprocess.run(["vlink", "-bamigahunk", "-s", obj_path, "-o", exe_path], check=True)
    os.remove(obj_path)
    os.chmod(exe_path, 0o755)
    print(f"[OK] Skompilowano: {exe_path} ({os.path.getsize(exe_path)} B)")

    # Skopiuj monitory Multiscan z Astrala, jeśli są dostępne (tryb non-interlaced na THEA1200)
    ms_src = "/home/malek69/freespace2-thea1200/data/monitors"
    if os.path.isdir(ms_src):
        ms_dst = os.path.join(stage_dir, "Devs", "Monitors")
        os.makedirs(ms_dst, exist_ok=True)
        for fn in ("Multiscan", "Multiscan.info", "VGAOnly"):
            fp = os.path.join(ms_src, fn)
            if os.path.exists(fp):
                shutil.copy2(fp, os.path.join(ms_dst, fn))

    startup_txt = (
        "stack 65536\n"
        "If Exists Devs:Monitors/Multiscan\n"
        "  Run >NIL: Devs:Monitors/Multiscan\n"
        "EndIf\n"
        f"cd {pkg_name}\n"
        "QuakeAura3D\n"
    )

    # 3. Paczka FS-UAE / WinUAE ZIP
    fsuae_zip = os.path.join(rel_dir, "Quake_Aura3D_AGA_FSUAE.zip")
    with zipfile.ZipFile(fsuae_zip, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("S/startup-sequence", startup_txt)
        for r_dir, dirs, files in os.walk(stage_dir):
            dirs.sort()
            for fn in sorted(files):
                fp = os.path.join(r_dir, fn)
                zf.write(fp, os.path.relpath(fp, stage_dir))

    # 4. Bootowalny dysk HDF dla THEA1200 / Amiberry
    hdf_path = os.path.join(rel_dir, "Quake_Aura3D_AGA.hdf")
    write_bootable_hdf(hdf_path, stage_dir, pkg_name)

    # 5. Paczka THEA1200 ZIP (HDF + pełny CFG pod THEA1200)
    thea_zip = os.path.join(rel_dir, "Quake_Aura3D_AGA_THEA1200.zip")
    thea_cfg = (
        "amiberry.gfx_auto_height=false\n"
        "amiberry.gfx_auto_crop=false\n"
        "amiberry.gfx_manual_crop=false\n"
        "amiberry.gfx_vertical_offset=0\n"
        "amiberry.gfx_manual_crop_height=284\n"
        "amiberry.gfx_horizontal_offset=0\n"
        "amiberry.gfx_manual_crop_width=752\n"
        "gfx_center_vertical=none\n"
        "gfx_center_horizontal=none\n"
        "gfx_linemode=double\n"
        "chipmem_size=4\n"
        "fastmem_size=8\n"
        "z3mem_size=32\n"
        "bogomem_size=0\n"
        "blitter_cycle_exact=false\n"
        "immediate_blits=true\n"
        "waiting_blits=disabled\n"
        "fast_copper=true\n"
        "amiberry.force_jit=true\n"
        "amiberry.force_fpu_jit=false\n"
        "comp_fpu=false\n"
        "cachesize=16384\n"
        "ntsc=false\n"
        "amiberry.joyport_hotbutton=\n"
        "joyport0mode=mousenowheel\n"
        "joyportname0=MOUSE0\n"
        "joyport1mode=cd32joy\n"
        "joyportname1=JOY0\n"
        "joyport1_amiberry_custom_none_dpup=Joy2 Up\n"
        "joyport1_amiberry_custom_none_dpdown=Joy2 Down\n"
        "joyport1_amiberry_custom_none_dpleft=Joy2 Left\n"
        "joyport1_amiberry_custom_none_dpright=Joy2 Right\n"
        "joyport1_amiberry_custom_none_y=Joy2 CD32 Yellow\n"
        "joyport1_amiberry_custom_none_x=Joy2 CD32 Green\n"
        "joyport1_amiberry_custom_none_a=Joy2 CD32 Red\n"
        "joyport1_amiberry_custom_none_b=Joy2 CD32 Blue\n"
        "joyport1_amiberry_custom_none_leftshoulder=Joy2 CD32 RWD\n"
        "joyport1_amiberry_custom_none_rightshoulder=Joy2 CD32 FFW\n"
        "joyport1_amiberry_custom_none_guide=Joy2 CD32 Play\n"
        "joyportname2=JOY1\n"
        "joyportname3=JOY2\n"
        "input.mouse_speed=100\n"
        "manhattan.joyport0_is_default=true\n"
        "manhattan.joyport1_is_default=true\n"
        "manhattan.amiga_model=A1200R310\n"
        "manhattan.cpu_speed=3\n"
        "comp_optimize=true\n"
        "comp_trustbyte=indirect\n"
    )
    cfg_path = os.path.join(rel_dir, "Quake_Aura3D_AGA.cfg")
    with open(cfg_path, "w", encoding="utf-8", newline="\n") as cf:
        cf.write(thea_cfg)
    with zipfile.ZipFile(thea_zip, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.write(hdf_path, os.path.basename(hdf_path))
        zf.writestr("Quake_Aura3D_AGA.cfg", thea_cfg)

    # 6. Archiwum LHA pod prawdziwą Amigę / Workbench
    lha_path = os.path.join(rel_dir, "Quake_Aura3D_AGA.lha")
    write_lha_archive(lha_path, stage_dir)

    shutil.rmtree(stage_dir, ignore_errors=True)
    print(f"[OK] Paczki gotowe w {rel_dir}:")
    for p in (fsuae_zip, hdf_path, thea_zip, lha_path):
        print(f"     - {os.path.basename(p)} ({os.path.getsize(p)} B)")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--pak", help="Opcjonalna ścieżka do oryginalnego PAK0.PAK")
    ap.add_argument("--map", default="maps/e1m1.bsp", help="Mapa w PAK0.PAK")
    ap.add_argument("--cpu", default="-m68020", help="Docelowe CPU (domyślnie -m68020)")
    args = ap.parse_args()
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    build_all(root, pak=args.pak, map_name=args.map, cpu=args.cpu)
