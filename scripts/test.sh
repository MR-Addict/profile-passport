#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p out
./scripts/check-links.py
python3 tests/links.py
c++ -std=c++17 -Werror -Wall -Wextra -fsyntax-only tools/art/{cast,film,journey,mechanics,refresh,reel,rest,shots}.cpp
cc -std=c11 -Werror -Wall -Wextra -fsyntax-only tools/art/{journey,mechanics}-sound.c
for t in state power machinery endurance; do
    c++ -std=c++17 -O2 -Werror -Wall -Wextra -Wpedantic "tests/$t.cpp" -o "out/$t"
    "out/$t"
done
firmware/tools/build.sh --host
mac/test.sh "$@"
