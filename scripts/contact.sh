#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p out
c++ -std=c++17 -O2 -Wall -Wextra -Werror shared/badge.cpp tools/art/shots.cpp -o out/shots
{ out/shots 6 12 0; out/shots 14 66 1; out/shots 17 100 1; out/shots 22 52 2; out/shots 17 35 1 off; out/shots 15 46 1 wave 780; out/shots 14 74 1 zoom 1060; out/shots 6 30 0 coffee; } |
ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 240x320 -i - -vf 'format=rgb24,tile=4x2:margin=6:padding=6:color=0x273845,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 out/contact.png
{ for a in peek dual;do out/shots 14 79 1 $a;done; } |
ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 240x320 -i - -vf 'vflip,hflip,format=rgb24,tile=2x1:padding=6' -frames:v 1 out/panel.png
c++ -std=c++17 -O2 -Wall -Wextra -Werror tools/art/cast.cpp -o out/cast
out/cast | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 648x548 -i - -vf 'format=rgb24,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 out/cast.png
c++ -std=c++17 -O2 -Wall -Wextra -Werror shared/badge.cpp tools/art/settings.cpp -o out/settings
out/settings | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 240x320 -i - -vf 'format=rgb24,tile=4x2:margin=6:padding=6:color=0x273845,scale=iw*2:ih*2:flags=neighbor' -frames:v 1 out/settings.png
