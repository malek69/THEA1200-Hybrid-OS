#!/usr/bin/env python3
"""Buduje lekki plik HybridOS/metadata.db (key\\tyear\\tgenre\\tpub\\toverview)
z opcjonalnych źródeł podanych przez użytkownika:
  - LaunchBox Metadata.zip (używa <ReleaseYear> z fallbackiem do <ReleaseDate>)
  - Lokalne pliki Demos/*.nfo
  - Wyciągnięte listy z AGS (demos_by_year/group/genre/aga)
  - Opcjonalny zrzut demozoo-export.sql.gz (tylko dla dem z lokalnych *.idx)

Użycie:
  python3 tools/build_metadata_db.py --launchbox Metadata.zip --out metadata.db
"""

import argparse
import glob
import gzip
import os
import re
import xml.etree.ElementTree as ET
import zipfile


def norm_key(s: str) -> str:
    s = (s or "").lower()
    s = re.sub(r"\([^)]*\)|\[[^\]]*\]", "", s)
    return re.sub(r"[^a-z0-9]", "", s)[:48]


def load_launchbox(zip_path: str, db: dict) -> int:
    added = 0
    with zipfile.ZipFile(zip_path) as z:
        with z.open("Metadata.xml") as f:
            for _, elem in ET.iterparse(f, events=("end",)):
                if elem.tag == "Game":
                    plat = elem.findtext("Platform") or ""
                    if plat in ("Commodore Amiga", "Commodore Amiga CD32"):
                        key = norm_key(elem.findtext("Name") or "")
                        if len(key) >= 2:
                            ry = (elem.findtext("ReleaseYear") or "").strip()
                            rd = (elem.findtext("ReleaseDate") or "").strip()
                            yr = ry[:4] if re.match(r"^\d{4}", ry) else (rd[:4] if re.match(r"^\d{4}", rd) else "")
                            gnr = (elem.findtext("Genres") or "").strip().split(";")[0].strip().replace("\t", " ")
                            pub = (elem.findtext("Publisher") or "").strip().replace("\t", " ")
                            ov = re.sub(r"\s+", " ", (elem.findtext("Overview") or "").strip().replace("\t", " "))[:300]
                            prev = db.get(key)
                            if not prev:
                                db[key] = [yr, gnr, pub, ov]
                                added += 1
                            else:
                                if yr and not prev[0]:
                                    prev[0] = yr
                                if ov and not prev[3]:
                                    prev[3] = ov
                    elem.clear()
    return added


def load_nfo_dir(nfo_dir: str, db: dict) -> int:
    added = 0
    for p in sorted(glob.glob(os.path.join(nfo_dir, "*.nfo"))):
        stem = os.path.splitext(os.path.basename(p))[0]
        key = norm_key(stem)
        txt = open(p, encoding="utf-8", errors="ignore").read().strip().replace("\t", " ").replace("\n", " ")
        m = re.search(r"\b(19\d\d|20[0-2]\d)\b", txt)
        yr = m.group(1) if m else ""
        parts = [x.strip() for x in txt.split(",")]
        pub = parts[2] if len(parts) >= 3 else ""
        db[key] = [yr, "Demo AGA", pub, txt[:220]]
        added += 1
    return added


def iter_copy(gz, wanted: set):
    cur, cols = None, None
    for line in gz:
        if cur is None:
            if line.startswith("COPY public."):
                m = re.match(r"COPY public\.(\w+) \((.+)\) FROM stdin;", line)
                if m and m.group(1) in wanted:
                    cur = m.group(1)
                    cols = [c.strip().strip('"') for c in m.group(2).split(",")]
        else:
            if line == "\\.\n":
                cur, cols = None, None
            else:
                yield cur, cols, line.rstrip("\n").split("\t")


