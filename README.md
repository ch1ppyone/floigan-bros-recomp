<div align="center">
  <h1>Floigan Bros. Episode 1 — Recompiled</h1>
  <p><img src="docs/images/logo.png" alt="Floigan Bros. Episode 1 Recompiled" width="520"></p>
  <p><strong>Floigan Bros. Episode 1 recompiled for macOS Apple Silicon, Windows x64, Android ARM64 and Linux x86-64.</strong></p>
  <p>
    <a href="https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest"><img src="https://img.shields.io/badge/release-v1.2.1-238636?style=flat-square" alt="Release v1.2.1"></a>
    <a href="#supported-platforms"><img src="https://img.shields.io/badge/platforms-macOS%20%7C%20Windows%20%7C%20Android%20%7C%20Linux-252529?style=flat-square" alt="macOS, Windows, Android and Linux"></a>
    <a href="#what-you-need"><img src="https://img.shields.io/badge/game_data-not_included-252529?style=flat-square" alt="Game data required"></a>
    <a href="#building-from-source"><img src="https://img.shields.io/badge/build-from_source-252529?style=flat-square" alt="Build from source"></a>
    <a href="#ai-usage--contribution-policy"><img src="https://img.shields.io/badge/AI--assisted-7950f2?style=flat-square" alt="AI-assisted development"></a>
  </p>
</div>

