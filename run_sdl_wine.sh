#!/usr/bin/env bash
# Run the Windows build of the port of Ignition (3dfx) under Wine.
# Options, environment and the layout of the data: SR-SDK/tools/run_common.sh (--help).
set -euo pipefail
GAME_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$GAME_REPO/SR-SDK/tools/run_common.sh"

PROG=ignition
ENVP=IGN
DATA_DEFAULT="$GAME_REPO/build/disc"   # make disc: the image with game/portable.cfg patch= over it
DATA_MARKER=MENUBKG.DAT
CD_DEFAULT="$GAME_REPO/../iso/CD/IGNITION.cue"
WINE_NAME=ignition-wine

run_wine "$@"
