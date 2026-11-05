#!/usr/bin/env bash
# Run the Windows build of the port of Ignition under Wine: the 3dfx program, or with
# --target=win|dos the port of IGN_WIN.EXE or MAINDOS.EXE.
# Options, environment and the layout of the data: SR-SDK/tools/run_common.sh (--help).
set -euo pipefail
GAME_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$GAME_REPO/SR-SDK/tools/run_common.sh"

PROG=ignition
ENVP=IGN
DATA_MARKER=MENUBKG.DAT

run_wine "$@"
