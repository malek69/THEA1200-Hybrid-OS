#!/bin/sh
# ============================================================================
# load_mt7601u.sh - Bezpieczne ładowanie sterownika Wi-Fi MT7601U (148f:7601)
# ============================================================================
# 100% TimeMachine: ładuje moduł wyłącznie w RAM (insmod), zero zmian na eMMC.
# Przed załadowaniem sprawdza zgodność wersji jądra (3.10.65, aarch64).

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
KO="$SCRIPT_DIR/mt7601u.ko"

if [ ! -f "$KO" ]; then
    echo "BLAD: brak pliku $KO" >&2
    exit 1
fi

KVER="$(uname -r 2>/dev/null || echo '?')"
ARCH="$(uname -m 2>/dev/null || echo '?')"
if [ "$KVER" != "3.10.65" ] || [ "$ARCH" != "aarch64" ]; then
    echo "BLAD: niezgodne jądro ($KVER / $ARCH) — oczekiwano 3.10.65 / aarch64" >&2
    exit 1
fi

# Zależności (na THEA1200 zwykle są już załadowane)
for dep in average cfg80211 mac80211; do
    if [ -f "/lib/modules/$dep.ko" ] && ! grep -q "^$dep " /proc/modules 2>/dev/null; then
        insmod "/lib/modules/$dep.ko" 2>/dev/null || true
    fi
done

if grep -q '^mt7601u ' /proc/modules 2>/dev/null; then
    echo "[OK] mt7601u już załadowany."
else
    insmod "$KO" || { echo "BLAD: insmod $KO nie powiódł się" >&2; dmesg | tail -n 15; exit 1; }
    echo "[OK] Załadowano mt7601u.ko (firmware wbudowany)."
fi

echo "--- Interfejsy sieciowe ---"
ip link show 2>/dev/null || ifconfig -a 2>/dev/null || true
echo "--- Ostatnie wpisy dmesg ---"
dmesg 2>/dev/null | grep -iE 'mt7601|wlan|mac80211' | tail -n 10 || true