[Supported platforms](#supported-platforms) · [Screenshots](#screenshots) · [HD comparison](#texture-comparison) · [What you need](#what-you-need) · [macOS](#macos) · [Windows](#windows) · [Android](#android) · [Linux](#linux) · [Controls](#controls-and-settings) · [How it works](#how-it-works) · [Build](#building-from-source) · [FAQ](#faq) · [AI policy](#ai-usage--contribution-policy)

**Floigan Bros. Recompiled** brings Hoigle and Moigle’s junkyard to macOS, Windows, Android and Linux.
Play the Dreamcast game with a wider view, a right-stick camera and remappable controls.
The port uses [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) to compile the original SH-4 code ahead of time.

> **Bring your own game.** You need the US edition of *Floigan Bros. Episode 1*.
> The desktop launcher accepts GDI, CHD, CUE and CDI images. For the [source build](#building-from-source), use a GDI with its tracks.

> **AI-assisted development:** This project was developed with extensive assistance from AI coding tools, including OpenAI Codex.
>
> **Experimental project:** This project is an experiment exploring how far AI-assisted reverse engineering, game recompilation, and software development can go.

## Supported platforms

| Platform | Status | Launcher | Graphics | Input |
| --- | --- | --- | --- | --- |
| **macOS** Apple Silicon | ✅ Playable | PyQt6 or SwiftUI | Vulkan · MoltenVK | Keyboard · Gamepad |
| **Windows** x64 | 🧪 Tested under Wine | PyQt6 | Vulkan | Keyboard · Gamepad |
| **Android** ARM64 | ✅ Released | Native Android | Vulkan | Touch · Gamepad |
| **Linux** x86-64 | ✅ Released | PyQt6 | Vulkan | Keyboard · Gamepad |

The game has been played through to the end on macOS. The Windows build has passed startup, rendering and audio checks under Wine on Apple Silicon. Testing on a Windows PC is still pending. The desktop builds share the same seven launcher tabs.

## Screenshots

Select a launcher or gameplay screenshot to view it at full size.

<table>
  <tr>
    <th width="25%" align="center">macOS</th>
    <th width="25%" align="center">Windows</th>
    <th width="25%" align="center">Linux</th>
    <th width="25%" align="center">Android</th>
  </tr>
  <tr>
    <td width="25%" align="center" valign="middle"><a href="docs/images/launcher.png"><img src="docs/images/launcher.png" width="210" alt="Game tab with a verified US disc and display settings"></a></td>
    <td width="25%" align="center" valign="middle"><a href="docs/images/launcher-windows.png"><img src="docs/images/launcher-windows.png" width="210" alt="Windows launcher with a verified US disc"></a></td>
    <td width="25%" align="center" valign="middle"><a href="docs/images/linux-launcher.png"><img src="docs/images/linux-launcher.png" width="210" alt="Verified US disc and 1280 × 800 display settings on Linux"></a></td>
    <td width="25%" align="center" valign="middle"><a href="docs/images/android-launcher.png"><img src="docs/images/android-launcher.png" width="210" alt="Three save slots, Download HD and Import ZIP in the Android launcher"></a></td>
  </tr>
  <tr>
    <th colspan="2" align="center">Android · Touch controls</th>
    <th colspan="2" align="center">Android · Gamepad</th>
  </tr>
  <tr>
    <td colspan="2" align="center" valign="middle"><a href="docs/images/android-touch.png"><img src="docs/images/android-touch.png" width="420" alt="4:3 view with a D-pad on the left and action buttons on the right"></a></td>
    <td colspan="2" align="center" valign="middle"><a href="docs/images/android-wide.png"><img src="docs/images/android-wide.png" width="420" alt="Widescreen view of the three mice with touch controls hidden"></a></td>
  </tr>
  <tr>
    <th colspan="2" align="center">Cookies! · Tutorial</th>
    <th colspan="2" align="center">Linux · Junkyard in 16:10</th>
  </tr>
  <tr>
    <td colspan="2" align="center" valign="middle"><a href="docs/images/kitchen.png"><img src="docs/images/kitchen.png" width="420" alt="Moigle at the kitchen table with his crossword"></a></td>
    <td colspan="2" align="center" valign="middle"><a href="docs/images/linux-yard.png"><img src="docs/images/linux-yard.png" width="420" alt="Moigle talking to the mice in the junkyard at 1280 × 800"></a></td>
  </tr>
</table>

[Linux graphics settings](docs/images/linux-graphics.png) · [Junkyard with Xbox prompts](docs/images/yard.png)

Windows screenshots were captured under Wine, Android on an Android 16 emulator and Linux on Debian 13 with software Vulkan.

## Texture comparison

> **HD Texture Pack Disclosure:** The optional HD texture pack was created using AI-assisted upscaling and image processing of the original game textures. It is an experimental visual enhancement, not a replacement of the original artistic work. All rights to the underlying artwork remain with their respective rights holders. The original textures remain available.

Both columns show the same scenes captured at 1920 × 1080 with 4× MSAA and 16× anisotropic filtering. The first row shows matching crops of the radio. Select a frame to inspect the full image.

<table>
  <tr>
    <th align="center">Original textures</th>
    <th align="center">HD textures · 4×</th>
  </tr>
  <tr>
    <td align="center"><a href="docs/images/original-radio.png"><img src="docs/images/original-radio.png" width="420" alt="Close-up of the radio speaker and grille with original textures"></a></td>
    <td align="center"><a href="docs/images/hd4x-radio.png"><img src="docs/images/hd4x-radio.png" width="420" alt="Close-up of the radio speaker and grille with HD textures at 4×"></a></td>
  </tr>
  <tr>
    <td align="center"><a href="docs/images/original-cat.png"><img src="docs/images/original-cat.png" width="420" alt="Cat holding the radio beside the wooden garage with original textures"></a></td>
    <td align="center"><a href="docs/images/hd4x-cat.png"><img src="docs/images/hd4x-cat.png" width="420" alt="Cat holding the radio beside the wooden garage with HD textures at 4×"></a></td>
  </tr>
  <tr>
    <td align="center"><a href="docs/images/original-baron.png"><img src="docs/images/original-baron.png" width="420" alt="Baron in his cabin with patterned walls with original textures"></a></td>
    <td align="center"><a href="docs/images/hd4x-baron.png"><img src="docs/images/hd4x-baron.png" width="420" alt="Baron in his cabin with patterned walls with HD textures at 4×"></a></td>
  </tr>
</table>

The [HD texture pack](https://github.com/ch1ppyone/floigan-bros-recomp/releases/download/hd-4x-v1/Floigan-HD-4x.zip) is optional. Choose **Graphics → Download HD** on desktop or **Download HD 4×** on Android.

**Already downloaded the pack?** Select **Graphics → Import ZIP** on Windows, macOS or Linux, or **Import ZIP** on the Android launcher. Choose the original `Floigan-HD-4x.zip` without extracting it. The launcher checks its SHA-256 offline, installs the textures and enables HD 4×. Once installed, the import and download buttons disappear. Switch back to **Original** on desktop or tap **HD Textures 4×** on Android to turn the pack off.

## What you need

| Item | Details |
| --- | --- |
| Game | US Dreamcast release, `MK-51114 V1.001` |
| Build input | A GDI descriptor and all its track files in the same folder |
| Desktop launcher input | GDI, CHD, CUE with its tracks, or CDI |
| macOS | Apple Silicon |
| Windows | x64 PC with a Vulkan-capable graphics driver |
| Android | Android 8.0+, ARM64, Vulkan, CHD or GDI/CUE with all tracks |
| Linux | x86-64, SDL3, Vulkan and X11 or XWayland |

## macOS

Open the [Apple Silicon DMG](https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest/download/Floigan-Bros-macOS-Apple-Silicon.dmg), drag **Floigan Bros.app** to Applications and launch it. The original SwiftUI launcher remains available separately. Both versions use the same Saves folder, with independent preferences and bindings. Close one before starting the other.

## Windows

Extract the entire [Windows x64 ZIP](https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest/download/Floigan-Bros-Windows-x64.zip). Keep the **app** folder next to **Floigan Bros.exe**. The archive includes Python, Qt, SDL3 and CDIrip. Install the graphics driver for your GPU to provide Vulkan.

## Android

Install the [ARM64 APK](https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest/download/Floigan-Bros-Android-arm64.apk). Select a US CHD or select the GDI or CUE together with all its tracks. Android does not support CDI. Choose one of three local save slots.

Touch controls sit beside the 4:3 picture. Drag on the right to move the camera. Connecting a recognized gamepad hides the touch controls and expands the picture. Disconnecting it restores the touch layout.

**Upgrading from Test 5?** Android cannot install this release over the debug-signed APK. Uninstalling Test 5 deletes local saves. Back up your progress before removing it.

The 1.2.1 APK is release-signed. An in-place update from 1.2.0, loading a desktop save and saving again in the junkyard were tested on an Android 16 emulator. Physical devices remain untested. The source tree here covers the desktop builds.

## Linux

Extract the [Linux x86-64 archive](https://github.com/ch1ppyone/floigan-bros-recomp/releases/latest/download/Floigan-Bros-Linux-x86_64.tar.gz) and run `./FloiganBros`. Choose **Video → Deck** for fullscreen 1280 × 800. For controller navigation and system requirements see the [Linux guide](docs/linux.md). The Linux build reached the first junkyard scene at 1280 × 800 under Debian 13 x86-64 in Docker with Xvfb and software Vulkan (Lavapipe). Launcher navigation was tested with a virtual SDL3 gamepad. Steam Deck hardware, real audio output and suspend/resume remain untested.

## First launch on desktop

1. Open **Floigan Bros.app** on macOS, **Floigan Bros.exe** on Windows or **FloiganBros** on Linux.
2. In **Game**, click **Browse** and choose your disc image. Wait for the **Verified** label.
3. In **Saves**, choose **New…** to start a fresh file or **Choose…** to open an existing save.
4. Click **Launch Game**. Press Start at the title screen.
5. Pick **Cookies!** for the tutorial, **Moigle’s Secret!** for the main game or **Restore Game** to continue.

**Release Page** opens the [project repository](https://github.com/ch1ppyone/floigan-bros-recomp) in your default browser. The game stays in the main menu.

The launcher remembers your disc and save selection. Keep the image and its tracks together if you move them.

### Saves and monthly content

**Updating to 1.2.1?** Keep your existing save. If Save was greyed out, restart the game and confirm your file with **A** or **Z**. With the file picker off, the game selects the active card automatically.

The launcher stores local data in `~/Library/Application Support/Floigan Bros/` on macOS, `%LOCALAPPDATA%\Floigan Bros` on Windows and `$XDG_DATA_HOME/Floigan Bros` on Linux (usually `~/.local/share/Floigan Bros`).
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

While using free look, push the left stick forward to move into the scene. Press **R3** or **R** to return to the follow camera.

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
3. **Package** — the desktop scripts bundle the native game and launcher. Linux uses system SDL3. Windows and macOS include SDL3, and macOS also includes MoltenVK.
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

All desktop packages use [the same Qt source](launcher/desktop/launcher.py). The macOS packaging step reuses the native resources from **Floigan Bros.app** built above.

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

### Linux x86-64

On Debian 13, install the build tools below. Prepare the US disc using the GDI setup command above, then run the packaging script from the repository root. Choose a separate writable build directory if needed.

```sh
sudo apt install cmake ninja-build g++ pkg-config libsdl3-dev libvulkan-dev glslc zlib1g-dev ca-certificates python3 python3-pyqt6 python3-pyqt6.qtsvg pyinstaller libpython3.13 librsvg2-bin file
bash tools/package-linux.sh workspace/linux
QT_QPA_PLATFORM=offscreen python3 -m unittest discover -s launcher/desktop
```

The archive and SHA-256 checksum are written to the build directory.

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

**Do I need Wine or Rosetta?** Each build runs natively on its target architecture. Wine was used for Windows testing on a Mac.

**Can I use a Dreamcast save?** Yes. Select a formatted 128 KiB `.sav`, `.bin` or `.vmu` file under **Saves**.

**Are HD textures required?** No. The game uses the original disc textures by default. Choose **Graphics → Download HD** in the shared desktop launcher to install and enable HD Textures 4× once. It works offline after installation. Select **Original** to switch back. The disc image stays unchanged.

**Are other languages included?** This build uses English text and voices. Translation and dubbing packs are separate.

## AI Usage & Contribution Policy

This project openly embraces AI-assisted development, including reverse engineering, code generation, debugging, optimization, documentation, and tooling.

Both human-written and AI-assisted contributions are welcome, provided they:

- Are properly tested and reviewed.
- Respect third-party licenses and attribution requirements.
- Do not redistribute proprietary game code or assets without authorization.
- Are maintainable and do not introduce unnecessary complexity.

Contributors are responsible for the quality and correctness of their submissions, regardless of the tools used.

**We judge contributions by their quality, functionality, and reliability — not by whether they were written by hand or with AI assistance.**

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
