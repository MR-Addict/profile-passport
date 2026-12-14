#!/usr/bin/env bash
# Explicit, complete replacement only. Do not compile or touch unrelated devices.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
if [[ $# != 2 || ! $2 =~ ^[a-f0-9]{64}$ ]]; then
    printf 'Usage: %s SERIAL-PORT FULL-IMAGE-SHA256\n' "$0" >&2
    exit 2
fi
port="$1"
bundle="build/firmware/$2"
python3 tools/archive_firmware.py verify "$bundle"
python3 -m esptool --chip esp32c3 --port "$port" -b 460800 write_flash \
  --no-progress 0x0 "$bundle/FoloToy-AI-Passport-full.bin"
