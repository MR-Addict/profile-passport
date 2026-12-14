#!/usr/bin/env bash
# Build only. Never touches a serial device.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -Imain tests/framing.c -o build/test-framing
./build/test-framing
cc -std=c11 -Wall -Wextra -Werror -Imain tests/standby.c -o build/test-standby
./build/test-standby
cc -std=c11 -Wall -Wextra -Werror -Imain tests/reports.c -o build/test-reports
./build/test-reports
c++ -std=c++17 -O2 -Wall -Wextra -I../shared tests/strips.cpp ../shared/badge.cpp -o build/test-strips
c++ -std=c++17 -O2 -Wall -Wextra -DCAEL_LCD_WIRE_ORDER=1 -I../shared tests/strips.cpp ../shared/badge.cpp -o build/test-strips-wire
./build/test-strips --wire | ./build/test-strips-wire --wire
python3 -B -m unittest discover -s tests
if [[ ${1:-} == --host ]]; then exit; fi
idf.py --version | grep -E 'ESP-IDF v?5\.5\.3($|[- ])'
idf.py -D "SDKCONFIG=$PWD/build/sdkconfig" build
idf.py merge-bin -o "$PWD/build/FoloToy-AI-Passport-full.bin"
python3 tools/verify_firmware.py build
python3 tools/archive_firmware.py create build
hash=$(python3 -c 'import hashlib,pathlib;print(hashlib.sha256(pathlib.Path("build/FoloToy-AI-Passport-full.bin").read_bytes()).hexdigest())')
python3 tools/archive_firmware.py verify "build/firmware/$hash"
