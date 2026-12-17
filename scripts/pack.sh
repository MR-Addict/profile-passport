#!/bin/bash
# Bundle only project code and the public artwork. Exclude account data,
# serial logs, private user configuration and toolchain/build intermediates.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p out
stage=$(mktemp -d "$root/out/bundle.XXXXXXXX")
trap 'rm -rf "$stage"' EXIT
title="Cael-Passport"
dest="$stage/$title"
mkdir -p "$dest/out" "$dest/firmware/build"
tar -cf - --exclude '.DS_Store' --exclude '.build' --exclude '__pycache__' --exclude '*.pyc' \
  --exclude '*.log' --exclude '*.jsonl' --exclude '.env' --exclude '.env.*' --exclude 'firmware/sdkconfig.old' \
  --exclude 'firmware/build' --exclude 'firmware/managed_components' --exclude 'firmware/sdkconfig' \
  .clang-format .gitignore README.md shared tools scripts mac tests firmware hardware/enclosure \
  docs/{enclosure.md,development.md,firmware.md,protocol.md,font-license.txt} \
  docs/enclosure/{cael-dock,cael-terminal,preview,assembly}.png docs/enclosure/routing.svg \
  docs/media/{badge-scenes,badge-cast,badge-dashboard,badge-settings,station-home,station-connection,badge-moods,journey}.png \
  docs/media/{First-Light,CAEL,Journey}.mp4 | tar -xf - -C "$dest"
films=(First-Light CAEL Journey)
for film in "${films[@]}"; do test -s "$dest/docs/media/$film.mp4"; done
test "$(find "$dest" -iname '*.mp4' -type f | wc -l)" -eq "${#films[@]}" || { echo 'Unexpected duplicate video'; exit 1; }
python3 "$dest/scripts/check-links.py" --root "$dest"
cp firmware/build/FoloToy-AI-Passport-full.bin "$dest/firmware/build/"
ditto "mac/.build/Cael Station.app" "$dest/out/Cael Station.app"
codesign --verify --deep --strict "$dest/out/Cael Station.app"
(
  cd "$dest"
  find . -type f -not -name SHA256SUMS -print0 | xargs -0 shasum -a 256 > SHA256SUMS
  shasum -a 256 -c SHA256SUMS >/dev/null
)
ditto -c -k --keepParent --norsrc "$dest" "$stage/CAEL.zip"
unzip -tq "$stage/CAEL.zip"
mv "$stage/CAEL.zip" out/CAEL.zip
du -h out/CAEL.zip
