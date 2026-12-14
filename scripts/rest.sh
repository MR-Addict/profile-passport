#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p out
c++ -O2 -std=c++17 -Wall -Werror -Wextra shared/badge.cpp tools/art/rest.cpp -o out/rest
out/rest | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 240x320 -r 20 -i - \
  -vf 'format=rgb24,scale=960:1280:flags=neighbor,format=yuv420p' -c:v libx264 -threads 3 -crf 13 -movflags +faststart out/Goodnight.mp4
