#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Build/DisplayFollow Build/probe
Scripts/build-driver.sh
ditto Driver/Build/MacDisplayVolumeAudio.driver Build/DisplayFollow/MacDisplayVolumeAudio.driver
cp Prototype/inspect.swift Build/probe/main.swift
swiftc -module-cache-path Build/modules Sources/DisplayVolumeCore/*.swift Build/probe/main.swift -o Build/DisplayFollow/inspect
clang++ -std=c++20 -framework CoreAudio -framework CoreFoundation Prototype/test.cpp -o Build/test-follow
Build/test-follow
cp Prototype/driver.sh Prototype/*.command Build/DisplayFollow/
