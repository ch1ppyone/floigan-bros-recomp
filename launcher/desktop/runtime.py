"""Desktop launcher state, disc preparation and runtime arguments."""

import hd
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
WIN = sys.platform == "win32"
MAC = sys.platform == "darwin"
SUFFIX = ".exe" if WIN else ""
home = Path.home()
support = (
    Path(os.environ.get("LOCALAPPDATA", home))
    if WIN
    else home / "Library/Application Support"
    if MAC
    else Path(os.environ.get("XDG_DATA_HOME", home / ".local/share"))
)
DATA = Path(os.environ.get("FLOIGAN_DATA", support / "Floigan Bros")).resolve()
resources = HERE
if sys.platform.startswith("linux") and getattr(sys, "frozen", False):
    resources = Path(sys.executable).parent / "game"
if MAC:
    resources = (
        Path(sys.executable).parent.parent / "Resources"
        if getattr(sys, "frozen", False)
        else HERE.parents[1] / "Floigan Bros.app/Contents/Resources"
    )
RES = Path(os.environ.get("FLOIGAN_RESOURCES", resources)).resolve()
BIN = RES / "runtime" if MAC else RES
SAVES = DATA / "Saves"
EFFECTS = dict(
    dynamic_shadows="high",
    ssao="high",
    enhanced_lighting=True,
    global_smoothing=True,
    animated_grass=True,
    enhanced_water=True,
)
DEFAULTS = dict(
    aspect="4:3",
    scale=2,
    fps="auto",
    volume=80,
    rumble=100,
    fullscreen=False,
    aa=1,
    af=1,
    hud_layout="edges",
    counter=False,
    orbit_camera=True,
    file_picker=True,
    monthly_dlc=False,
    enhanced_graphics=True,
    custom_graphics=False,
    saved_effects={},
    **EFFECTS,
    skip_intro=True,
    recompiled_logo=True,
    button_prompts="dc",
    textures="off",
    disc="",
    save="",
    deadzone=20,
    ramp=True,
)
ACTIONS = "a b x y start dpad_up dpad_down dpad_left dpad_right ltrigger rtrigger stick_up stick_down stick_left stick_right look_up look_down look_left look_right recenter smoothing fps_counter screenshot capture pause_menu graphics".split()
KEYS = "Z X A S Return Up Down Left Right Q W Up Down Left Right I K J L R H F10 F12 F11".split()
BUTTONS = "a b x y start dpup dpdown dpleft dpright".split()
AXES = "lefttrigger+ righttrigger+ lefty- lefty+ leftx- leftx+ righty- righty+ rightx- rightx+".split()
PAD = (
    ["button:" + b for b in BUTTONS]
    + ["axis:" + a for a in AXES]
    + ["button:rightstick"]
    + [""] * 4
    + ["button:back", ""]
)
for device, mapping in [
    ("keyboard", ["key:" + k for k in KEYS] + ["", "key:F6"]),
    ("gamepad", PAD),
]:
    for action, value in zip(ACTIONS, mapping, strict=True):
        DEFAULTS[device + "." + action] = value
        DEFAULTS[device + "." + action + ".2"] = ""


