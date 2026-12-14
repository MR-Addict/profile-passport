#!/bin/bash
# One verified 20-second take, two contact sheets and a synthesized stereo score.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=${CAEL_MEDIA_DIR:-out}
mkdir -p "$dest"
scratch=$(mktemp -d "${TMPDIR:-/tmp}/cael-reel.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -c tools/art/reel-sound.c -o "$scratch/sound.o"
c++ -std=c++17 -O2 -Wall -Wextra -Werror tools/art/reel.cpp "$scratch/sound.o" -o "$scratch/render"
frames="$scratch/frames.raw"
if [[ ${CAEL_STILLS_ONLY:-0} == 1 ]]; then frames=/dev/null; fi
"$scratch/render" "$scratch/badge-moods.raw" "$scratch/badge-scenes.raw" "$scratch/score.raw" > "$frames"
test "$(wc -c < "$scratch/score.raw")" -eq $((20 * 16000 * 2 * 2))
for sheet in badge-moods badge-scenes; do
    test "$(wc -c < "$scratch/$sheet.raw")" -eq $((1032 * 344 * 2))
    ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 1032x344 -i "$scratch/$sheet.raw" \
        -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 "$scratch/$sheet.png"
done
if [[ ${CAEL_STILLS_ONLY:-0} == 1 ]]; then
    mv "$scratch/badge-moods.png" "$scratch/badge-scenes.png" "$dest/"
    exit
fi
test "$(wc -c < "$scratch/frames.raw")" -eq $((400 * 240 * 320 * 2))
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 240x320 -r 20 -i "$scratch/frames.raw" \
    -f s16le -ar 16000 -ac 2 -i "$scratch/score.raw" \
    -vf 'format=rgb24,scale=960:1280:flags=neighbor:out_color_matrix=bt709,format=yuv420p' \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -threads 4 -crf 13 -preset medium -movflags +faststart -c:a aac -ar 48000 -b:a 160k \
    -metadata title="工牌的一天 · CAEL 4.1" "$scratch/CAEL.mp4"
ffprobe -loglevel error -show_entries stream=codec_name,duration,width,height,nb_frames "$scratch/CAEL.mp4"
mv "$scratch/CAEL.mp4" "$scratch/badge-moods.png" "$scratch/badge-scenes.png" "$dest/"
