"""Package an x64 MinGW build from macOS. No disc or user files are copied."""

import os
import re
import shutil
import subprocess
import zipfile
from pathlib import Path

from PIL import Image

root = Path(__file__).resolve().parents[1]
os.chdir(root)
work = root / "workspace"
game = work / "win/game"
vendor = work / "vendor"
out = Path(os.environ.get("FLOIGAN_WIN_OUT", work)) / "Floigan Bros Windows x64"
app = out / "app"
cc = "x86_64-w64-mingw32-gcc"


def run(*args):
    subprocess.run(args, check=True)


def build():
    if out.exists():
        raise SystemExit(f"Move the previous build out of {out} first.")
    app.mkdir(parents=True)
    with zipfile.ZipFile(vendor / "python.zip") as archive:
        archive.extractall(app)
    wheels = list(vendor.glob("*.whl"))
    if len(wheels) != 3:
        raise SystemExit("Expected PyQt6, Qt6 and sip wheels.")
    for wheel in wheels:
        with zipfile.ZipFile(wheel) as archive:
            for name in archive.namelist():
                if (
                    re.fullmatch(
                        r"PyQt6/(__init__.py|sip.cp312-win_amd64.pyd|Qt(Core|Gui|Widgets).pyd|Qt6/(bin/(Qt6(Core|Gui|Widgets)|msvcp140.*|vcruntime140.*|d3dcompiler_47).dll|plugins/platforms/q(windows|offscreen).dll))",
                        name,
                    )
                    or ".dist-info/" in name
                ):
                    archive.extract(name, app)
    for name in ["floigan-bros-recomp.exe", "SDL3.dll"]:
        shutil.copy(game / name, app)
    for name in ["launcher.py", "runtime.py", "hd.py"]:
        shutil.copy(root / "launcher/desktop" / name, app)
    shutil.copy("base/game/floiganbros.toml", app)
    shutil.copy("docs/images/logo.png", app)
    shutil.copytree("launcher/SaveArt", app / "SaveArt")
    (app / "TitleLogo").mkdir()
    run(
        "rsvg-convert",
        "-w",
        "2160",
        "--page-width",
        "2160",
        "--page-height",
        "2160",
        "docs/images/wordmark.svg",
        "-o",
        app / "TitleLogo/64x64_vq4444mm_8a88fcb5bc212855.png",
    )
    run("rsvg-convert", "-w", "512", "launcher/icons/Windows.svg", "-o", app / "icon.png")
    Image.open(app / "icon.png").save(
        work / "icon.ico", sizes=[(n, n) for n in (16, 20, 24, 30, 32, 36, 40, 48, 60, 64, 72, 80, 96, 128, 256)]
    )
    (work / "icon.rc").write_text('1 ICON "icon.ico"\n')
    subprocess.run(
        ["x86_64-w64-mingw32-windres", "icon.rc", "icon.o"], cwd=work, check=True
    )
    run(
        cc,
        "-O2",
        "-static",
        "-municode",
        "-mwindows",
        "launcher/desktop/windows.c",
        work / "icon.o",
        "-o",
        out / "Floigan Bros.exe",
    )
    src = root / "launcher/third_party/cdirip"
    run(
        cc,
        "-O2",
        "-static",
        "-std=c99",
        *[src / (n + ".c") for n in ["cdirip", "buffer", "cdi", "common", "audio"]],
        "-lcomdlg32",
        "-o",
        app / "cdirip.exe",
    )
    shutil.copytree(src, out / "licenses/cdirip")
    for f in ["LICENSE", "THIRD_PARTY_NOTICES.md", "engine/LICENSE"]:
        dest = out / "licenses/dreamcomp" / f
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(root / "tools/dreamcomp" / f, dest)
    shutil.copy("/opt/homebrew/opt/sdl3/LICENSE.txt", out / "licenses/SDL3.txt")
    (out / "Read me.txt").write_text(
        "Floigan Bros. Episode 1 Recompiled v1.2.1 | Windows x64\n\nExtract all files. Open Floigan Bros.exe, browse to your US disc image and wait for verification. A Vulkan graphics driver is required. Saves and logs are stored under %LOCALAPPDATA%\\Floigan Bros.\n",
        encoding="utf-8",
    )
    shutil.make_archive(str(out), "zip", out.parent, out.name)


if __name__ == "__main__":
    build()
