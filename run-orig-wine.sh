#!/usr/bin/env bash
# Run the ORIGINAL Ignition (Windows) under Wine (the reference for the port).
# Options, environment and the layout of the data: SR-SDK/tools/run_orig_common.sh (--help).
set -euo pipefail
GAME_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$GAME_REPO/SR-SDK/tools/run_orig_common.sh"

ENVP=IGN
DATA_DEFAULT="$GAME_REPO/../iso/iso_unpacked"
CD_DEFAULT="$GAME_REPO/../iso/iso_unpacked"      # D: = the unpacked disc
WIN_EXE=IGN_WIN.EXE
WINE_NAME=ignition-wine

run_orig_wine "$@"
