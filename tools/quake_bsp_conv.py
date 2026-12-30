#!/usr/bin/env python3
"""
quake_bsp_conv.py - Konwerter map Quake (PAK0.PAK / BSP v29) dla silnika Aura3D AGA (M68k)

Tryby działania:
1. Z oryginalnym plikiem PAK0.PAK (np. shareware/pełny Quake):
   python3 tools/quake_bsp_conv.py --pak /sciezka/do/PAK0.PAK --map maps/e1m1.bsp
2. Bez pliku PAK0.PAK (generuje gotową, grywalną mapę w stylu Quake E1M1 "Slipgate Complex"):
   python3 tools/quake_bsp_conv.py

Wyjście (katalog data/):
  - q_pal256.bin      : paleta 256 x 3 B (RGB 0..255)
  - q_shade_lut.bin   : tablica cieniowania 16 x 256 B (format Aura3D shade_lut_v2)
  - q_textures.bin    : N tekstur 128 x 128 B (surowe indeksy palety dla draw_uv_z_tri)
  - q_level.bin       : geometria poziomu (wierzchołki + trójkąty + kolizje AABB)
  - q_meta.json       : podsumowanie poziomu i ewentualnych plików źródłowych
"""

import argparse
import json
import math
import os
import random
import re
import struct
import sys

# ============================================================================
# Pomocnicze funkcje kolorów i palety (styl Quake: brąz, stal, oliwka, lawa)
# ============================================================================

def build_quake_palette():
    """Buduje 256-kolorową paletę w klimacie Quake (gotycki brąz, stal, lawa, slipgate)."""
    pal = [(0, 0, 0)] * 256

    def ramp(start, count, c0, c1):
        for i in range(count):
            t = i / max(1, count - 1)
            r = int(round(c0[0] + (c1[0] - c0[0]) * t))
            g = int(round(c0[1] + (c1[1] - c0[1]) * t))
            b = int(round(c0[2] + (c1[2] - c0[2]) * t))
            pal[start + i] = (max(0, min(255, r)), max(0, min(255, g)), max(0, min(255, b)))

    # 0..15: Czerń i zimna stal / beton
    ramp(0, 16, (8, 8, 10), (220, 224, 232))
    # 16..47: Charakterystyczny brązowo-beżowy kamień Quake
    ramp(16, 32, (20, 15, 11), (195, 158, 120))
    # 48..79: Ciemny brąz / rdzawy metal industrialny
    ramp(48, 32, (26, 14, 9), (208, 126, 76))
    # 80..111: Oliwka / mech / zgniła zieleń E1M1
    ramp(80, 32, (16, 22, 12), (146, 168, 96))
    # 112..143: Chłodna szaro-błękitna stal / płyty
    ramp(112, 32, (16, 20, 28), (168, 186, 212))
    # 144..175: Lawa / ogień / żar (pomarańcz -> żółć)
    ramp(144, 32, (64, 8, 0), (255, 238, 120))
    # 176..207: Portal Slipgate / cyjan / elektryczny błękit
    ramp(176, 32, (10, 24, 64), (132, 236, 255))
    # 208..231: Fioletowy blask run / energia
    ramp(208, 24, (28, 10, 44), (224, 140, 255))
    # 232..247: Czerwień alarmowa / krew
    ramp(232, 16, (40, 4, 4), (240, 68, 52))
    # 248..255: Kolory HUD / jasne akcenty
    pal[248] = (255, 255, 255)  # biały tekst
    pal[249] = (230, 196, 92)   # złoty HUD Quake
    pal[250] = (140, 110, 62)   # ramka HUD brąz
    pal[251] = (72, 54, 36)     # tło HUD
    pal[252] = (48, 36, 24)     # ciemne tło HUD
    pal[253] = (255, 96, 32)    # celownik / trafienie
    pal[254] = (64, 224, 128)   # zdrowie OK
    pal[255] = (96, 176, 255)   # pancerz / energia
    return pal


def nearest_color(r, g, b, pal):
    best_i = 0
    best_d = 10**9
    for i, (pr, pg, pb) in enumerate(pal):
        dr = r - pr
        dg = g - pg
        db = b - pb
        d = dr * dr + dg * dg + db * db
        if d < best_d:
            best_d = d
            best_i = i
    return best_i


