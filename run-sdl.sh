#!/usr/bin/env bash
# Run the native port of Ignition (Windows) (Linux).
# Options, environment and the layout of the data: SR-SDK/tools/run_common.sh (--help).
set -euo pipefail
GAME_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$GAME_REPO/SR-SDK/tools/run_common.sh"

PROG=ignition
ENVP=IGN
DATA_DEFAULT="$GAME_REPO/../iso/iso_unpacked"
DATA_MARKER=MENUBKG.DAT
CD_DEFAULT="$GAME_REPO/../iso/CD/IGNITION.cue"

run_native "$@"
