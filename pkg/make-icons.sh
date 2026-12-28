#!/bin/sh
#
# Regenerates every icon from docs/static/digitech-vocal300.png. Needs ImageMagick;
# the results are committed, so building doesn't.
#
#   src/cli/pitchshifter.ico    the icon inside PitchShifter.exe
#   pkg/linux/pitchshifter.png  the icon of the window and the application menu
#
set -eu
cd "$(dirname "$0")/.."

src=docs/static/digitech-vocal300.png
square="-trim +repage -background none -gravity center"

mkdir -p pkg/linux
# shellcheck disable=SC2086 # word splitting is the point
convert "$src" $square -resize 256x256 -extent 256x256 pkg/linux/pitchshifter.png
# shellcheck disable=SC2086
convert "$src" $square -resize 256x256 -extent 256x256 -define icon:auto-resize=256,64,48,32,16 src/cli/pitchshifter.ico
