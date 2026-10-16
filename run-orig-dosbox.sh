#!/usr/bin/env bash
# Run the ORIGINAL Ignition (DOS) under DOSBox (the reference for the port).
# Options, environment and the layout of the data: SR-SDK/tools/run_orig_common.sh (--help).
set -euo pipefail
GAME_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$GAME_REPO/SR-SDK/tools/run_orig_common.sh"

ENVP=IGN
DATA_DEFAULT="$GAME_REPO/../iso/iso_unpacked"
CD_DEFAULT="$GAME_REPO/../iso/CD/IGNITION.cue"
DOS_CMD=IGN_DOS.BAT
DOS_CONF="machine = svga_s3
memsize = 64"

run_orig_dosbox "$@"
