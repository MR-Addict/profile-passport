#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .build
xcrun swiftc Sources/Events.swift Helper/main.swift -o .build/test-hook
/usr/bin/python3 Tests/hooks.py
xcrun clang++ -std=c++17 -O2 -DCAEL_PORTRAIT_PREVIEW -c ../shared/badge.cpp -o .build/test-badge.o
xcrun swiftc -D STATION_TESTS -import-objc-header ../shared/badge.h Sources/{Quota,Protocol,Weather,Power,Events,CodexClient,Bluetooth,Device,Station,StationArt,StationMotion,Portrait,Menu,StatusPopover}.swift Tests/DeviceTests.swift Tests/WeatherTests.swift Tests/PowerTests.swift Tests/MenuTests.swift Tests/EventsTests.swift Tests/main.swift .build/test-badge.o -lc++ -o .build/check
.build/check "$@"
