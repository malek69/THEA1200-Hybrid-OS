#!/bin/sh
# Aktualizacja Hybrid OS na pendrivie. Podmienia program; zapisow, ustawien, okladek, indeksu i baz nie rusza.
#   sh tools/aktualizuj.sh [katalog_pendrive] [paczka.zip]
#   BAZY=1 sh tools/aktualizuj.sh   # dodatkowo podmienia bazy gier na te z paczki
set -eu
R=$(cd "$(dirname "$0")/.." && pwd)
P=${1:-/run/media/$USER/HYBRIDOS64}
Z=${2:-$(ls -t "$R"/releases/THEA1200_Hybrid_OS_*.zip 2>/dev/null | head -n 1)}
[ -d "$P/HybridOS" ] || { echo "To nie jest pendrive z Hybrid OS: $P"; exit 1; }
[ -f "$Z" ] || { echo "Brak paczki ZIP (releases/THEA1200_Hybrid_OS_*.zip)"; exit 1; }

T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
python3 -I -c 'import sys,zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$Z" "$T"

# 1. Kopia danych uzytkownika i baz na pendrivie
B="$P/HybridOS/backup/$(date +%Y%m%d-%H%M%S)"; mkdir -p "$B"
for f in saves game_profiles.tsv format_defaults.tsv favourites.txt filters.cfg emu_mode.txt setup_done.txt \
         metadata.db.gz whdload_db.xml.gz; do
    [ ! -e "$P/HybridOS/$f" ] || cp -r "$P/HybridOS/$f" "$B/"
done
echo "Kopia zapisow i ustawien: $B"

# 2. Podmiana plikow programu (najpierw .new, potem zmiana nazwy - przerwane kopiowanie nie psuje starego)
(cd "$T" && find . -type f) | sed 's|^\./||' | while IFS= read -r f; do
    case "$f" in
        HybridOS/saves/*|HybridOS/*.tsv|HybridOS/favourites.txt|HybridOS/filters.cfg) continue ;;
        HybridOS/metadata.db.gz|HybridOS/whdload_db.xml.gz)
            if [ -f "$P/$f" ] && [ "${BAZY:-0}" != 1 ]; then echo "baza bez zmian: $f"; continue; fi ;;
    esac
    cmp -s "$T/$f" "$P/$f" 2>/dev/null && continue
    mkdir -p "$(dirname "$P/$f")"
    cp "$T/$f" "$P/$f.new" && mv -f "$P/$f.new" "$P/$f"
    echo "nowy: $f"
done
sync
echo "Gotowe. Mozna bezpiecznie wyjac pendrive."
