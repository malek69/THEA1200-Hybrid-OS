#!/usr/bin/env python3
"""Konwertuje oficjalną bazę Amiberry whdload_db.json do formatu whdload_db.xml
zgodnego 1:1 ze stockowym Redquark-Amiberry-Lite 5.8.10 na THEA1200.

Użycie:
  python3 tools/convert_whdload_db.py --out THEA1200/whdboot/game-data/whdload_db.xml
  python3 tools/convert_whdload_db.py --input whdload_db.json --out whdload_db.xml
"""

import argparse
import json
import urllib.request
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape, quoteattr

DEFAULT_URL = "https://db.amiberry.com/whdload_db.json"
UPPER_VALS = {
    "chipset", "primary_control", "port0", "port1",
    "screen_centerh", "screen_centerv", "blitter", "clock", "cpu",
}
KEY_ORDER = [
    "chipset", "cpu", "cpu_24bitaddressing", "cpu_compatible", "cpu_exact",
    "clock", "blitter", "fast_copper", "jit", "ntsc", "z3_ram",
    "primary_control", "port0", "port1",
    "screen_autoheight", "screen_centerh", "screen_centerv",
    "screen_width", "screen_height", "screen_offseth", "screen_offsetv",
    "screen_lores_filtered",
]


def convert(data: dict, out_xml: str) -> int:
    ts = escape(str(data.get("upstream_timestamp") or data.get("generated") or ""))
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', f'<whdbooter timestamp="{ts}">']

    for g in data["games"]:
        fn = quoteattr(str(g.get("filename", "")))
        sha = quoteattr(str(g.get("sha1", "")))
        lines.append(f"\t<game filename={fn} sha1={sha}>")
        lines.append(f"\t\t<name>{escape(str(g.get('name', '')))}</name>")
        lines.append(f"\t\t<subpath>{escape(str(g.get('subpath', '')))}</subpath>")
        lines.append(f"\t\t<variant_uuid>{escape(str(g.get('variant_uuid', '')))}</variant_uuid>")
        lines.append(f"\t\t<slave_count>{int(g.get('slave_count', 1))}</slave_count>")
        lines.append(f"\t\t<slave_default>{escape(str(g.get('slave_default', '')))}</slave_default>")
        slib = "True" if g.get("slave_libraries", False) else "False"
        lines.append(f"\t\t<slave_libraries>{slib}</slave_libraries>")

        for i, sl in enumerate(g.get("slaves") or [], 1):
            dp = str(sl.get("datapath") or "")
            lines.append(f'\t\t<slave number="{i}">')
            lines.append(f"\t\t\t<filename>{escape(str(sl.get('filename', '')))}</filename>")
            lines.append(f"\t\t\t<datapath>{escape(dp)}</datapath>" if dp else "\t\t\t<datapath />")
            lines.append("\t\t\t<custom>\n\t\t\t</custom>")
            lines.append("\t\t</slave>")

        hw = g.get("hardware") or {}
        if hw:
            lines.append("\t\t<hardware>")
            seen = set()
            for k in KEY_ORDER + sorted(hw.keys()):
                if k in seen or k not in hw:
                    continue
                seen.add(k)
                v = hw[k]
                if isinstance(v, bool):
                    vs = "TRUE" if v else "FALSE"
                else:
                    vs = str(v).upper() if k in UPPER_VALS else str(v)
                lines.append(f"\t\t\t{k.upper()}={escape(vs)}")
            lines.append("\t\t</hardware>")

        cc = g.get("custom_controls")
        if isinstance(cc, dict) and cc:
            lines.append("\t\t<custom_controls>")
            for ck, cv in cc.items():
                lines.append(f"\t\t\t{escape(str(ck).upper())}={escape(str(cv))}")
            lines.append("\t\t</custom_controls>")
        elif isinstance(cc, list) and cc:
            lines.append("\t\t<custom_controls>")
            for item in cc:
                lines.append(f"\t\t\t{escape(str(item))}")
            lines.append("\t\t</custom_controls>")

        lines.append("\t</game>")

    lines.append("</whdbooter>")
    with open(out_xml, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    root = ET.parse(out_xml).getroot()
    return len(root.findall("game"))


def main():
    ap = argparse.ArgumentParser(description="Konwersja whdload_db.json -> whdload_db.xml (THEA1200)")
    ap.add_argument("--input", help="Lokalny plik whdload_db.json (domyślnie pobiera z sieci)")
    ap.add_argument("--url", default=DEFAULT_URL, help="URL źródłowy JSON")
    ap.add_argument("--out", required=True, help="Plik wynikowy whdload_db.xml")
    args = ap.parse_args()

    if args.input:
        with open(args.input, encoding="utf-8") as f:
            data = json.load(f)
    else:
        req = urllib.request.Request(args.url, headers={"User-Agent": "THEA1200-HybridOS/3"})
        with urllib.request.urlopen(req, timeout=30) as r:
            data = json.loads(r.read().decode("utf-8"))

    count = convert(data, args.out)
    print(f"OK: zapisano {count} gier do {args.out}")


if __name__ == "__main__":
    main()
