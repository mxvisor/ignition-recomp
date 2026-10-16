#!/usr/bin/env bash
# Run the ORIGINAL Ignition (3dfx, needs Glide) under Wine (the reference for the port).
# Options, environment and the layout of the data: SR-SDK/tools/run_orig_common.sh (--help).
set -euo pipefail
GAME_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$GAME_REPO/SR-SDK/tools/run_orig_common.sh"

ENVP=IGN
DATA_DEFAULT="$GAME_REPO/build/disc"   # make disc: the image with game/portable.cfg patch= over it
CD_DEFAULT="$GAME_REPO/../iso/CD/IGNITION.cue"
WIN_EXE=ign_3dfx.exe
WINE_NAME=ignition-wine

run_orig_wine "$@"