def load_demozoo(sql_gz: str, idx_paths: list, db: dict) -> tuple:
    pack_keys = set()
    for p in idx_paths:
        for line in open(p, encoding="utf-8", errors="ignore"):
            parts = line.rstrip("\r\n").split("\t")
            if len(parts) >= 4 and parts[3].upper() == "D":
                k = norm_key(parts[0])
                if len(k) >= 2:
                    pack_keys.add(k)

    amiga_plats, nicks, prod_plats, prod_authors = {}, {}, {}, {}
    with gzip.open(sql_gz, "rt", encoding="utf-8", errors="ignore") as gz:
        for tbl, _, row in iter_copy(gz, {"platforms_platform", "demoscene_nick", "productions_production_platforms", "productions_production_author_nicks"}):
            if tbl == "platforms_platform" and "amiga" in row[1].lower():
                amiga_plats[row[0]] = row[1]
            elif tbl == "demoscene_nick":
                nicks[row[0]] = row[2]
            elif tbl == "productions_production_platforms" and row[2] in amiga_plats:
                prod_plats.setdefault(row[1], set()).add(amiga_plats[row[2]])
            elif tbl == "productions_production_author_nicks":
                prod_authors.setdefault(row[1], []).append(row[2])

    dz = {}
    with gzip.open(sql_gz, "rt", encoding="utf-8", errors="ignore") as gz:
        for _, cols, row in iter_copy(gz, {"productions_production"}):
            pid = row[0]
            if pid not in prod_plats:
                continue
            ci = {c: i for i, c in enumerate(cols)}
            if row[ci["supertype"]] != "production":
                continue
            k = norm_key(row[ci["title"]])
            if len(k) < 2 or (pack_keys and k not in pack_keys):
                continue
            rdate = row[ci["release_date_date"]]
            yr = rdate[:4] if re.match(r"^(19\d\d|20[0-2]\d)", rdate) else ""
            plats = prod_plats[pid]
            is_aga = any("AGA" in p for p in plats)
            grps = ", ".join(nicks.get(n, "") for n in prod_authors.get(pid, []) if nicks.get(n))[:80]
            tag = "Demo AGA" if is_aga else "Demo"
            info = ", ".join(x for x in [tag, yr, grps, "/".join(sorted(plats))] if x)[:220]
            prev = dz.get(k)
            if not prev or (yr and not prev[0]) or (is_aga and "AGA" not in prev[1]):
                dz[k] = [yr, tag, grps, info]

    added = updated = 0
    for k, val in dz.items():
        if k not in db:
            db[k] = val
            added += 1
        else:
            prev = db[k]
            ch = False
            if val[0] and not prev[0]:
                prev[0] = val[0]; ch = True
            if val[2] and not prev[2]:
                prev[2] = val[2]; ch = True
            if "AGA" in val[1] and "AGA" not in prev[1]:
                prev[1] = "Demo AGA"; ch = True
            if ch:
                updated += 1
    return added, updated


def main():
    ap = argparse.ArgumentParser(description="Generator HybridOS/metadata.db")
    ap.add_argument("--launchbox", help="Ścieżka do LaunchBox Metadata.zip")
    ap.add_argument("--nfo-dir", help="Katalog z plikami *.nfo (np. Demos/)")
    ap.add_argument("--demozoo", help="Ścieżka do demozoo-export.sql.gz")
    ap.add_argument("--idx", nargs="*", default=[], help="Pliki *.idx do filtrowania Demozoo")
    ap.add_argument("--out", required=True, help="Plik wynikowy metadata.db")
    args = ap.parse_args()

    db = {}
    if args.launchbox:
        print(f"LaunchBox: +{load_launchbox(args.launchbox, db)}")
    if args.nfo_dir:
        print(f"NFO: +{load_nfo_dir(args.nfo_dir, db)}")
    if args.demozoo:
        a, u = load_demozoo(args.demozoo, args.idx, db)
        print(f"Demozoo: +{a}, zaktualizowano {u}")

    with open(args.out, "w", encoding="utf-8") as w:
        for k in sorted(db):
            y, g, p, o = db[k]
            w.write(f"{k}\t{y}\t{g}\t{p}\t{o}\n")

    with_yr = sum(1 for v in db.values() if v[0])
    print(f"OK: {len(db)} wpisów ({with_yr} z rokiem) -> {args.out}")


if __name__ == "__main__":
    main()
