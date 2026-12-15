#!/bin/zsh
set -eu
cd "${0:A:h}/.."
src="${1:-$PWD/Floigan Bros.app}/Contents"
test -x "$src/Resources/runtime/floigan-bros-recomp" || { echo "Build the native macOS app first."; exit 1; }
out="${FLOIGAN_MAC_OUT:-$PWD/workspace/desktop-mac}"
mkdir -p "$out"
python3 -m PyInstaller --windowed --onedir --hidden-import pkgutil --name "Floigan Bros" --icon "$src/Resources/Launcher.icns" \
  --osx-bundle-identifier com.ch1ppyone.floigan.desktop --distpath "$out" --workpath "$out/build" \
  --specpath "$out" launcher/desktop/launcher.py
app="$out/Floigan Bros.app"
ditto "$src/Resources" "$app/Contents/Resources"
ditto "$src/Frameworks" "$app/Contents/Frameworks"
plutil -replace CFBundleShortVersionString -string 1.1.0 "$app/Contents/Info.plist"
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
