#!/bin/bash
# Replay and verify the 3.2 s delivery before encoding either artifact.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p out
scratch=$(mktemp -d "$PWD/out/refresh.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
c++ -std=c++17 -O2 -Wall -Wextra -Werror tools/art/refresh.cpp -o "$scratch/render"
"$scratch/render" > "$scratch/frames.raw"
test "$(wc -c < "$scratch/frames.raw")" -eq $((64 * 640 * 480 * 2))
input=(-f rawvideo -pix_fmt rgb565le -s 640x480 -r 20 -i "$scratch/frames.raw")
ffmpeg -y -loglevel error "${input[@]}" -ss 2.20 -frames:v 1 \
    -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor' "$scratch/refresh.png"
ffmpeg -y -loglevel error "${input[@]}" \
    -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor:out_color_matrix=bt709,format=yuv420p' \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -threads 4 -crf 13 -preset medium -movflags +faststart \
    -metadata title="局部刷新逐帧对照 · CAEL" "$scratch/Refresh.mp4"
ffprobe -loglevel error -show_entries stream=codec_name,duration,width,height,nb_frames "$scratch/Refresh.mp4"
mv "$scratch/Refresh.mp4" out/Refresh.mp4
mv "$scratch/refresh.png" out/refresh.png
