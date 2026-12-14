#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
build="$PWD/.build"
app="$build/Cael Station.app"
contents="$app/Contents"
mkdir -p "$contents"/{MacOS,Helpers,Resources} "$build/Station.iconset"
cp Info.plist "$contents/"
cp hook-config.py uninstall.sh "$contents/Resources/"
xcrun swift icon.swift "$build/Station.iconset"
/usr/bin/iconutil -c icns "$build/Station.iconset" -o "$contents/Resources/Station.icns"
export MACOSX_DEPLOYMENT_TARGET=14.0
target="$(uname -m)-apple-macos14.0"
xcrun swiftc -target "$target" -O Sources/Events.swift Helper/main.swift -o "$contents/Helpers/cael-codex-hook"
xcrun swiftc -target "$target" -O Sources/*.swift -o "$contents/MacOS/CaelStation"
/usr/bin/codesign --force --sign - --identifier local.cael.station.hook "$contents/Helpers/cael-codex-hook"
/usr/bin/codesign --force --sign - "$app"
/usr/bin/codesign --verify --deep --strict "$app"
printf 'Built %s\n' "$app"
