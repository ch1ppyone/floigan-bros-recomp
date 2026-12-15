<div align="center">
  <h1>Floigan Bros. Episode 1 — Recompiled</h1>
  <p><img src="docs/images/logo.png" alt="Floigan Bros. Episode 1 Recompiled" width="520"></p>
  <p><strong>Floigan Bros. Episode 1 recompiled for macOS on Apple Silicon.</strong></p>
  <p>
    <a href="#supported-platforms"><img src="https://img.shields.io/badge/status-experimental-a61930?style=flat-square" alt="Experimental"></a>
    <a href="#macos"><img src="https://img.shields.io/badge/macOS-Apple%20Silicon-252529?style=flat-square" alt="macOS on Apple Silicon"></a>
    <a href="#what-you-need"><img src="https://img.shields.io/badge/game_data-not_included-252529?style=flat-square" alt="Game data required"></a>
    <a href="#building-from-source"><img src="https://img.shields.io/badge/build-from_source-252529?style=flat-square" alt="Build from source"></a>
  </p>
</div>

[Supported platforms](#supported-platforms) · [Screenshots](#screenshots) · [What you need](#what-you-need) · [macOS](#macos) · [Controls](#controls-and-settings) · [How it works](#how-it-works) · [Build](#building-from-source) · [FAQ](#faq)

**Floigan Bros. Recompiled** brings Hoigle and Moigle’s junkyard to Apple Silicon.
Play the Dreamcast game with a wider view, a right-stick camera and remappable controls.
The port uses [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) to compile the original SH-4 code ahead of time.

> **Bring your own game.** You need the US edition of *Floigan Bros. Episode 1*.
> The launcher accepts GDI, CHD, CUE and CDI images. For the [source build](#building-from-source), use a GDI with its tracks.

## Supported platforms

| Platform | Status | Launcher | Graphics | Input |
| --- | --- | --- | --- | --- |
| **macOS** Apple Silicon | ✅ Playable | SwiftUI | Vulkan · MoltenVK | Keyboard · Gamepad |

The game has been played through to the end on macOS. This repository contains the English development build. There is no packaged release yet.

## Screenshots

<table>
  <tr>
    <th align="center">macOS launcher</th>
    <th align="center">Main menu</th>
  </tr>
  <tr>
    <td align="center"><a href="docs/images/launcher.png"><img src="docs/images/launcher.png" width="320" alt="Game tab with a verified US disc and display settings"></a></td>
    <td align="center"><a href="docs/images/menu.png"><img src="docs/images/menu.png" width="520" alt="English menu with the Recompiled logo and Cookies! tutorial"></a></td>
  </tr>
</table>

<table>
  <tr>
    <th align="center">Cookies! · Tutorial</th>
    <th align="center">Moigle’s Secret · The junkyard</th>
  </tr>
  <tr>
    <td align="center"><a href="docs/images/kitchen.png"><img src="docs/images/kitchen.png" width="420" alt="Moigle at the kitchen table with his crossword"></a></td>
    <td align="center"><a href="docs/images/yard.png"><img src="docs/images/yard.png" width="420" alt="Hoigle running outside the garage with Xbox button prompts"></a></td>
  </tr>
</table>

## What you need

| Item | Details |
| --- | --- |
| Game | US Dreamcast release, `MK-51114 V1.001` |
| Build input | A GDI descriptor and all its track files in the same folder |
| Launcher input | GDI, CHD, CUE with its tracks, or CDI |
| Mac | Apple Silicon with Xcode and the macOS SDK |

## macOS

### First launch

1. [Build the app](#building-from-source) and open **Floigan Bros.app**.
2. In **Game**, click **Browse** and choose your disc image. Wait for the **Verified** label.
3. In **Saves**, choose **New…** to start a fresh file or **Choose…** to open an existing save.
4. Click **Launch Game**. Press Start at the title screen.
5. Pick **Cookies!** for the tutorial, **Moigle’s Secret!** for the main game or **Restore Game** to continue.

The launcher remembers your disc and save selection. Keep the image and its tracks together if you move them.

### Saves and monthly content

The launcher stores local data in `~/Library/Application Support/Floigan Bros/`.
It opens an existing save in place. Use **Back up now** before playing with an older save.

- **Choose a save file at startup** lets you switch files at the title screen. Press **Z** or **A** to confirm with the default bindings.
- **Unlock all 12 months of DLC** enables all monthly activities while preserving the original flags in your save. Turn it off and relaunch to return to the saved months.

## Controls and settings

| Action | Default input |
| --- | --- |
| Orbit the camera | Right stick or **I / J / K / L** |
| Recenter | **R3** or **R** |
| Toggle model smoothing | **H** |
| Toggle FPS counter | **F10** |
| Open the game menu | **Esc** |

**Controls** lets you assign primary and alternate bindings. Keyboard prompts follow your bindings.
Switch to a controller to see Dreamcast, Xbox or PlayStation icons selected in **Extras**.

**Video** offers 4:3, 16:10, 16:9 and 21:9. Use **HUD Placement** to move prompts to the edges or
keep them inside the original frame. The main menu stays centered. You can also adjust MSAA,
anisotropic filtering and frame interpolation.

**Extras** lets you skip the intro logos, switch back to the original title logo, enable model smoothing
and select an external HD texture pack.

## How it works

1. **Verify** — dreamcomp checks the executable from your disc against the supported US revision.
2. **Recompile** — the translator converts Dreamcast SH-4 instructions into C++ during the build.
3. **Package** — the launcher script bundles the native executable, SDL3, Vulkan loader and MoltenVK into a macOS app.
4. **Play** — the runtime reads game data from your local image. CDIrip prepares CDI tracks once and caches them for later launches.

## Building from source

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

### Verify the build

After building the app, run the camera, smoothing, monthly DLC, storage, input and CDI checks.

```sh
./tools/test.command
codesign --verify --deep --strict "Floigan Bros.app"
```

## Troubleshooting

| Problem | What to try |
| --- | --- |
| Disc verification fails | Check the US revision and keep all track filenames exactly as listed in the GDI or CUE. |
| The launcher asks for the disc again | Use **Browse** to select the image at its new location. |
| The game runs slowly | Start with the **Original** video preset and disable global smoothing. |
| My progress is missing | Check the active file under **Saves**, then choose **Restore Game** in the main menu. |
| The game closes on launch | Open **Logs** and check the last session for disc or graphics errors. |

## FAQ

**Do I need Wine or Rosetta?** The game runs natively on Apple Silicon.

**Can I use a Dreamcast save?** Yes. Select a formatted 128 KiB `.sav`, `.bin` or `.vmu` file under **Saves**.

**Are HD textures required?** No. The game uses the original disc textures by default. External packs go under `~/Library/Application Support/Floigan Bros/HD/`.

**Are other languages included?** This build uses English text and voices. Translation and dubbing packs are separate.

## Credits

- [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) — Dreamcast static recompilation framework.
- [SDL3](https://github.com/libsdl-org/SDL) — window management, input and audio.
- [MoltenVK](https://github.com/KhronosGroup/MoltenVK) — Vulkan support on macOS.
- [CDIrip](https://github.com/jozip/cdirip) — CDI conversion by DeXT / Lawrence Williams.

## Legal

This is an independent fan project unaffiliated with Sega or the original developers.
Floigan Bros. and the original game assets belong to their respective owners.
No disc image or extracted game files are distributed here.

## Third-party licenses

See the [dreamcomp license](tools/dreamcomp/LICENSE), [engine license](tools/dreamcomp/engine/LICENSE), [third-party notices](tools/dreamcomp/THIRD_PARTY_NOTICES.md) and [CDIrip notice](launcher/third_party/cdirip/NOTICE.md).