def atomic(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        f.write(data)
    Path(f.name).replace(path)


def create(path):
    card = bytearray(131072)
    root = 255 * 512
    card[root : root + 21] = b"U" * 16 + bytes([1, 255, 255, 255, 100])
    card[root + 48 : root + 56] = bytes.fromhex("1998112700005904")
    struct.pack_into(
        "<12H", card, root + 64, 255, 0, 255, 254, 1, 253, 13, 5, 200, 31, 0, 128
    )
    for i in range(256):
        struct.pack_into(
            "<H",
            card,
            254 * 512 + i * 2,
            0xFFFC if i <= 240 else i - 1 if 242 <= i <= 253 else 0xFFFA,
        )
    with path.open("xb") as f:
        f.write(card)


def read_card(path):
    if path.is_file() and path.stat().st_size == 131072:
        data = path.read_bytes()
        if data[130560:130576] == b"U" * 16:
            return data
    raise ValueError("Choose a formatted 128 KiB Dreamcast save.")


def backups(path):
    return DATA / "Backups" / hashlib.sha256(str(path.resolve()).encode()).hexdigest()


def backup(path, kind="Auto"):
    data = read_card(path)
    folder = backups(path)
    folder.mkdir(parents=True, exist_ok=True)
    latest = max(folder.glob("*.bin"), default=None)
    if kind == "Auto" and latest and latest.read_bytes() == data:
        return
    atomic(folder / f"{time.time_ns()}-{kind}.bin", data)


def card(cfg):
    return Path(cfg["save"]) if cfg["save"] else SAVES / "Floigan.sav"


def prepare(source):
    if not source.is_file():
        raise ValueError("Choose a US disc image.")
    if source.suffix.lower() != ".cdi":
        return source
    stat = source.stat()
    key = hashlib.sha256(
        f"{source}|{stat.st_size}|{stat.st_mtime_ns}".encode()
    ).hexdigest()
    folder = DATA / "CDI" / key

    def sheet(directory):
        for cue in sorted(directory.glob("*.cue"), reverse=True):
            text = cue.read_text(errors="replace").upper()
            if "MODE1/" in text or "MODE2/" in text:
                return cue
        raise ValueError("No CDI data track found.")

    if folder.exists():
        return sheet(folder)
    folder.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=folder.parent) as tmp:
        stage = Path(tmp)
        local = stage / "source.cdi"
        try:
            os.link(source, local)
        except OSError:
            shutil.copyfile(source, local)
        subprocess.run(
            [BIN / ("cdirip" + SUFFIX), "source.cdi", ".", "-bin", "-full"],
            check=True,
            cwd=stage,
            env=child_environment(),
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            creationflags=subprocess.CREATE_NO_WINDOW if WIN else 0,
        )
        local.unlink()
        cue = sheet(stage)
        # Windows can retain a handle on CDIrip's working directory briefly
        # after process exit. Publish only the completed cache.
        for delay in (0.05, 0.1, 0.2, 0.4, 0.8, None):
            try:
                stage.rename(folder)
                break
            except PermissionError as exc:
                if getattr(exc, "winerror", None) not in (5, 32) or delay is None:
                    raise
                time.sleep(delay)
        return folder / cue.name


def bindings(cfg):
    lines = [
        "version = 1",
        "deadzone = " + str(cfg["deadzone"]),
        "trigger_ramp = " + str(int(cfg["ramp"])),
    ]
    for device in ("keyboard", "gamepad"):
        lines.append("[" + device + "]")
        for action in ACTIONS:
            for suffix in ("", ".2"):
                key = action + suffix
                lines.append(key + " = " + cfg[device + "." + key])
    return ("\n".join(lines) + "\n").encode()


def hd_path():
    custom = DATA / "HD" / "anime"
    if any(custom.glob("*.png")):
        return custom
    return DATA / "HD" / hd.FOLDER


def has_hd():
    return any(hd_path().glob("*.png"))


def child_environment():
    env = os.environ.copy()
    # PyInstaller adds its private Qt libraries to the process search path.
    if sys.platform.startswith("linux") and getattr(sys, "frozen", False):
        env.pop("LD_LIBRARY_PATH", None)
        if "LD_LIBRARY_PATH_ORIG" in env:
            env["LD_LIBRARY_PATH"] = env.pop("LD_LIBRARY_PATH_ORIG")
    return env