def build_shade_lut(pal):
    """Generuje tablicę 16 x 256 bajtów: poziom 0=najciemniejszy, 15=najjaśniejszy."""
    lut = bytearray(16 * 256)
    for lvl in range(16):
        # Poziom 15 = lekko rozjaśniony, 12 = bazowy, 0 = bardzo ciemny
        factor = 0.22 + (lvl / 15.0) * 0.92
        for c in range(256):
            r, g, b = pal[c]
            # Kolory lawy i portalu (144..207) słabiej gasną w cieniu (emissive feel)
            if 144 <= c <= 207:
                ef = max(factor, 0.72)
                nr = min(255, int(r * ef))
                ng = min(255, int(g * ef))
                nb = min(255, int(b * ef))
            else:
                nr = min(255, int(r * factor))
                ng = min(255, int(g * factor))
                nb = min(255, int(b * factor))
            lut[lvl * 256 + c] = nearest_color(nr, ng, nb, pal)
    return bytes(lut)


# ============================================================================
# Generator proceduralnych tekstur 128x128 w estetyce Quake E1M1
# ============================================================================

def gen_procedural_textures():
    """Zwraca 6 tekstur 128x128 B zoptymalizowanych pod paletę build_quake_palette()."""
    rng = random.Random(19960622)  # data premiery Quake :)
    textures = []

    def noise_grid():
        return [[rng.randint(-4, 4) for _ in range(128)] for _ in range(128)]

    n = noise_grid()

    # Tex 0: Cegły / gotycki kamień (brązowy ramp 16..47)
    t0 = bytearray(128 * 128)
    for y in range(128):
        row = y // 32
        off = 32 if (row % 2) else 0
        for x in range(128):
            bx = (x + off) % 64
            by = y % 32
            if bx < 2 or by < 2 or bx > 62 or by > 30:
                val = 19 + (n[y][x] // 3)
            else:
                bevel = 0
                if by < 5 or bx < 5:
                    bevel = 4
                elif by > 27 or bx > 59:
                    bevel = -4
                val = 30 + bevel + (n[y][x] // 2)
                # lekki akcent mchu przy dole cegły
                if by > 25 and ((x * 7 + y * 3) % 19 == 0):
                    val = 88 + (rng.randint(0, 5))
            t0[y * 128 + x] = max(16, min(47, val)) if val < 80 else val
    textures.append(bytes(t0))

    # Tex 1: Nitowana stal / rdzawy metal industrialny (48..79 + 112..143)
    t1 = bytearray(128 * 128)
    for y in range(128):
        for x in range(128):
            px = x % 64
            py = y % 64
            if px == 0 or py == 0 or px == 63 or py == 63:
                c = 115
            elif (px in (5, 58) and py in (5, 58)):
                c = 138  # jasny nit
            elif (px in (6, 59) and py in (6, 59)):
                c = 116
            elif py < 8:
                c = 128 + (n[y][x] // 3)
            elif py > 56:
                c = 58 + (n[y][x] // 2)  # rdza przy podłodze
            else:
                # pionowe żebra
                rib = 3 if (px % 16) < 3 else (-2 if (px % 16) == 15 else 0)
                base = 124 if ((px + py) & 64) == 0 else 64
                c = base + rib + (n[y][x] // 2)
                if base == 64:
                    c = max(48, min(79, c))
                else:
                    c = max(112, min(143, c))
            t1[y * 128 + x] = c
    textures.append(bytes(t1))

    # Tex 2: Posadzka z płyt betonowych / metalowych (16..47 + kratka)
    t2 = bytearray(128 * 128)
    for y in range(128):
        for x in range(128):
            px = x % 32
            py = y % 32
            if px < 2 or py < 2:
                c = 18
            elif (px + py) < 5:
                c = 36
            elif (px + py) > 58:
                c = 22
            else:
                c = 27 + (n[y][x] // 2)
                if ((x // 32) + (y // 32)) % 2 == 0:
                    c += 3
            t2[y * 128 + x] = max(16, min(47, c))
    textures.append(bytes(t2))

    # Tex 3: Strop z belkami i świetlikiem
    t3 = bytearray(128 * 128)
    for y in range(128):
        for x in range(128):
            if (x % 64) < 6 or (y % 64) < 6:
                c = 20 + (n[y][x] // 3)
                c = max(16, min(47, c))
            elif 22 <= (x % 64) <= 42 and 22 <= (y % 64) <= 42:
                c = 14 + ((x + y) % 2)  # lampa sufitowa
            else:
                c = 117 + (n[y][x] // 3)
                c = max(112, min(143, c))
            t3[y * 128 + x] = c
    textures.append(bytes(t3))

    # Tex 4: Żarząca się lawa (144..175)
    t4 = bytearray(128 * 128)
    for y in range(128):
        for x in range(128):
            v = (
                math.sin(x * 0.09817) * 0.5
                + math.cos(y * 0.09817) * 0.5
                + math.sin((x + y) * 0.04908) * 0.6
                + math.cos((x - y * 2) * 0.04908) * 0.4
            )
            idx = int(160 + v * 7.5 + n[y][x] * 0.5)
            t4[y * 128 + x] = max(144, min(175, idx))
    textures.append(bytes(t4))

    # Tex 5: Portal Slipgate / runy energetyczne (176..207 + 208..231)
    t5 = bytearray(128 * 128)
    for y in range(128):
        for x in range(128):
            dx = x - 64
            dy = y - 64
            d = math.sqrt(dx * dx + dy * dy)
            ang = math.atan2(dy, dx)
            if d > 56:
                c = 118 + (n[y][x] // 3)
            elif d > 48:
                c = 249 if ((x // 4 + y // 4) % 2 == 0) else 250  # złota runiczna rama
            else:
                swirl = math.sin(d * 0.28 + ang * 4.0) * 0.5 + 0.5
                if swirl > 0.65:
                    c = int(192 + (swirl - 0.65) * 40)
                    c = max(176, min(207, c))
                else:
                    c = int(214 + swirl * 22)
                    c = max(208, min(231, c))
            t5[y * 128 + x] = c
    textures.append(bytes(t5))

    return textures


# ============================================================================
# Generator mapy 3D w stylu Quake E1M1 "Slipgate Complex"
# (Współrzędne świata: X prawo, Y góra, Z przód; 1 jednostka = ~1 px w skali Quake)
# ============================================================================

def add_subdivided_quad(verts, tris, p0, p1, p2, p3, tex_id, shade, u_rep=1, v_rep=1, sub_u=2, sub_v=2):
    """Dzieli prostokąt na siatkę sub_u x sub_v i emituje trójkąty (bez zniekształceń UV)."""
    def lerp3(a, b, t):
        return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)

    grid = []
    for iv in range(sub_v + 1):
        tv = iv / sub_v
        left = lerp3(p0, p3, tv)
        right = lerp3(p1, p2, tv)
        row = []
        for iu in range(sub_u + 1):
            tu = iu / sub_u
            pt = lerp3(left, right, tu)
            idx = len(verts)
            verts.append((int(round(pt[0])), int(round(pt[1])), int(round(pt[2]))))
            row.append((idx, tu * u_rep, tv * v_rep))
        grid.append(row)

    for iv in range(sub_v):
        for iu in range(sub_u):
            i00, u00, v00 = grid[iv][iu]
            i10, u10, v10 = grid[iv][iu + 1]
            i11, u11, v11 = grid[iv + 1][iu + 1]
            i01, u01, v01 = grid[iv + 1][iu]

            def uv_byte(val):
                # trzymamy UV w 0..127 dla szybkiego wrapu Aura3D
                return max(0, min(127, int(round((val % 1.0) * 127 if val >= 1.0 else val * 127))))

            # Proste mapowanie kafelka na 0..127 bez skoku przy krawędzi
            def tile_uv(a, b, c):
                mn = min(a, b, c)
                base = math.floor(mn)
                res = []
                for x in (a, b, c):
                    val = int(round((x - base) * 127))
                    res.append(max(0, min(127, val)))
                return res

            u_a, u_b, u_c = tile_uv(u00, u10, u11)
            v_a, v_b, v_c = tile_uv(v00, v10, v11)
            tris.append((i00, i10, i11, u_a, v_a, u_b, v_b, u_c, v_c, tex_id, shade))

            u_a2, u_b2, u_c2 = tile_uv(u00, u11, u01)
            v_a2, v_b2, v_c2 = tile_uv(v00, v11, v01)
            tris.append((i00, i11, i01, u_a2, v_a2, u_b2, v_b2, u_c2, v_c2, tex_id, shade))


def add_box(verts, tris, colliders, x0, y0, z0, x1, y1, z1, tex_side=1, tex_top=2, shade=12, sub=1, collide=True):
    """Dodaje blok 3D (filar, skrzynia, podest) i opcjonalny kolider XZ."""
    # Przód (z0)
    add_subdivided_quad(verts, tris, (x0, y1, z0), (x1, y1, z0), (x1, y0, z0), (x0, y0, z0), tex_side, shade, 1, 1, sub, sub)
    # Tył (z1)
    add_subdivided_quad(verts, tris, (x1, y1, z1), (x0, y1, z1), (x0, y0, z1), (x1, y0, z1), tex_side, max(6, shade - 1), 1, 1, sub, sub)
    # Lewa (x0)
    add_subdivided_quad(verts, tris, (x0, y1, z1), (x0, y1, z0), (x0, y0, z0), (x0, y0, z1), tex_side, max(6, shade - 2), 1, 1, sub, sub)
    # Prawa (x1)
    add_subdivided_quad(verts, tris, (x1, y1, z0), (x1, y1, z1), (x1, y0, z1), (x1, y0, z0), tex_side, max(6, shade - 2), 1, 1, sub, sub)
    # Góra (y1)
    add_subdivided_quad(verts, tris, (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0), tex_top, min(15, shade + 1), 1, 1, sub, sub)
    if collide:
        colliders.append((int(x0), int(z0), int(x1), int(z1)))


def generate_slipgate_e1m1():
    """Tworzy poziom 3D w stylu Quake E1M1 z korytarzem, mostem nad lawą, filarami i Slipgate."""
    verts = []
    tris = []
    colliders = []

    # Główna hala: X w [-420, 420], Y w [-90, 210], Z w [-300, 1180]
    X0, X1 = -420, 420
    Y0, Y1 = -90, 210
    Z0, Z1 = -300, 1180

    # Podłoga przed kanałem lawy: Z [-300, 420]
    add_subdivided_quad(verts, tris, (X0, Y0, 420), (X1, Y0, 420), (X1, Y0, Z0), (X0, Y0, Z0), tex_id=2, shade=11, u_rep=4, v_rep=4, sub_u=4, sub_v=4)
    # Podłoga za kanałem lawy: Z [660, 1180]
    add_subdivided_quad(verts, tris, (X0, Y0, Z1), (X1, Y0, Z1), (X1, Y0, 660), (X0, Y0, 660), tex_id=2, shade=12, u_rep=4, v_rep=3, sub_u=4, sub_v=3)

    # Kanał lawy: Z [420, 660], obniżony na Y = -135
    add_subdivided_quad(verts, tris, (X0, -135, 660), (X1, -135, 660), (X1, -135, 420), (X0, -135, 420), tex_id=4, shade=15, u_rep=4, v_rep=2, sub_u=4, sub_v=2)
    # Krawędzie kanału lawy
    add_subdivided_quad(verts, tris, (X0, Y0, 420), (X1, Y0, 420), (X1, -135, 420), (X0, -135, 420), tex_id=0, shade=9, u_rep=4, v_rep=1, sub_u=4, sub_v=1)
    add_subdivided_quad(verts, tris, (X1, Y0, 660), (X0, Y0, 660), (X0, -135, 660), (X1, -135, 660), tex_id=0, shade=9, u_rep=4, v_rep=1, sub_u=4, sub_v=1)

    # Most nad lawą (X w [-110, 110], Z w [420, 660])
    add_subdivided_quad(verts, tris, (-110, Y0, 660), (110, Y0, 660), (110, Y0, 420), (-110, Y0, 420), tex_id=1, shade=13, u_rep=1, v_rep=2, sub_u=2, sub_v=2)
    # Boki mostu
    add_subdivided_quad(verts, tris, (-110, Y0, 420), (-110, Y0, 660), (-110, -110, 660), (-110, -110, 420), tex_id=1, shade=10, u_rep=2, v_rep=1, sub_u=2, sub_v=1)
    add_subdivided_quad(verts, tris, (110, Y0, 660), (110, Y0, 420), (110, -110, 420), (110, -110, 660), tex_id=1, shade=10, u_rep=2, v_rep=1, sub_u=2, sub_v=1)

    # Strop
    add_subdivided_quad(verts, tris, (X0, Y1, Z0), (X1, Y1, Z0), (X1, Y1, Z1), (X0, Y1, Z1), tex_id=3, shade=10, u_rep=4, v_rep=6, sub_u=4, sub_v=5)

    # Ściany zewnętrzne
    # Tylna (za graczem, Z0)
    add_subdivided_quad(verts, tris, (X1, Y1, Z0), (X0, Y1, Z0), (X0, Y0, Z0), (X1, Y0, Z0), tex_id=0, shade=10, u_rep=4, v_rep=2, sub_u=4, sub_v=2)
    # Przednia (daleka hala, Z1)
    add_subdivided_quad(verts, tris, (X0, Y1, Z1), (X1, Y1, Z1), (X1, Y0, Z1), (X0, Y0, Z1), tex_id=0, shade=11, u_rep=4, v_rep=2, sub_u=4, sub_v=2)
    # Lewa (X0)
    add_subdivided_quad(verts, tris, (X0, Y1, Z0), (X0, Y1, Z1), (X0, Y0, Z1), (X0, Y0, Z0), tex_id=0, shade=9, u_rep=6, v_rep=2, sub_u=6, sub_v=2)
    # Prawa (X1)
    add_subdivided_quad(verts, tris, (X1, Y1, Z1), (X1, Y1, Z0), (X1, Y0, Z0), (X1, Y0, Z1), tex_id=0, shade=9, u_rep=6, v_rep=2, sub_u=6, sub_v=2)

    # Filarowy korytarz w pierwszej hali
    for z in (120, 320):
        add_box(verts, tris, colliders, -310, Y0, z - 40, -230, Y1, z + 40, tex_side=1, tex_top=2, shade=12, sub=1)
        add_box(verts, tris, colliders, 230, Y0, z - 40, 310, Y1, z + 40, tex_side=1, tex_top=2, shade=12, sub=1)

    # Filary w drugiej hali
    for z in (820, 1020):
        add_box(verts, tris, colliders, -310, Y0, z - 36, -238, Y1, z + 36, tex_side=1, tex_top=2, shade=13, sub=1)
        add_box(verts, tris, colliders, 238, Y0, z - 36, 310, Y1, z + 36, tex_side=1, tex_top=2, shade=13, sub=1)

    # Skrzynie Quake w pierwszej hali
    add_box(verts, tris, colliders, -170, Y0, 150, -100, -20, 220, tex_side=1, tex_top=2, shade=14, sub=1)
    add_box(verts, tris, colliders, 120, Y0, 220, 190, -10, 290, tex_side=1, tex_top=2, shade=13, sub=1)

    # Podest i BRAMA SLIPGATE na końcu drugiej hali
    add_box(verts, tris, colliders, -150, Y0, 960, 150, -56, 1140, tex_side=0, tex_top=2, shade=13, sub=2, collide=False)
    # Lewy i prawy pylon bramy Slipgate
    add_box(verts, tris, colliders, -135, -56, 1060, -90, 130, 1120, tex_side=1, tex_top=2, shade=14, sub=1)
    add_box(verts, tris, colliders, 90, -56, 1060, 135, 130, 1120, tex_side=1, tex_top=2, shade=14, sub=1)
    # Nadproże bramy
    add_box(verts, tris, colliders, -135, 100, 1060, 135, 145, 1120, tex_side=1, tex_top=2, shade=14, sub=1, collide=False)
    # Świecący portal Slipgate (tex 5)
    add_subdivided_quad(verts, tris, (-90, 100, 1090), (90, 100, 1090), (90, -56, 1090), (-90, -56, 1090), tex_id=5, shade=15, u_rep=1, v_rep=1, sub_u=2, sub_v=2)

    # Kolidery ścian zewnętrznych (zapas dla gracza)
    # Gracz jest ograniczony w kodzie M68k do [-380..380] x [-250..1120]
    spawn = (0, 0, -120)
    return verts, tris, colliders, spawn


# ============================================================================
# Parser prawdziwego Quake PAK0.PAK + BSP v29
# ============================================================================

def read_pak_file(pak_path, target_name):
    with open(pak_path, "rb") as f:
        magic, dir_ofs, dir_len = struct.unpack("<4sII", f.read(12))
        if magic != b"PACK":
            raise ValueError("To nie jest prawidłowy plik Quake PAK (brak nagłówka PACK)")
        f.seek(dir_ofs)
        count = dir_len // 64
        tlow = target_name.lower()
        for _ in range(count):
            name_raw, ofs, sz = struct.unpack("<56sII", f.read(64))
            name = name_raw.split(b"\x00", 1)[0].decode("ascii", "ignore").lower()
            if name == tlow:
                f.seek(ofs)
                return f.read(sz)
    raise FileNotFoundError(f"Nie znaleziono '{target_name}' w {pak_path}")


def convert_quake_bsp(pak_path, map_name, max_tris=900, max_tex=16):
    """Wyciąga paletę, tekstury (miptex) i geometrię z oryginalnego PAK0.PAK / BSP v29."""
    pal_raw = read_pak_file(pak_path, "gfx/palette.lmp")
    pal = [(pal_raw[i * 3], pal_raw[i * 3 + 1], pal_raw[i * 3 + 2]) for i in range(256)]
    bsp = read_pak_file(pak_path, map_name)

    ver = struct.unpack("<I", bsp[0:4])[0]
    if ver != 29:
        raise ValueError(f"Nieobsługiwana wersja BSP: {ver} (oczekiwano 29 dla Quake 1)")

    # Lumps BSP v29: (offset, size)
    lumps = [struct.unpack("<II", bsp[4 + i * 8:12 + i * 8]) for i in range(15)]
    L_ENTITIES, L_PLANES, L_TEX, L_VERTS, L_VIS, L_NODES, L_TEXINFO, L_FACES = range(8)
    L_EDGES, L_SURFEDGES = 12, 13

    # Punkt startu z encji (Quake: X, Y, Z gdzie Z=góra)
    ent_txt = bsp[lumps[L_ENTITIES][0]:lumps[L_ENTITIES][0] + lumps[L_ENTITIES][1]].decode("ascii", "ignore")
    qspawn = (0.0, 0.0, 0.0)
    m = re.search(r'"classname"\s+"info_player_start"[^}]*"origin"\s+"([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)"', ent_txt, re.S)
    if not m:
        m = re.search(r'"origin"\s+"([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)"[^}]*"classname"\s+"info_player_start"', ent_txt, re.S)
    if m:
        qspawn = (float(m.group(1)), float(m.group(2)), float(m.group(3)))
    sx0, sy0, sz0 = qspawn[0], qspawn[1], qspawn[2] + 24.0  # wysokość oczu

    # Wierzchołki w oryginalnej przestrzeni Quake (do liczenia UV)
    v_ofs, v_sz = lumps[L_VERTS]
    qverts = [
        struct.unpack("<fff", bsp[v_ofs + i * 12:v_ofs + (i + 1) * 12])
        for i in range(v_sz // 12)
    ]

    # Płaszczyzny (normalne do cieniowania kierunkowego)
    p_ofs, p_sz = lumps[L_PLANES]
    planes = [
        struct.unpack("<fff", bsp[p_ofs + i * 20:p_ofs + i * 20 + 12])
        for i in range(p_sz // 20)
    ]

    # Krawędzie i surfedges
    e_ofs, e_sz = lumps[L_EDGES]
    edges = [struct.unpack("<HH", bsp[e_ofs + i * 4:e_ofs + i * 4 + 4]) for i in range(e_sz // 4)]
    se_ofs, se_sz = lumps[L_SURFEDGES]
    surfedges = [struct.unpack("<i", bsp[se_ofs + i * 4:se_ofs + i * 4 + 4])[0] for i in range(se_sz // 4)]

    # Wszystkie definicje miptex (nagłówki)
    t_ofs, t_sz = lumps[L_TEX]
    n_tex = struct.unpack("<I", bsp[t_ofs:t_ofs + 4])[0]
    tex_offsets = [struct.unpack("<i", bsp[t_ofs + 4 + i * 4:t_ofs + 8 + i * 4])[0] for i in range(n_tex)]

    def load_miptex(mid):
        if mid < 0 or mid >= n_tex:
            return None, 64, 64
        to = tex_offsets[mid]
        if to < 0:
            return None, 64, 64
        base = t_ofs + to
        if base + 40 > len(bsp):
            return None, 64, 64
        name_raw, w, h, m0, _, _, _ = struct.unpack("<16sIIIIII", bsp[base:base + 40])
        if w <= 0 or h <= 0 or m0 == 0 or (base + m0 + w * h) > len(bsp):
            return None, 64, 64
        name = name_raw.split(b"\x00", 1)[0].decode("ascii", "ignore").lower()
        px = bsp[base + m0:base + m0 + w * h]
        tex128 = bytearray(128 * 128)
        for y in range(128):
            sy = (y * h) // 128
            for x in range(128):
                sx = (x * w) // 128
                tex128[y * 128 + x] = px[sy * w + sx]
        return (name, bytes(tex128)), w, h

    # Texinfo (40 B: s_vec[3], s_ofs, t_vec[3], t_ofs, miptex, flags)
    ti_ofs, ti_sz = lumps[L_TEXINFO]
    texinfos = []
    for i in range(ti_sz // 40):
        texinfos.append(struct.unpack("<ffffffffii", bsp[ti_ofs + i * 40:ti_ofs + (i + 1) * 40]))

    # Wybierz ściany najbliżej gracza (info_player_start) i nie-triggerowe
    f_ofs, f_sz = lumps[L_FACES]
    n_faces = f_sz // 20
    candidates = []
    for fi in range(n_faces):
        plane_num, side, first_e, num_e, ti_idx, _, _, _, _, _ = struct.unpack(
            "<HHihhBBBBi", bsp[f_ofs + fi * 20:f_ofs + (fi + 1) * 20]
        )
        if num_e < 3 or ti_idx < 0 or ti_idx >= len(texinfos):
            continue
        ti = texinfos[ti_idx]
        if ti[9] != 0:  # pomiń specjalne/nie-rysowane ściany (np. trigger/sky bez UV)
            continue
        poly = []
        cx = cy = cz = 0.0
        for k in range(num_e):
            se = surfedges[first_e + k]
            vi = edges[se][0] if se >= 0 else edges[-se][1]
            poly.append(vi)
            vx, vy, vz = qverts[vi]
            cx += vx
            cy += vy
            cz += vz
        inv = 1.0 / len(poly)
        dx = cx * inv - sx0
        dy = cy * inv - sy0
        dz = cz * inv - sz0
        dist2 = dx * dx + dy * dy + dz * dz
        # Pomiń ściany zbyt daleko od pierwszej hali E1M1
        if dist2 > (1500.0 * 1500.0):
            continue
        candidates.append((dist2, fi, plane_num, side, ti, poly))

    candidates.sort(key=lambda x: x[0])

    # Zlicz najczęściej używane miptex i załaduj do max_tex oryginalnych tekstur Quake'a
    tex_freq = {}
    est_tris = 0
    chosen = []
    for c in candidates:
        poly = c[5]
        nt = len(poly) - 2
        if est_tris + nt > max_tris:
            continue
        chosen.append(c)
        mid = c[4][8]
        tex_freq[mid] = tex_freq.get(mid, 0) + nt
        est_tris += nt
        if est_tris >= max_tris:
            break

    top_mids = [mid for mid, _ in sorted(tex_freq.items(), key=lambda x: -x[1])[:max_tex]]
    mid_to_local = {}
    textures = []
    tex_dims = []
    for mid in top_mids:
        res, w, h = load_miptex(mid)
        if res is None:
            continue
        mid_to_local[mid] = len(textures)
        textures.append(res[1])
        tex_dims.append((w, h))
    if not textures:
        textures = gen_procedural_textures()
        tex_dims = [(64, 64)] * len(textures)

    # Remapowanie tylko używanych wierzchołków (shifted by spawn, Y=góra)
    vert_remap = {}
    verts = []
    tris = []

    def get_vert(qi):
        if qi in vert_remap:
            return vert_remap[qi]
        qx, qy, qz = qverts[qi]
        # Przesuń względem spawn i zamień osie: Quake (X, Y, Z_up) -> Aura3D (X, Z_up, Y)
        ax = int(round(qx - sx0))
        ay = int(round(qz - sz0))
        az = int(round(qy - sy0))
        idx = len(verts)
        verts.append((ax, ay, az))
        vert_remap[qi] = idx
        return idx

    for _, fi, plane_num, side, ti, poly in chosen:
        mid = ti[8]
        local_tex = mid_to_local.get(mid, 0)
        tw, th = tex_dims[local_tex]
        sx_v, sy_v, sz_v, s_ofs, tx_v, ty_v, tz_v, t_ofs = ti[:8]

        # Cieniowanie kierunkowe z normalnej płaszczyzny (głębia jak w prawdziwym Quake!)
        nx, ny, nz = planes[plane_num] if plane_num < len(planes) else (0.0, 0.0, 1.0)
        if side:
            nx, ny, nz = -nx, -ny, -nz
        # Kierunek światła z góry lekko z boku
        dot = nx * 0.45 + ny * 0.30 + nz * 0.84
        shade = int(round(10.5 + dot * 4.2))
        shade = max(5, min(15, shade))

        # Policz UV wszystkich wierzchołków wielokąta
        uvs = []
        for qi in poly:
            qx, qy, qz = qverts[qi]
            u = (qx * sx_v + qy * sy_v + qz * sz_v + s_ofs) / float(tw)
            v = (qx * tx_v + qy * ty_v + qz * tz_v + t_ofs) / float(th)
            uvs.append((u, v))

        i0_q = poly[0]
        i0 = get_vert(i0_q)
        u0, v0 = uvs[0]
        for k in range(1, len(poly) - 1):
            i1 = get_vert(poly[k])
            i2 = get_vert(poly[k + 1])
            u1, v1 = uvs[k]
            u2, v2 = uvs[k + 1]

            # Zwijaj UV lokalnie wokół minimum trójkąta (0..127 bez skoku)
            umin = math.floor(min(u0, u1, u2))
            vmin = math.floor(min(v0, v1, v2))
            def clamp_uv(val, base):
                return max(0, min(127, int(round((val - base) * 127.0)))) % 128

            tris.append((
                i0, i1, i2,
                clamp_uv(u0, umin), clamp_uv(v0, vmin),
                clamp_uv(u1, umin), clamp_uv(v1, vmin),
                clamp_uv(u2, umin), clamp_uv(v2, vmin),
                local_tex, shade
            ))

    # Punkt startowy jest teraz w (0, 0, 0)
    return pal, textures, verts, tris, [], (0, 0, 0)


# ============================================================================
# Zapis binarny dla silnika Aura3D M68k (big-endian)
# ============================================================================

def write_outputs(out_dir, pal, textures, verts, tris, colliders, spawn, source_label):
    os.makedirs(out_dir, exist_ok=True)

    # 1. Paleta 256 x 3 B
    pal_bytes = bytearray()
    for r, g, b in pal:
        pal_bytes.extend((r, g, b))
    with open(os.path.join(out_dir, "q_pal256.bin"), "wb") as f:
        f.write(pal_bytes)

    # 2. Shade LUT 16 x 256 B
    shade = build_shade_lut(pal)
    with open(os.path.join(out_dir, "q_shade_lut.bin"), "wb") as f:
        f.write(shade)

    # 3. Tekstury 128 x 128 B
    with open(os.path.join(out_dir, "q_textures.bin"), "wb") as f:
        for tex in textures:
            f.write(tex)

    # 4. Poziom w formacie big-endian dla M68k:
    #    Header: 'QBSP' (4B), n_verts.w, n_tris.w, n_tex.w, n_coll.w, spawn_x.w, spawn_y.w, spawn_z.w, pad.w
    #    Verts : n_verts * (x.w, y.w, z.w)
    #    Tris  : n_tris * (i0.w, i1.w, i2.w, u0.b, v0.b, u1.b, v1.b, u2.b, v2.b, tex_id.w, shade.w)  [16 B/tri]
    #    Colls : n_coll * (x0.w, z0.w, x1.w, z1.w) [8 B/coll]
    buf = bytearray()
    buf.extend(b"QBSP")
    buf.extend(struct.pack(">HHHHhhhH", len(verts), len(tris), len(textures), len(colliders),
                           spawn[0], spawn[1], spawn[2], 0))
    for x, y, z in verts:
        buf.extend(struct.pack(">hhh", x, y, z))
    for t in tris:
        i0, i1, i2, u0, v0, u1, v1, u2, v2, tex_id, sh = t
        buf.extend(struct.pack(">HHHBBBBBBHH", i0, i1, i2, u0, v0, u1, v1, u2, v2, tex_id, sh))
    for x0, z0, x1, z1 in colliders:
        buf.extend(struct.pack(">hhhh", x0, z0, x1, z1))

    lvl_path = os.path.join(out_dir, "q_level.bin")
    with open(lvl_path, "wb") as f:
        f.write(buf)

    meta = {
        "source": source_label,
        "verts": len(verts),
        "tris": len(tris),
        "textures": len(textures),
        "colliders": len(colliders),
        "spawn": spawn,
        "level_bytes": len(buf),
    }
    with open(os.path.join(out_dir, "q_meta.json"), "w", encoding="utf-8") as f:
        json.dump(meta, f, indent=2, ensure_ascii=False)

    print(f"[OK] Wygenerowano dane Quake-Aura3D ({source_label}):")
    print(f"     wierzchołki={len(verts)}, trójkąty={len(tris)}, tekstury={len(textures)} (128x128), kolizje={len(colliders)}")
    print(f"     q_level.bin={len(buf)} B, spawn={spawn}")


def main():
    ap = argparse.ArgumentParser(description="Konwerter Quake PAK/BSP dla silnika Aura3D AGA")
    ap.add_argument("--pak", help="Ścieżka do legalnego pliku PAK0.PAK (Quake 1)")
    ap.add_argument("--map", default="maps/e1m1.bsp", help="Nazwa mapy wewnątrz PAK (np. maps/e1m1.bsp)")
    ap.add_argument("--max-tris", type=int, default=1600, help="Limit trójkątów dla mapy BSP")
    ap.add_argument("--out", default="data", help="Katalog wyjściowy")
    args = ap.parse_args()

    if args.pak and os.path.isfile(args.pak):
        pal, textures, verts, tris, colliders, spawn = convert_quake_bsp(args.pak, args.map, args.max_tris)
        write_outputs(args.out, pal, textures, verts, tris, colliders, spawn, f"{os.path.basename(args.pak)}:{args.map}")
    else:
        pal = build_quake_palette()
        textures = gen_procedural_textures()
        verts, tris, colliders, spawn = generate_slipgate_e1m1()
        write_outputs(args.out, pal, textures, verts, tris, colliders, spawn, "procedural:slipgate_e1m1")


if __name__ == "__main__":
    main()
