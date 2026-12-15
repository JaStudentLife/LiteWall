#!/bin/sh
set -eu
cd "$(dirname "$0")"
app=build/LiteWall.app
mkdir -p "$app/Contents/MacOS"
plutil -lint macOS/Info.plist
cp macOS/Info.plist "$app/Contents/"
xcrun swiftc -O -target "$(uname -m)-apple-macos13.0" -module-cache-path build/cache macOS/main.swift -o "$app/Contents/MacOS/LiteWall"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
echo "Built $app"
