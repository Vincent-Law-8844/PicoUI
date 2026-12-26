#!/bin/sh
set -eu
cd "$(dirname "$0")"
cmake -S . -B build -G Ninja
cmake --build build --target picoui_sim
if [ "$(uname -s)" = Darwin ]; then
    exec ./build/simulator/PicoUI.app/Contents/MacOS/PicoUI "$@"
fi
exec ./build/simulator/picoui_sim "$@"
