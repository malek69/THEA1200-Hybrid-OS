#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
ZIP_FILE="${ROOT}/releases/Quake_Aura3D_AGA_FSUAE.zip"
if [[ ! -f "$ZIP_FILE" ]]; then
  python3 "${ROOT}/tools/build_quake.py"
fi
rm -rf /tmp/quake_aura3d_run
unzip -q "$ZIP_FILE" -d /tmp/quake_aura3d_run
exec fs-uae \
  --grab_input=1 \
  --amiga_model=A1200 \
  --cpu=68020 \
  --mmu=0 \
  --fast_memory=8192 \
  --chip_memory=2048 \
  --jit_compiler=1 \
  --accuracy=-1 \
  --uae_cpu_speed=max \
  --uae_cpu_cycle_exact=false \
  --uae_cpu_compatible=false \
  --uae_blitter_cycle_exact=false \
  --video_standard=PAL \
  --zoom=full \
  --automatic_aspect_ratio=0 \
  --floppy_drive_0_sounds=0 \
  --hard_drive_0=/tmp/quake_aura3d_run
