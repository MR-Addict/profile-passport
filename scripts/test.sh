#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p out
./scripts/check-links.py
python3 tests/links.py
c++ -std=c++17 -Werror -Wall -Wextra -fsyntax-only tools/art/film.cpp tools/art/reel.cpp tools/art/rest.cpp
for t in state power endurance; do
    c++ -std=c++17 -O2 -Werror -Wall -Wextra -Wpedantic "tests/$t.cpp" -o "out/$t"
    "out/$t"
done
firmware/tools/build.sh --host
mac/test.sh "$@"
