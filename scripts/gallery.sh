#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p docs/media out
scripts/contact.sh
cp out/contact.png docs/frames.png
cp out/cast.png docs/cast.png
cp out/panel.png docs/instruments.png
cp out/settings.png docs/settings.png
scripts/reel.sh
scripts/film.sh
cp out/First-Light.mp4 out/CAEL.mp4 docs/media/
mac/test.sh
cp mac/.build/station.png docs/station.png
scripts/rest.sh
