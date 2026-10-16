#!/bin/sh
# Ignition portable launcher

cd "`dirname "$0"`"

export LD_LIBRARY_PATH="`pwd`"

exec ./ignition "$@"
