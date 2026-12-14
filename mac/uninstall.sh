#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="$HOME/Applications/Cael Station.app"
label=local.cael.station
agent="$HOME/Library/LaunchAgents/$label.plist"
support="$HOME/Library/Application Support/Cael Station"
if [[ -e "$app" ]]; then
    [[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$app/Contents/Info.plist")" == "$label" ]] || { echo "Unexpected app at $app"; exit 1; }
fi
if [[ -e "$agent" ]]; then
    [[ "$(/usr/libexec/PlistBuddy -c 'Print :Label' "$agent")" == "$label" ]] || { echo "Unexpected LaunchAgent at $agent"; exit 1; }
fi
/usr/bin/python3 hook-config.py remove
/bin/launchctl bootout "gui/$(id -u)/$label" 2>/dev/null || true
rm -f "$agent"
if [[ "${1:-}" != "--from-app" ]]; then
    /usr/bin/pkill -TERM -f "^$app/Contents/MacOS/CaelStation$" 2>/dev/null || true
fi
/usr/bin/defaults delete "$label" 2>/dev/null || true
rm -f "$support/hooks-owner.json" "$support/events-v1.json"
if [[ -d "$support/Inbox" ]]; then
    /usr/bin/find "$support/Inbox" -type f -name '*.json' -delete
    rmdir "$support/Inbox" 2>/dev/null || true
fi
rmdir "$support" 2>/dev/null || true
rm -rf "$app"
echo "Cael Station removed."
