#!/usr/bin/env bash
# Build natively on Linux x86-64. The build directory may live outside the checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
[[ "$(uname -sm)" == "Linux x86_64" ]] || { echo "Use a Linux x86-64 host or container."; exit 1; }
test -r base/game/extracted/fs/1ST_READ.BIN || { echo "Run the US disc setup first."; exit 1; }
out=$(realpath -m "${1:-workspace/linux}")
mkdir -p "$out"
cmake -S base -B "$out/native" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" -DDREAM_RENDERER=ON \
    -DDREAMCOMP_FRONTEND=OFF -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF \
    | tee "$out/configure-linux.log"
grep -q 'Vulkan backend enabled' "$out/configure-linux.log"
cmake --build "$out/native" --target floiganbros_boot --parallel "${JOBS:-4}"
exe="$out/native/game/floigan-bros-recomp"
file "$exe" | grep 'ELF 64-bit.*x86-64'
ldd "$exe" > "$out/dependencies.log"
if grep 'not found' "$out/dependencies.log"; then exit 1; fi

name=Floigan-Bros-Linux-x86_64-Experimental
stage=$(mktemp -d "$out/package.XXXXXX")
python3 -B -m PyInstaller --onedir --name FloiganBros --distpath "$stage" \
    --workpath "$stage/build" --specpath "$stage" launcher/desktop/launcher.py
mv "$stage/FloiganBros" "$stage/$name"
app="$stage/$name"
game="$app/game"
mkdir -p "$game/TitleLogo" "$app/licenses/dreamcomp/engine"
install -m755 "$exe" "$game/"
strip --strip-unneeded "$game/floigan-bros-recomp"
cp base/game/floiganbros.toml docs/images/logo.png "$game/"
mkdir -p "$game/SaveArt"
cp launcher/SaveArt/*.png "$game/SaveArt/"
rsvg-convert -w 256 -h 256 launcher/Icon.svg -o "$game/icon.png"
rsvg-convert -w 2160 --page-width 2160 --page-height 2160 docs/images/wordmark.svg \
    -o "$game/TitleLogo/64x64_vq4444mm_8a88fcb5bc212855.png"
cc -O2 -std=gnu99 launcher/third_party/cdirip/{cdirip,buffer,cdi,common,audio}.c -o "$game/cdirip"
mkdir -p "$app/licenses/cdirip"
cp launcher/third_party/cdirip/{*.c,*.h,Makefile*,LICENSE,NOTICE.md,readme.txt} "$app/licenses/cdirip/"
cp tools/dreamcomp/{LICENSE,THIRD_PARTY_NOTICES.md} "$app/licenses/dreamcomp/"
cp tools/dreamcomp/engine/LICENSE "$app/licenses/dreamcomp/engine/"
third=tools/dreamcomp/engine/third_party
cp "$third/libchdr/LICENSE.txt" "$app/licenses/libchdr.txt"
cp "$third/libchdr/deps/lzma-26.02/LICENSE" "$app/licenses/lzma.txt"
cp "$third/tomlplusplus/LICENSE" "$app/licenses/tomlplusplus.txt"
for pkg in libsdl3-0 libpython3.13 python3-pyqt6 libqt6core6t64 pyinstaller libssl3t64; do
    notice="/usr/share/doc/$pkg/copyright"
    if [[ -f "$notice" ]]; then cp "$notice" "$app/licenses/$pkg.txt"; fi
done
cp docs/linux.md "$app/README.md"
tar -C "$stage" -czf "$stage/$name.tar.gz" "$name"
mv "$stage/$name.tar.gz" "$out/"
(cd "$out" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256")
echo "Built $out/$name.tar.gz"
