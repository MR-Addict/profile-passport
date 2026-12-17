#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# -gt 1 || ( $# -eq 1 && $1 != --stills ) ]]; then
    echo 'Usage: scripts/gallery.sh [--stills]' >&2
    exit 2
fi
export CAEL_MEDIA_DIR=out/media
if [[ ${1-} == --stills ]]; then export CAEL_STILLS_ONLY=1; fi
scripts/reel.sh
scripts/journey.sh
if [[ ${1-} != --stills ]]; then
    scripts/film.sh
    scripts/contact.sh
fi
