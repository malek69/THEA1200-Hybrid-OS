#!/bin/sh
# Publikuje na GitHubie: galaz main, wydanie z pliku VERSION (pre-release) i Wiki.
# Uruchom na swoim komputerze: sh tools/publikuj.sh   (potrzebne: gh auth login)
set -eu
cd "$(dirname "$0")/.."
REPO=malek69/THEA1200-Hybrid-OS
V=$(cat VERSION)
ZIP=releases/THEA1200_Hybrid_OS_$V.zip
UPD=releases/THEA1200_Hybrid_OS_${V}_aktualizacja.zip
NOTES=docs/RELEASE-$V.md
command -v gh >/dev/null 2>&1 || { echo "Brak gh. Zainstaluj: sudo pacman -S github-cli, potem: gh auth login"; exit 1; }
gh auth status >/dev/null 2>&1 || { echo "Najpierw: gh auth login"; exit 1; }
[ -f "$ZIP" ] || { echo "Brak $ZIP"; exit 1; }
[ -f "$UPD" ] || { echo "Brak $UPD"; exit 1; }
g() { git -c credential.helper= -c credential.helper='!gh auth git-credential' "$@"; }

echo "== 1/3 kod i dokumentacja (main)"
g push --no-follow-tags origin main

echo "== 2/3 wydanie v$V"
if gh release view "v$V" -R $REPO >/dev/null 2>&1; then
    gh release upload "v$V" "$ZIP" "$UPD" -R $REPO --clobber
else
    gh release create "v$V" "$ZIP" "$UPD" -R $REPO --target main --prerelease \
        --title "THEA1200 Hybrid OS $V" --notes-file "$NOTES"
fi

echo "== 3/3 Wiki"
W=$(mktemp -d)
if g clone -q "https://github.com/$REPO.wiki.git" "$W/w" 2>/dev/null; then
    cp docs/wiki/*.md "$W/w/"
    mkdir -p "$W/w/img" && cp docs/wiki/img/* "$W/w/img/"
    B="https://github.com/$REPO/blob/main"
    sed -i -e "s|](\.\./\.\./|]($B/|g" -e "s|](audyty/|]($B/docs/wiki/audyty/|g" \
        -e 's|](\([A-Za-z0-9_-]*\)\.md)|](\1)|g' "$W/w/"*.md
    git -C "$W/w" add -A
    if git -C "$W/w" diff --cached --quiet; then echo "Wiki bez zmian"
    else git -C "$W/w" commit -qm "Wiki $V" && g -C "$W/w" push -q && echo "Wiki wyslane"; fi
else
    echo "Wiki jeszcze nie istnieje. Wejdz na https://github.com/$REPO/wiki , utworz dowolna pierwsza strone i uruchom skrypt ponownie."
fi
rm -rf "$W"
echo "Gotowe: https://github.com/$REPO/releases/tag/v$V"
