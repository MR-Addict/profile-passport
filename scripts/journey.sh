#!/bin/bash
# The card unlock and a complete hidden trip, with device audio only.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=${CAEL_MEDIA_DIR:-out}
mkdir -p "$dest"
scratch=$(mktemp -d "${TMPDIR:-/tmp}/cael-journey.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -c tools/art/journey-sound.c -o "$scratch/sound.o"
c++ -std=c++17 -O2 -Wall -Wextra -Werror tools/art/journey.cpp "$scratch/sound.o" -o "$scratch/render"
frames="$scratch/frames.raw"
if [[ ${CAEL_STILLS_ONLY:-0} == 1 ]]; then frames=/dev/null; fi
"$scratch/render" "$scratch/board.raw" "$scratch/cues.raw" > "$frames"
test "$(wc -c < "$scratch/cues.raw")" -eq $((13 * 16000 * 2))
test "$(wc -c < "$scratch/board.raw")" -eq $((1032 * 344 * 2))
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 1032x344 -i "$scratch/board.raw" \
    -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 "$scratch/journey.png"
if [[ ${CAEL_STILLS_ONLY:-0} == 1 ]]; then
    mv "$scratch/journey.png" "$dest/"
    exit
fi
test "$(wc -c < "$scratch/frames.raw")" -eq $((260 * 240 * 320 * 2))
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 240x320 -r 20 -i "$scratch/frames.raw" \
    -f s16le -ar 16000 -ac 1 -i "$scratch/cues.raw" \
    -vf 'format=rgb24,scale=960:1280:flags=neighbor:out_color_matrix=bt709,format=yuv420p' \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -threads 4 -crf 13 -preset medium -movflags +faststart -c:a aac -ar 48000 -b:a 96k \
    -metadata title="名片里的旅行 · CAEL 4.0" "$scratch/Journey.mp4"
ffprobe -loglevel error -show_entries stream=codec_name,duration,width,height,nb_frames "$scratch/Journey.mp4"
mv "$scratch/Journey.mp4" "$scratch/journey.png" "$dest/"
