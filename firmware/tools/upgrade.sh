#!/usr/bin/env bash
# App-only, with the previous release as an independent identity/layout check.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
if [[ $# != 4 || ! $2 =~ ^[a-f0-9]{64}$ || ! $3 =~ ^[a-f0-9]{64}$ ||
      ( $4 != --check && $4 != --write ) ]]; then
  echo "Usage: $0 SERIAL-PORT CURRENT-FULL-SHA256 NEW-FULL-SHA256 --check|--write" >&2
  exit 2
fi
old="build/firmware/$2"
new="build/firmware/$3"
part=partition_table/partition-table.bin
app=FoloToy-AI-Passport.bin
for release in "$old" "$new"; do
  python3 tools/archive_firmware.py verify "$release"
done
cmp "$old/bootloader/bootloader.bin" "$new/bootloader/bootloader.bin"
cmp "$old/$part" "$new/$part"
python3 - "$new/$part" "$new/$app" <<'PY'
from pathlib import Path
import struct,sys
raw=Path(sys.argv[1]).read_bytes()
apps=[]
for offset in range(0,len(raw),32):
    magic,kind,sub,start,size,label,flags=struct.unpack_from("<HBBII16sI",raw,offset)
    if magic != 0x50aa:break
    if kind == 0:apps.append((sub,start,size,label.rstrip(b'\0'),flags))
if apps!=[(0x10,0x20000,0x3e0000,b'ota_0',0),(0x11,0x400000,0x3e0000,b'ota_1',0)] or not 0<Path(sys.argv[2]).stat().st_size<=0x3e0000:
    sys.exit('Unexpected application partition')
PY
tool=(python3 -m esptool --chip esp32c3 --port "$1" -b 460800)
identity=$("${tool[@]}" flash_id)
echo "$identity" | grep -E '^Chip is ESP32-C3 '
echo "$identity" | grep -E '^Detected flash size: 8MB$'
"${tool[@]}" --after hard_reset verify_flash 0x8000 "$old/$part" 0x20000 "$old/$app"
if [[ $4 == --write ]]; then
  "${tool[@]}" --after hard_reset write_flash --no-progress 0x20000 "$new/$app"
  "${tool[@]}" --after hard_reset verify_flash 0x8000 "$new/$part" 0x20000 "$new/$app"
fi
