<p align="center">
  <img src="docs/images/wordmark.svg" width="500" alt="Floigan Bros. Recompiled">
</p>

# Floigan Bros. Episode 1

A native Apple Silicon port of the Dreamcast game, built with [dreamcomp](tools/dreamcomp). This private development build includes the English runtime and a macOS launcher.

You need your own US disc image. The repository excludes disc data, generated game code, saves, language packs, voice recordings and HD texture packs.

## Build on macOS

Install Xcode with the macOS SDK, Python 3.11 or newer, and Homebrew under `/opt/homebrew`. Use CMake 3.24 or newer. The first configuration downloads fonts and build dependencies.

```sh
brew install cmake ninja sdl3 vulkan-headers vulkan-loader molten-vk shaderc librsvg
```

Keep the US GDI descriptor and its track files together. Run these commands from the repository root, replacing the example disc path with yours.

```sh
python3 tools/dreamcomp/tools/dc.py setup base --disc "/absolute/path/game.gdi"
cmake -S base -B workspace/builds/beta -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDREAM_DEV_INTERPRETER=OFF -DDREAM_BUILD_TESTS=OFF -DDREAM_RENDERER=ON
cmake --build workspace/builds/beta --target floiganbros_boot --parallel
./launcher/build.command
open "Floigan Bros.app"
```

The verified US release is MK-51114 V1.001. Its `1ST_READ.BIN` has SHA-1 `528d6bd09041fd3918a75c8bb1ebc91b23ffe1cf`. Setup stores the boot executable under `base/game/extracted/` and the local disc path under `base/.dreamcomp/`. Both directories are ignored by Git.

## Play

Select a US GDI, CHD, CUE or CDI in the launcher. The launcher checks the executable before enabling play.

- **Video** controls widescreen rendering, HUD placement, frame interpolation and the FPS counter. Press F10 to toggle the counter.
- **Controls** lets you remap keyboard and gamepad inputs. Use the right stick or I/J/K/L to orbit the camera and R3 or R to recenter.
- **Extras** controls intro skipping, button prompts, the title logo, model smoothing and external texture packs.
- **Saves** lets you create a save, select an existing file or restore a backup. The optional monthly DLC switch unlocks all twelve months for the session while preserving the original flags in the save.

Launcher data lives in `~/Library/Application Support/Floigan Bros/`. Back up any existing save before opening it in a development build.

## Verify the build

After building the app, run the camera, smoothing, monthly DLC, storage, input and CDI checks.

```sh
./tools/test.command
codesign --verify --deep --strict "Floigan Bros.app"
```

## Third-party code

See the [dreamcomp license](tools/dreamcomp/LICENSE), [engine license](tools/dreamcomp/engine/LICENSE), [third-party notices](tools/dreamcomp/THIRD_PARTY_NOTICES.md) and [CDIrip notice](launcher/third_party/cdirip/NOTICE.md).
