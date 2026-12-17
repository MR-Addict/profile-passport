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
  .clang-format .gitignore font-license.txt shared tools scripts mac firmware hardware/enclosure \
  | tar -xf - -C "$dest"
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
