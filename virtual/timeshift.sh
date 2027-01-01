#!/bin/sh
# Punkt przywracania: zapisuje stan (także niezacommitowane i nowe pliki) jako tag ts/...
# Nie rusza indeksu, gałęzi ani plików - bezpieczne, gdy ktoś inny pracuje równolegle.
#   sh virtual/timeshift.sh [opis]      - utwórz
#   sh virtual/timeshift.sh --list      - pokaż
# Przywrócenie jednego pliku:  git restore --source=<tag> -- <ścieżka>
set -eu
cd "$(git rev-parse --show-toplevel)"
[ "${1:-}" = "--list" ] && exec git tag -l 'ts/*' -n1
name="ts/$(date +%Y%m%d-%H%M%S)"
idx="$(mktemp)"; rm -f "$idx"
trap 'rm -f "$idx"' EXIT
GIT_INDEX_FILE="$idx" git read-tree HEAD
GIT_INDEX_FILE="$idx" git add -A
tree="$(GIT_INDEX_FILE="$idx" git write-tree)"
commit="$(git commit-tree "$tree" -p HEAD -m "timeshift: ${1:-punkt przywracania}")"
git tag -a "$name" -m "${1:-punkt przywracania}" "$commit"
echo "$name"
