#!/bin/bash
# Use --badge for device media only, without starting a macOS test session.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# -gt 1 || ( $# -eq 1 && $1 != --badge && $1 != --stills ) ]]; then
    echo 'Usage: scripts/gallery.sh [--badge | --stills]' >&2
    exit 2
fi
export CAEL_MEDIA_DIR=docs/media
if [[ ${1-} == --stills ]]; then export CAEL_STILLS_ONLY=1; fi
scripts/reel.sh
scripts/journey.sh
if [[ ${1-} != --stills ]]; then scripts/film.sh; fi
scripts/contact.sh
if [[ $# -eq 0 ]]; then
    mac/test.sh
    cp mac/.build/station.png "$CAEL_MEDIA_DIR/station-home.png"
    cp mac/.build/menu-connection.png "$CAEL_MEDIA_DIR/station-connection.png"
    scripts/rest.sh
fi
