#!/bin/sh
# ============================================================================
# make_pfs3_indexer.sh - Generator jednorazowego indeksera paczek PFS3/FFS
# ============================================================================
# Tworzy plik Startup-Sequence AmigaDOS, który po uruchomieniu na THEA1200
# (lub w WinUAE/Amiberry na PC) z podpiętymi dyskami paczki (tylko do odczytu)
# skanuje wszystkie pliki *.slave i zapisuje płaski indeks do:
#   USB0:HybridOS/index/<nazwa_paczki>.idx
#
# Format wyjściowy .idx (rozdzielany tabulatorem):
#   <nazwa>\t<ścieżka_slave>\t<ścieżka_cfg_paczki>\t<kategoria G/D/P>\t<stem>
#
# Użycie:
#   ./make_pfs3_indexer.sh AMiNIMiga "AMiNIMiga/AMiNIMiga-v212FH(TheA1200).cfg" DH4: DH5: DH6: DH7:
#   ./make_pfs3_indexer.sh AGS       "AGS/Amiga Game Selector.cfg"             DH2: DH3:

set -eu

PACK="${1:-}"
PACK_CFG="${2:-}"
shift 2 || true

if [ -z "$PACK" ] || [ -z "$PACK_CFG" ] || [ "$#" -eq 0 ]; then
    echo "Użycie: $0 <nazwa_paczki> <ścieżka_cfg> <DHx:> [DHy: ...]"
    exit 1
fi

OUT_DIR="hybrid_os/tools/index_scripts/$PACK"
mkdir -p "$OUT_DIR"
SCRIPT="$OUT_DIR/Scan_${PACK}.amiga"

cat > "$SCRIPT" <<EOF
; Automatyczny indekser paczki $PACK dla THEA1200 Hybrid OS v2
; Uruchom raz pod AmigaOS z podpiętymi dyskami paczki ($*).
FailAt 21
Echo "Indeksowanie paczki $PACK..."
MakeDir USB0:HybridOS >NIL:
MakeDir USB0:HybridOS/index >NIL:
Echo "# HybridOS v2 index: $PACK" >"USB0:HybridOS/index/$PACK.idx"
EOF

for drv in "$@"; do
    cat >> "$SCRIPT" <<EOF
Echo "Skanowanie $drv ..."
List "$drv" ALL FILES PAT="#?.slave" LFORMAT="%m%t%f%n%t$PACK_CFG%tG%t%m" >>"USB0:HybridOS/index/$PACK.idx"
EOF
done

cat >> "$SCRIPT" <<EOF
Echo "GOTOWE! Zapisano USB0:HybridOS/index/$PACK.idx"
EOF

echo "[OK] Wygenerowano: $SCRIPT"
