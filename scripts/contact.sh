#!/bin/bash
# Synthetic data only. Turn the upside-down private panel upright for its owner.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=${CAEL_MEDIA_DIR:-out}
mkdir -p "$dest"
scratch=$(mktemp -d "${TMPDIR:-/tmp}/cael-contact.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)
c++ "${flags[@]}" shared/badge.cpp tools/art/shots.cpp -o "$scratch/shots"
for action in peek dual; do "$scratch/shots" 14 79 1 "$action"; done |
    ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 240x320 -i - \
    -vf 'vflip,hflip,format=rgb24,tile=2x1:padding=6' -frames:v 1 "$scratch/badge-dashboard.png"
c++ "${flags[@]}" tools/art/cast.cpp -o "$scratch/cast"
"$scratch/cast" | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 648x548 -i - \
    -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 "$scratch/badge-cast.png"
c++ "${flags[@]}" shared/badge.cpp tools/art/settings.cpp -o "$scratch/settings"
"$scratch/settings" | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 240x320 -i - \
    -vf 'format=rgb24,tile=4x2:margin=6:padding=6:color=0x273845,scale=iw*2:ih*2:flags=neighbor' \
    -frames:v 1 "$scratch/badge-settings.png"
mv "$scratch/badge-dashboard.png" "$scratch/badge-cast.png" "$scratch/badge-settings.png" "$dest/"
