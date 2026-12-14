#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
media=docs/media
mkdir -p "$media" out
scripts/contact.sh
scripts/mechanics.sh
scripts/journey.sh
scripts/refresh.sh
scripts/reel.sh
scripts/film.sh
mac/test.sh
cp out/contact.png "$media/badge-scenes.png"
cp out/mechanics.png "$media/mechanics.png"
cp out/journey.png "$media/journey.png"
cp out/refresh.png "$media/refresh.png"
cp out/cast.png "$media/badge-cast.png"
cp out/panel.png "$media/badge-dashboard.png"
cp out/settings.png "$media/badge-settings.png"
cp mac/.build/station.png "$media/station-home.png"
cp mac/.build/menu-connection.png "$media/station-connection.png"
cp out/First-Light.mp4 out/CAEL.mp4 out/Mechanics.mp4 out/Journey.mp4 out/Refresh.mp4 "$media/"
scripts/rest.sh
