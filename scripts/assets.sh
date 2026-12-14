#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p out
python3 scripts/font.py
c++ -std=c++17 -O2 scripts/bake.cpp -o out/bake
out/bake > out/coast.inc
mv out/coast.inc shared/coast.inc
c++ -std=c++17 -O2 scripts/portal.cpp -o out/portal
out/portal > out/portal.inc
mv out/portal.inc shared/portal.inc
