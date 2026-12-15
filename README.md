<div align="center">
  <h1>Floigan Bros. Episode 1 — Recompiled</h1>
  <p><img src="docs/images/logo.png" alt="Floigan Bros. Episode 1 Recompiled" width="520"></p>
  <p><strong>Floigan Bros. Episode 1 recompiled for macOS Apple Silicon and Windows x64.</strong></p>
  <p>
    <a href="#supported-platforms"><img src="https://img.shields.io/badge/status-experimental-a61930?style=flat-square" alt="Experimental"></a>
    <a href="#supported-platforms"><img src="https://img.shields.io/badge/platforms-macOS%20%7C%20Windows-252529?style=flat-square" alt="macOS and Windows"></a>
    <a href="#what-you-need"><img src="https://img.shields.io/badge/game_data-not_included-252529?style=flat-square" alt="Game data required"></a>
    <a href="#building-from-source"><img src="https://img.shields.io/badge/build-from_source-252529?style=flat-square" alt="Build from source"></a>
  </p>
</div>

[Supported platforms](#supported-platforms) · [Screenshots](#screenshots) · [What you need](#what-you-need) · [macOS](#macos) · [Windows](#windows) · [Controls](#controls-and-settings) · [How it works](#how-it-works) · [Build](#building-from-source) · [FAQ](#faq)

**Floigan Bros. Recompiled** brings Hoigle and Moigle’s junkyard to macOS and Windows.
Play the Dreamcast game with a wider view, a right-stick camera and remappable controls.
The port uses [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) to compile the original SH-4 code ahead of time.

> **Bring your own game.** You need the US edition of *Floigan Bros. Episode 1*.
> The launcher accepts GDI, CHD, CUE and CDI images. For the [source build](#building-from-source), use a GDI with its tracks.

## Supported platforms

| Platform | Status | Launcher | Graphics | Input |
| --- | --- | --- | --- | --- |
| **macOS** Apple Silicon | ✅ Playable | PyQt6 or SwiftUI | Vulkan · MoltenVK | Keyboard · Gamepad |
| **Windows** x64 | 🧪 Tested under Wine | PyQt6 | Vulkan | Keyboard · Gamepad |

The game has been played through to the end on macOS. The Windows build has passed startup, rendering and audio checks under Wine on Apple Silicon. Testing on a Windows PC is still pending. Both desktop builds share the same seven launcher tabs.

## Screenshots

<table>
  <tr>
    <th align="center">macOS launcher</th>
    <th align="center">Windows launcher · Wine</th>
  </tr>
  <tr>
    <td align="center"><a href="docs/images/launcher.png"><img src="docs/images/launcher.png" width="320" alt="Game tab with a verified US disc and display settings"></a></td>
    <td align="center"><a href="docs/images/launcher-windows.png"><img src="docs/images/launcher-windows.png" width="320" alt="Windows launcher with a verified US disc"></a></td>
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
| macOS | Apple Silicon |
| Windows | x64 PC with a Vulkan-capable graphics driver |

## macOS

Open the [Apple Silicon DMG](https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest/download/Floigan-Bros-macOS-Apple-Silicon.dmg), drag **Floigan Bros.app** to Applications and launch it. The original SwiftUI launcher remains available separately. Both versions use the same Saves folder, with independent preferences and bindings. Close one before starting the other.

## Windows

Extract the entire [Windows x64 ZIP](https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest/download/Floigan-Bros-Windows-x64.zip). Keep the **app** folder next to **Floigan Bros.exe**. The archive includes Python, Qt, SDL3 and CDIrip. Install the graphics driver for your GPU to provide Vulkan.

## First launch

1. Open **Floigan Bros.app** on macOS or **Floigan Bros.exe** on Windows.
2. In **Game**, click **Browse** and choose your disc image. Wait for the **Verified** label.
3. In **Saves**, choose **New…** to start a fresh file or **Choose…** to open an existing save.
4. Click **Launch Game**. Press Start at the title screen.
5. Pick **Cookies!** for the tutorial, **Moigle’s Secret!** for the main game or **Restore Game** to continue.

**Release Page** opens the [project repository](https://github.com/ch1ppyone/floigan-bros-recomp) in your default browser. The game stays in the main menu.

The launcher remembers your disc and save selection. Keep the image and its tracks together if you move them.

### Saves and monthly content

The launcher stores local data in `~/Library/Application Support/Floigan Bros/` on macOS and `%LOCALAPPDATA%\Floigan Bros` on Windows.
It opens an existing save in place. Use **Back up now** before playing with an older save.

- **Choose a save file at startup** lets you switch files at the title screen. Press **Z** or **A** to confirm with the default bindings.
- **Unlock all 12 months of DLC** enables all monthly activities while preserving the original flags in your save. Turn it off and relaunch to return to the saved months.

## Controls and settings

| Action | Default input |
| --- | --- |
| Orbit the camera | Right stick or **I / J / K / L** |
| Recenter | **R3** or **R** |
| Switch between original and enhanced graphics | **F6** |
| Toggle model smoothing | **H** |
| Toggle FPS counter | **F10** |
| Open the game menu | **Esc** |

**Controls** lets you assign primary and alternate bindings. Keyboard prompts follow your bindings.
Switch to a controller to see Dreamcast, Xbox or PlayStation icons selected in **Extras**.

**Video** offers 4:3, 16:10, 16:9 and 21:9. Use **HUD Placement** to move prompts to the edges or
keep them inside the original frame. The main menu stays centered. You can also adjust MSAA,
anisotropic filtering and frame interpolation.

**Extras** lets you skip the intro logos and switch back to the original title logo.

### Enhanced graphics in 1.1

Open **Graphics** to choose **Original**, **Enhanced** or **Custom**. Enhanced sets shadows and SSAO to High and enables lighting, model smoothing, animated grass and enhanced water. Editing an effect selects Custom. Each quality setting supports Off, Low and High. The optional HD pack is selected separately. Settings apply at launch.

Press **F6** in game or bind **Graphics** to a controller button under **Controls**. Original mode temporarily bypasses the selected texture pack, smoothing, lighting, shadows and environmental effects. It keeps your aspect ratio, HUD, saves and controls. Switch back to restore the selected pack without restarting. **H** changes smoothing in enhanced mode.

Lighting uses screen-space ambient occlusion and soft projected shadows for Hoigle and Moigle. Shadows depend on visible geometry and may fade or shift at screen edges. Grass tufts sway and water surfaces ripple on supported materials. These effects work with the original disc textures too.

## How it works

1. **Verify** — dreamcomp checks the executable from your disc against the supported US revision.
2. **Recompile** — the translator converts Dreamcast SH-4 instructions into C++ during the build.
3. **Package** — the desktop scripts bundle the native game and SDL3 with the launcher. macOS also includes MoltenVK.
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

### Shared desktop launcher

The desktop launcher downloads `Floigan-HD-4x.zip` from the `hd-4x-v1` GitHub release on request. It checks the archive size and SHA-256 before installing. The source checkout and application packages contain no HD pack.

Both desktop packages use [the same Qt source](launcher/desktop/launcher.py). The macOS packaging step reuses the native resources from **Floigan Bros.app** built above.

```sh
python3.13 -m venv workspace/desktop-env
source workspace/desktop-env/bin/activate
python -m pip install PyInstaller PyQt6==6.8.1 PyQt6-Qt6==6.8.2 Pillow
./tools/package-desktop.command
open "workspace/desktop-mac/Floigan Bros.app"
```

### Windows x64 from macOS

Use the same Python environment with Pillow. Run the disc setup command above first. The script builds a host translator and cross-compiles the runtime with MinGW. It downloads SDL3, a Vulkan import definition, embedded Python and the Windows Qt wheels. Set `DREAM_WINDOWS_DEPS` to an existing dependency directory to reuse a staged SDL3 and Vulkan installation.

```sh
brew install mingw-w64
./tools/build-windows.command
```

The test archive is `workspace/Floigan Bros Windows x64.zip`. Move the previous output folder before repackaging. Keep all generated binaries and local disc files out of Git.

### Verify the build

After building the app, run the camera, smoothing, monthly DLC, storage, input and CDI checks.

```sh
./tools/test.command
python3 launcher/desktop/test_runtime.py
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

**Do I need Wine or Rosetta?** Both builds run natively on their target architecture. Wine was used for Windows testing on a Mac.

**Can I use a Dreamcast save?** Yes. Select a formatted 128 KiB `.sav`, `.bin` or `.vmu` file under **Saves**.

**Are HD textures required?** No. The game uses the original disc textures by default. Choose **Graphics → Download HD** in the shared desktop launcher to install and enable HD Textures 4× once. It works offline after installation. Select **Original** to switch back. The disc image stays unchanged.

**Are other languages included?** This build uses English text and voices. Translation and dubbing packs are separate.

## Credits

- [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) — Dreamcast static recompilation framework.
- [PyQt6](https://www.riverbankcomputing.com/software/pyqt/) and [Qt](https://www.qt.io/) — shared desktop launcher.
- [SDL3](https://github.com/libsdl-org/SDL) — window management, input and audio.
- [MoltenVK](https://github.com/KhronosGroup/MoltenVK) — Vulkan support on macOS.
- [CDIrip](https://github.com/jozip/cdirip) — CDI conversion by DeXT / Lawrence Williams.

## Legal

This is an independent fan project unaffiliated with Sega or the original developers.
Floigan Bros. and the original game assets belong to their respective owners.
No disc image or extracted game files are distributed here.

## Third-party licenses

See the [dreamcomp license](tools/dreamcomp/LICENSE), [engine license](tools/dreamcomp/engine/LICENSE), [third-party notices](tools/dreamcomp/THIRD_PARTY_NOTICES.md) and [CDIrip notice](launcher/third_party/cdirip/NOTICE.md).
