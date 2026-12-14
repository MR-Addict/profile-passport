#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
umask 077
app="$HOME/Applications/Cael Station.app"
label=local.cael.station
agent="$HOME/Library/LaunchAgents/$label.plist"
domain="gui/$(id -u)"
if [[ -e "$app" ]]; then
    [[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$app/Contents/Info.plist")" == "$label" ]] || { echo "Unexpected app at $app"; exit 1; }
fi
if [[ -e "$agent" ]]; then
    [[ "$(/usr/libexec/PlistBuddy -c 'Print :Label' "$agent")" == "$label" ]] || { echo "Unexpected LaunchAgent at $agent"; exit 1; }
fi
/usr/bin/python3 hook-config.py check
./build.sh
mkdir -p "$HOME/Applications" "$HOME/Library/LaunchAgents"
stage="$(mktemp -d "$HOME/Applications/.cael-XXXXXX")"
trap 'if [[ ! -e "$app" && -d "$stage/old.app" ]]; then mv "$stage/old.app" "$app"; fi; rm -rf "$stage"' EXIT
/usr/bin/ditto ".build/Cael Station.app" "$stage/new.app"
/usr/bin/codesign --verify --deep --strict "$stage/new.app"
if [[ -e "$app" ]]; then
    /usr/bin/pkill -TERM -f "^$app/Contents/MacOS/CaelStation$" 2>/dev/null || true
    mv "$app" "$stage/old.app"
fi
mv "$stage/new.app" "$app"
/usr/bin/python3 hook-config.py install
/usr/bin/python3 - "$agent" "$label" "$app" <<'PY'
import sys, plistlib
with open(sys.argv[1], "wb") as stream:
    plistlib.dump(dict(Label=sys.argv[2], ProgramArguments=["/usr/bin/open", "-g", sys.argv[3]], RunAtLoad=True), stream)
PY
/bin/launchctl bootout "$domain/$label" 2>/dev/null || true
/bin/launchctl bootstrap "$domain" "$agent"
echo "Installed $app. Review the three hooks in Codex settings, then pair from the menu bar."
