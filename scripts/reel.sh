#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p out
c++ -std=c++17 -O2 -Wall -Wextra -Werror shared/badge.cpp tools/art/reel.cpp -o out/reel
out/reel | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 240x320 -r 20 -i - -vf 'format=rgb24,scale=960:1280:flags=neighbor,format=yuv420p' -c:v libx264 -preset medium -crf 13 -movflags +faststart out/CAEL.mp4
