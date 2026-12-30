#!/bin/sh
# ============================================================================
# build_all.sh - Główny skrypt budujący THEA1200 Hybrid OS (bez Pandory)
# ============================================================================
# 1. Waliduje składnię skryptów POSIX sh
# 2. Kompiluje graficzny launcher SDL2 1280x720 (host + aarch64 jeśli dostępny)
# 3. Przygotowuje staging i pakuje releases/thea1200_os.sqxz (jeśli jest mksquashfs)
# 4. Opcjonalnie aktualizuje USB AGS/HybridOS/

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)

echo "=== [1/4] Walidacja skryptów POSIX sh ==="
sh -n \
    "$REPO_ROOT/hybrid_os/launcher/autostart.sh" \
    "$REPO_ROOT/hybrid_os/launcher/run_fb_launcher.sh" \
    "$REPO_ROOT/hybrid_os/launcher/hybrid_launcher.sh" \
    "$REPO_ROOT/hybrid_os/launcher/build_launcher_hdf.sh" \
    "$REPO_ROOT/hybrid_os/tools/linux_tools.sh" \
    "$REPO_ROOT/hybrid_os/scripts/cpu_profile.sh" \
    "$REPO_ROOT/hybrid_os/scripts/cpu_bench_turbo.sh" \
    "$REPO_ROOT/hybrid_os/scripts/turbo_boot.sh" \
    "$REPO_ROOT/hybrid_os/scripts/run_all_tests.sh" \
    "$REPO_ROOT/hybrid_os/squashfs/init_hybrid.sh" \
    "$REPO_ROOT/hybrid_os/squashfs/build_os_sqxz.sh"
echo "OK"

echo "=== [2/4] Kompilacja graficznego launchera SDL2 (1280x720) ==="
make -C "$REPO_ROOT/hybrid_os/launcher/gui" ARCH=host
if command -v aarch64-linux-gnu-gcc >/dev/null 2>&1; then
    make -C "$REPO_ROOT/hybrid_os/launcher/gui" fb_aarch64
    if ! make -C "$REPO_ROOT/hybrid_os/launcher/gui" ARCH=aarch64; then
        echo "INFO: cross-kompilacja SDL2 wymaga sysroota aarch64 z libSDL2 — używam natywnego thea_fb_launcher_aarch64."
    fi
else
    echo "INFO: brak aarch64-linux-gnu-gcc — pomijam cross-kompilację THEA1200."
fi

echo "=== [3/4] Budowa stagingu / obrazu thea1200_os.sqxz ==="
sh "$REPO_ROOT/hybrid_os/squashfs/build_os_sqxz.sh"

echo "=== [4/4] Synchronizacja na USB AGS (jeśli podpięte) ==="
USB_DST="/run/media/malek69/AGS/HybridOS"
if [ -d "$USB_DST" ]; then
    cp -f \
        "$REPO_ROOT/hybrid_os/launcher/autostart.sh" \
        "$REPO_ROOT/hybrid_os/launcher/run_fb_launcher.sh" \
        "$REPO_ROOT/hybrid_os/launcher/hybrid_launcher.sh" \
        "$REPO_ROOT/hybrid_os/launcher/hybrid_launcher.py" \
        "$REPO_ROOT/hybrid_os/tools/linux_tools.sh" \
        "$REPO_ROOT/hybrid_os/scripts/cpu_profile.sh" \
        "$REPO_ROOT/hybrid_os/scripts/cpu_bench_turbo.sh" \
        "$REPO_ROOT/hybrid_os/scripts/turbo_boot.sh" \
        "$REPO_ROOT/hybrid_os/scripts/run_all_tests.sh" \
        "$REPO_ROOT/hybrid_os/squashfs/init_hybrid.sh" \
        "$REPO_ROOT/hybrid_os/squashfs/runtime.conf" \
        "$USB_DST/"
    if [ -f "$REPO_ROOT/hybrid_os/launcher/gui/thea_fb_launcher_aarch64" ]; then
        cp -f "$REPO_ROOT/hybrid_os/launcher/gui/thea_fb_launcher_aarch64" "$USB_DST/"
    fi
    if [ -f "$REPO_ROOT/releases/thea1200_os.sqxz" ]; then
        cp -f "$REPO_ROOT/releases/thea1200_os.sqxz" "$USB_DST/"
    fi
    sync
    echo "Zaktualizowano: $USB_DST"
else
    echo "INFO: USB AGS nie jest podpięte — pominięto kopiowanie."
fi

echo "=== GOTOWE ==="
