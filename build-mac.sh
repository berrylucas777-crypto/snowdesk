#!/bin/sh
set -eu
cd "$(dirname "$0")"
app=build/Snowdesk.app/Contents
mkdir -p "$app/MacOS" "$app/Resources"
cp mac/Info.plist "$app/"
cp mac/Snowdesk.icns "$app/Resources/"
clang -Os -arch arm64 -arch x86_64 -mmacosx-version-min=12 -fobjc-arc src/mac.m -framework Cocoa -framework CoreGraphics -o "$app/MacOS/Snowdesk"
codesign --force --sign - build/Snowdesk.app
(cd build && ditto -c -k --keepParent Snowdesk.app Snowdesk-macOS-Universal.zip)