def command(cfg, disc, verify=False):
    env = child_environment()
    env.update(
        DREAM_SINGLE_THREAD="1",
        DREAM_AUDIO_BACKPRESSURE="1",
        FLOIGAN_MSAA=str(cfg["aa"]),
        FLOIGAN_AF=str(cfg["af"]),
    )
    if MAC:
        env.update(
            VK_DRIVER_FILES=str(RES / "MoltenVK_icd.json"),
            SDL_VULKAN_LIBRARY=str(RES.parent / "Frameworks/libvulkan.1.dylib"),
        )
    args = [
        str(BIN / ("floigan-bros-recomp" + SUFFIX)),
        "--config",
        str(RES / "floiganbros.toml"),
        "--disc",
        str(disc),
        "--settings",
        str(DATA / ("verify.ini" if verify else "desktop.ini")),
        "--set",
        "mods=",
        "--set",
        "dump_textures=false",
    ]
    if verify:
        return args + [
            "--no-audio",
            "--max-frames",
            "1",
            "--vmu",
            str(DATA / "verify.bin"),
        ], env
    model = cfg["textures"]
    if model == "anime" and cfg["enhanced_graphics"]:
        env["FLOIGAN_PRELOAD_HD"] = "1"
    folder = hd_path() if model == "anime" else DATA / "HD" / model
    if model != "off" and not any(folder.glob("*.png")):
        raise ValueError("Install textures in " + str(folder) + " or choose Original.")
    scale = cfg["scale"]
    env.pop("FLOIGAN_RENDER_HEIGHT", None)
    if scale in (0, 7):
        env["FLOIGAN_RENDER_HEIGHT"] = "2160" if scale == 0 else "800"
    args += [
        "--window",
        "--aspect",
        cfg["aspect"],
        "--scale",
        str({0: 4, 7: 2}.get(scale, scale)),
        "--volume",
        str(cfg["volume"]),
        "--rumble",
        str(cfg["rumble"]),
        "--set",
        "texture_pack=" + ("off" if model == "off" else str(folder)),
        "--set",
        "hd_hud=" + str(model == "anime").lower(),
        "--set",
        "auto_select_save=true",
    ]
    for key in "fps fullscreen hud_layout orbit_camera button_prompts monthly_dlc skip_intro enhanced_graphics recompiled_logo file_picker".split() + list(EFFECTS):
        args += ["--set", key + "=" + str(cfg[key]).lower()]
    if cfg["counter"]:
        args.append("--fps")
    if cfg["recompiled_logo"]:
        args += ["--texture-overlay", str(RES / "TitleLogo")]
    active = card(cfg)
    if not cfg["save"] and not active.exists():
        create(active)
    backup(active)
    if cfg["file_picker"]:
        args += ["--texture-overlay", str(RES / "SaveArt")]
        for item in sorted(SAVES.glob("*.sav")):
            if (
                item.is_symlink()
                or item.resolve() == active.resolve()
                or not os.access(item, os.W_OK)
            ):
                continue
            try:
                backup(item)
            except ValueError:
                continue
            args += ["--save-option", str(item)]
    path = DATA / "desktop-bindings.txt"
    atomic(path, bindings(cfg))
    return args + [
        "--bindings",
        str(path),
        "--vmu",
        str(active),
        "--no-create-vmu",
    ], env


def with_dlc(source, active):
    """Return a modified copy only after validating the package and allocation chains."""
    name = b"FLOIGAN_.D01"
    if source.suffix.lower() == ".vmi":
        if (
            source.stat().st_size != 108
            or source.read_bytes()[80:100] != b"FBDLC\0\0\0" + name
        ):
            raise ValueError("Choose FBDLC.VMI with the matching FBDLC.VMS.")
        source = source.with_name("FBDLC.VMS")
    if source.stat().st_size != 1024:
        raise ValueError("Choose the 12-month Floigan Bros. DLC package.")
    payload = source.read_bytes()
    if (
        hashlib.sha256(payload).hexdigest()
        != "3b8eeac631d6e16e01d654be5fcd0181dcdafdde596a287e967ffa3486529b8c"
    ):
        raise ValueError("DLC package verification failed.")
    data = bytearray(read_card(active))
    root, fat = 255 * 512, 254 * 512

    def word(offset):
        return struct.unpack_from("<H", data, offset)[0]

    def require(ok):
        if not ok:
            raise ValueError("Unsupported or damaged save filesystem.")

    require([word(root + n) for n in (70, 72, 74, 76, 80)] == [254, 1, 253, 13, 200])
    blocks = None
    empty = None
    used = set()
    for block in range(253, 240, -1):
        require(word(fat + 2 * block) == (block - 1 if block > 241 else 0xFFFA))
        for entry in range(block * 512, (block + 1) * 512, 32):
            if not data[entry]:
                empty = empty or entry
                continue
            n = word(entry + 24)
            require(1 <= n <= 200)
            nxt = word(entry + 2)
            chain = []
            for _ in range(n):
                require(nxt < 200 and nxt not in used)
                used.add(nxt)
                chain.append(nxt)
                nxt = word(fat + 2 * nxt)
            require(nxt == 0xFFFA)
            if data[entry + 4 : entry + 16] == name:
                start = chain[0] * 512
                require(
                    blocks is None
                    and n == 2
                    and data[entry] == 0x33
                    and data[start : start + 16] == payload[:16]
                )
                blocks = chain
    if not blocks:
        blocks = [i for i in reversed(range(200)) if word(fat + 2 * i) == 0xFFFC][:2]
        if len(blocks) < 2 or not empty:
            raise ValueError("The DLC needs two free blocks and a directory entry.")
        struct.pack_into("<H", data, fat + blocks[0] * 2, blocks[1])
        struct.pack_into("<H", data, fat + blocks[1] * 2, 0xFFFA)
        struct.pack_into(
            "<BxH12s8sH6x",
            data,
            empty,
            0x33,
            blocks[0],
            name,
            bytes.fromhex("2017032009534501"),
            2,
        )
    for i, block in enumerate(blocks):
        data[block * 512 : (block + 1) * 512] = payload[i * 512 : (i + 1) * 512]
    return data
