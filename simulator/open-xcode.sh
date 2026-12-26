#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

# Use a full Xcode for this process only. Leave global xcode-select unchanged.
if ! xcrun --find xcodebuild >/dev/null 2>&1; then
    for app in /Applications/Xcode.app /Applications/Xcode*.app "$HOME"/Applications/Xcode*.app; do
        if [ -x "$app/Contents/Developer/usr/bin/xcodebuild" ]; then
            export DEVELOPER_DIR="$app/Contents/Developer"
            break
        fi
    done
fi
if ! xcodebuild -version >/dev/null 2>&1; then
    echo "Full Xcode is required. Command Line Tools alone cannot generate an Xcode project." >&2
    echo "Install and launch Xcode once, or set DEVELOPER_DIR to its Contents/Developer directory." >&2
    echo "To run without Xcode, use ./run.sh --example settings" >&2
    exit 1
fi

if command -v brew >/dev/null 2>&1; then
    export CMAKE_PREFIX_PATH="$(brew --prefix)${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
fi

# Keep generator caches separate while sharing an existing LVGL checkout.
lvgl="$PWD/build/_deps/lvgl-src"
if [ ! -f "$lvgl/CMakeLists.txt" ]; then
    lvgl=""
fi
cmake -S . -B build-xcode -G Xcode -DPICOUI_SIMULATOR=ON \
    -DFETCHCONTENT_SOURCE_DIR_LVGL:PATH="$lvgl"

echo "Choose the picoui_sim scheme and My Mac, then press Command-R to run Settings."
open build-xcode/picoui.xcodeproj
