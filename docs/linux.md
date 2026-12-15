# Floigan Bros. Episode 1 Recompiled · Linux

Native x86-64 build for modern Linux. Use a Vulkan-capable graphics driver, SDL3, CA certificates and a desktop session with X11 or XWayland. The reference build uses Debian 13 (glibc 2.41). Older distributions may lack compatible system libraries.

## Play

1. Extract the entire archive onto a filesystem that allows execution. Keep the launcher, game and _internal folders together.
2. Run `./FloiganBros` from the extracted directory. In Steam, add this executable as a non-Steam game and leave Proton disabled.
3. Choose your own US disc image (GDI, CHD, CUE or CDI). Keep all tracks beside the descriptor. Linux filenames are case-sensitive.
4. For a handheld, select **Video → Deck**. This sets fullscreen, 16:10, 1280 × 800, AF ×4 and MSAA off. Select **Launch Game**. The first run may take longer while Vulkan builds pipelines.

## Gamepad

Use LB/RB to change tabs, D-pad or left stick to move focus, A to select, B to return and Start to launch. If Steam Input sends keyboard events too, start the launcher with `--no-pad`. This disables launcher polling only. A keyboard or mouse may help in system file dialogs.

## Local files

The launcher stores settings, saves, backups and logs in `$XDG_DATA_HOME/Floigan Bros` (normally `~/.local/share/Floigan Bros`). For optional HD textures use **Graphics → Download HD**. The download needs internet access and a valid system certificate store. If you have already downloaded the official Floigan-HD-4x.zip, choose **Graphics → Import ZIP** for an offline installation. Select the original ZIP without extracting it.

## Testing status

On Steam Deck, test graphics drivers, controller bindings, save and restore, audio, suspend/resume and frame pacing on hardware before relying on it for a full playthrough.
