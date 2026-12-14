#!/bin/bash
# Regenerate the 20-second device capture and four-panel still together.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p out
scratch=$(mktemp -d "$PWD/out/mechanics.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -c tools/art/mechanics-sound.c -o "$scratch/sound.o"
c++ -std=c++17 -O2 -Wall -Wextra -Werror shared/badge.cpp tools/art/mechanics.cpp "$scratch/sound.o" -o "$scratch/render"
"$scratch/render" "$scratch/plate.raw" "$scratch/score.raw" > "$scratch/frames.raw"
test "$(wc -c < "$scratch/frames.raw")" -eq $((400 * 240 * 320 * 2))
test "$(wc -c < "$scratch/score.raw")" -eq $((20 * 16000 * 2 * 2))
test "$(wc -c < "$scratch/plate.raw")" -eq $((1032 * 344 * 2))
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 1032x344 -i "$scratch/plate.raw" \
    -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 "$scratch/mechanics.png"
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 240x320 -r 20 -i "$scratch/frames.raw" \
    -f s16le -ar 16000 -ac 2 -i "$scratch/score.raw" \
    -vf 'format=rgb24,scale=960:1280:flags=neighbor:out_color_matrix=bt709,format=yuv420p' \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -threads 4 -crf 13 -preset medium -movflags +faststart -c:a aac -ar 48000 -b:a 160k \
    -metadata title="机械折叠工坊 · CAEL 3.0" "$scratch/Mechanics.mp4"
ffprobe -loglevel error -show_entries stream=codec_name,duration,width,height,nb_frames "$scratch/Mechanics.mp4"
mv "$scratch/Mechanics.mp4" out/Mechanics.mp4
mv "$scratch/mechanics.png" out/mechanics.png
