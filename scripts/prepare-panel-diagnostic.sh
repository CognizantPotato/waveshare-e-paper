#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
# Supply an existing output directory. Refuse to overwrite an earlier sketch.
out=${1:?Pass an absolute output directory}/PanelDiagnostic
mkdir "$out"
cp -R diagnostics/PanelDiagnostic/. "$out/"
cp -R HttpImageRetrieverRunner/src/{Config,e-Paper} "$out/src/"
cp Arduino_R4/src/Examples/EPD_7in3e_test.cpp "$out/src/Examples/"
mkdir "$out/src/Fonts"
cp Arduino_R4/src/Fonts/{font12.cpp,font16.cpp,font12CN.cpp,font24CN.cpp,fonts.h} "$out/src/Fonts/"
cp -R Arduino_R4/src/GUI "$out/src/"
echo "$out"
