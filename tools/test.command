#!/bin/zsh
set -eu
cd "${0:A:h}/.."
mkdir -p workspace/tests
for src in base/tests/*.cpp; do
  out="workspace/tests/${src:t:r}"
  c++ -std=c++20 -Itools/dreamcomp/engine/render/include -Itools/dreamcomp/engine/runtime/include "$src" -o "$out"
  "$out"
done
python3 launcher/tests/fixture.py
swiftc -swift-version 5 -module-cache-path "$PWD/workspace/launcher/swift-cache" launcher/{Storage,Input,MonthlyDLC}.swift launcher/tests/main.swift -o workspace/tests/launcher
workspace/tests/launcher
