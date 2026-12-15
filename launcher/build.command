#!/bin/zsh
set -eu
cd "${0:A:h}/.."
app="$PWD/Floigan Bros.app/Contents"
game="$PWD/workspace/builds/beta/game"
test -x "$game/floigan-bros-recomp" || { echo "Build the beta runtime first."; exit 1; }
res="$app/Resources"
mkdir -p "$app/MacOS" "$res/runtime" workspace/launcher
swiftc -swift-version 5 -module-cache-path "$PWD/workspace/launcher/swift-cache" launcher/*.swift -o "$app/MacOS/Floigan"
cc -O2 -std=c99 launcher/third_party/cdirip/{cdirip,buffer,cdi,common,audio}.c -o "$res/runtime/cdirip"
codesign --force --sign - "$res/runtime/cdirip"
ditto launcher/third_party/cdirip "$res/licenses/cdirip"
cp launcher/Info.plist "$app/"
rsvg-convert -w 1080 docs/images/wordmark.svg -o "$res/Wordmark.png"
ditto launcher/SaveArt "$res/SaveArt"
mkdir -p "$res/TitleLogo"
rsvg-convert -w 2160 --page-width 2160 --page-height 2160 docs/images/wordmark.svg \
  -o "$res/TitleLogo/64x64_vq4444mm_8a88fcb5bc212855.png"
cp base/game/floiganbros.toml "$res/"
cp "$game/floigan-bros-recomp" "$res/runtime/"
ditto "$game/frontend" "$res/runtime/frontend"
icons="$PWD/workspace/launcher/Launcher.iconset"
mkdir -p "$icons" "$app/Frameworks" "$res/licenses"
for n in 16 32 128 256 512; do
  rsvg-convert -w $n launcher/Icon.svg -o "$icons/icon_${n}x${n}.png"
  rsvg-convert -w $((n*2)) launcher/Icon.svg -o "$icons/icon_${n}x${n}@2x.png"
done
python3 - "$icons" "$res/Launcher.icns" <<'PYICON'
from pathlib import Path
import struct,sys
def chunk(tag, data):
    return tag.encode() + struct.pack(">I",len(data)+8) + data
sizes = {"icp4":16,"icp5":32,"ic07":128,"ic08":256,"ic09":512,"ic11":16,"ic12":32,"ic13":128,"ic14":256,"ic10":512}
entries = []
for tag,size in sizes.items():
    suffix = "@2x" if tag.startswith("ic1") else ""
    file = Path(sys.argv[1]) / f"icon_{size}x{size}{suffix}.png"
    entries.append(chunk(tag, file.read_bytes()))
Path(sys.argv[2]).write_bytes(chunk("icns", b"".join(entries)))
PYICON
prefix=/opt/homebrew/opt
runtime="$res/runtime/floigan-bros-recomp"
for lib in sdl3/lib/libSDL3.0.dylib vulkan-loader/lib/libvulkan.1.dylib molten-vk/lib/libMoltenVK.dylib; do
  dest="$app/Frameworks/${lib:t}"
  cp -L "$prefix/$lib" "$dest"
  chmod u+w "$dest"
  install_name_tool -id "@rpath/${lib:t}" "$dest"
  if [[ $lib != molten-vk/* ]]; then
    install_name_tool -change "$prefix/$lib" "@executable_path/../../Frameworks/${lib:t}" "$runtime"
  fi
  codesign --force --sign - "$dest"
done
cp "$prefix/sdl3/LICENSE.txt" "$res/licenses/SDL3.txt"
cp "$prefix/vulkan-loader/LICENSE.txt" "$res/licenses/Vulkan.txt"
cp "$prefix/molten-vk/LICENSE" "$res/licenses/MoltenVK.txt"
sed 's|../../../lib/libMoltenVK.dylib|../Frameworks/libMoltenVK.dylib|' "$prefix/molten-vk/etc/vulkan/icd.d/MoltenVK_icd.json" > "$res/MoltenVK_icd.json"
codesign --force --sign - "$runtime"
codesign --force --sign - "${app:h}"
