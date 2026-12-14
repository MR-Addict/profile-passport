#!/bin/sh
set -eu
mkdir -p generated/public
em++ engine.cpp -std=c++17 -O3 -flto --no-entry -sFILESYSTEM=0 \
  -sEXPORTED_FUNCTIONS=_studio_init,_studio_sync,_studio_action,_studio_active,_studio_mood,_studio_card,_studio_completed,_studio_throw_age,_studio_portal_stage,_studio_tick,_studio_frame,_studio_coast \
  -o generated/studio.wasm
node posters.mjs
cp ../docs/font-license.txt generated/public/
