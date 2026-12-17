#!/usr/bin/env bash
# Build only. Never touches a serial device.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
mkdir -p build
idf.py --version | grep -E 'ESP-IDF v?5\.5\.3($|[- ])'
idf.py -D "SDKCONFIG=$PWD/build/sdkconfig" build
idf.py merge-bin -o "$PWD/build/FoloToy-AI-Passport-full.bin"
python3 tools/verify_firmware.py build
python3 tools/archive_firmware.py create build
hash=$(python3 -c 'import hashlib,pathlib;print(hashlib.sha256(pathlib.Path("build/FoloToy-AI-Passport-full.bin").read_bytes()).hexdigest())')
python3 tools/archive_firmware.py verify "build/firmware/$hash"
