#!/bin/zsh
set -eu
cd "${0:A:h}/.."
test -f base/game/extracted/fs/1ST_READ.BIN || { echo "Run dc.py setup first."; exit 1; }
deps="${DREAM_WINDOWS_DEPS:-$PWD/.dreamcomp/win-deps}"
chain="$PWD/tools/mingw64.cmake"
mkdir -p workspace/vendor "$deps"/{include,lib}
if [[ ! -f "$deps/sdl3/bin/SDL3.dll" ]]; then
  src="$PWD/workspace/vendor/SDL3-3.4.18"
  curl -fL https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz -o "$src.tar.gz"
  echo "9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3  $src.tar.gz" | shasum -a 256 -c -
  tar -xzf "$src.tar.gz" -C workspace/vendor
  cmake -S "$src" -B workspace/win-sdl -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$chain" -DCMAKE_INSTALL_PREFIX="$deps/sdl3" \
    -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF
  cmake --build workspace/win-sdl --target install --parallel
fi
if [[ ! -f "$deps/lib/libvulkan-1.a" ]]; then
  curl -fL https://raw.githubusercontent.com/KhronosGroup/Vulkan-Loader/v1.4.304/loader/vulkan-1.def -o workspace/vendor/vulkan-1.def
  x86_64-w64-mingw32-dlltool -D vulkan-1.dll -d workspace/vendor/vulkan-1.def -l "$deps/lib/libvulkan-1.a"
fi
if [[ ! -f "$deps/include/vulkan/vulkan.h" ]]; then
  cp -RL "$(brew --prefix vulkan-headers)"/include/{vulkan,vk_video} "$deps/include/"
fi
cmake -S base -B workspace/host -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDREAM_BUILD_TESTS=OFF -DDREAMCOMP_FRONTEND=OFF -DDREAM_RENDERER=OFF
cmake --build workspace/host --target dream-translate --parallel
cmake -S base -B workspace/win -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$chain" -DDREAM_WINDOWS_DEPS="$deps" \
  -DDREAM_TRANSLATE_TOOL="$PWD/workspace/host/dreamcomp/engine/translator/dream-translate" \
  -DDREAMCOMP_FRONTEND=OFF -DDREAM_RENDERER=ON -DDREAM_BUILD_TESTS=OFF \
  -DDREAM_DEV_INTERPRETER=OFF -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG -Wa,-mbig-obj"
cmake --build workspace/win --target floiganbros_boot --parallel
if [[ ! -f workspace/vendor/python.zip ]]; then
  curl -fL https://www.python.org/ftp/python/3.12.10/python-3.12.10-embed-amd64.zip -o workspace/vendor/python.zip
fi
echo '4acbed6dd1c744b0376e3b1cf57ce906f9dc9e95e68824584c8099a63025a3c3  workspace/vendor/python.zip' | shasum -a 256 -c -
python3 -m pip download --only-binary=:all: --platform win_amd64 --python-version 3.12 \
  --implementation cp --abi cp312 --dest workspace/vendor --require-hashes -r tools/windows-requirements.txt
python3 tools/package-windows.py
