#!/bin/bash
# A scored 20 s portrait film from original pixel and sound programs.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=${CAEL_MEDIA_DIR:-out}
mkdir -p "$dest"
scratch=$(mktemp -d "${TMPDIR:-/tmp}/cael-film.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
c++ -std=c++17 -O2 -Wall -Wextra -Werror tools/art/film.cpp -o "$scratch/render"
c++ -std=c++17 -O2 -Wall -Wextra -Werror tools/art/score.cpp -o "$scratch/synth"
"$scratch/synth" > "$scratch/score.raw"
test "$(wc -c < "$scratch/score.raw")" -eq 3840000
"$scratch/render" | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb565le -s 240x428 -r 30 -i - \
    -f s16le -ar 48000 -ac 2 -i "$scratch/score.raw" \
    -vf 'format=rgb24,scale=1440:2568:flags=neighbor,crop=1440:2560:0:4,scale=1080:1920:flags=area:out_color_matrix=bt709,format=yuv420p' \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -threads 4 -crf 14 -preset medium -movflags +faststart -c:a aac -b:a 192k \
    -metadata title="一纸初光 · CAEL 4.0" -metadata artist="CAEL" "$scratch/First-Light.mp4"
ffprobe -loglevel error -show_entries stream=codec_name,duration,width,height,nb_frames "$scratch/First-Light.mp4"
mv "$scratch/First-Light.mp4" "$dest/"
