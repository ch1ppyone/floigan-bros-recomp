"""Install the optional, versioned HD pack without modifying game data."""
import hashlib
import shutil
import tempfile
import urllib.error
import urllib.request
import zipfile
from pathlib import Path

URL = "https://github.com/ch1ppyone/floigan-bros-recomp/releases/download/hd-4x-v1/Floigan-HD-4x.zip"
SIZE = 233448868
SHA256 = "81ecf9961f2e6ea29ad115541d25fd9f1ab2352b54960d3a37336c2472121e54"
FOLDER = "4x-v1"


def install(root, progress, cancelled):
    target = root / FOLDER
    root.mkdir(exist_ok=True, parents=True)
    if target.exists():
        raise ValueError("Move the existing 4x-v1 folder before reinstalling.")
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        path = Path(tmp) / "pack.zip"
        digest = hashlib.sha256()
        try:
            with urllib.request.urlopen(URL, timeout=30) as response, path.open("wb") as out:
                if not response.geturl().startswith("https://"):
                    raise ValueError("Insecure download redirect.")
                while chunk := response.read(512 * 1024):
                    if cancelled():
                        return False
                    if out.tell() + len(chunk) > SIZE:
                        raise ValueError("Unexpected HD archive size.")
                    digest.update(chunk)
                    out.write(chunk)
                    progress(out.tell() * 90 // SIZE)
        except urllib.error.HTTPError as error:
            if error.code == 404:
                raise ValueError("HD Textures 4× is not available on GitHub yet. Try again later.") from error
            raise
        if path.stat().st_size != SIZE or digest.hexdigest() != SHA256:
            raise ValueError("HD download failed verification. Please try again.")
        stage = Path(tmp) / "textures"
        stage.mkdir()
        with zipfile.ZipFile(path) as archive:
            for i, member in enumerate(archive.infolist()):
                if cancelled():
                    return False
                name = member.filename
                if Path(name).name != name or not name.endswith(".png"):
                    raise ValueError("Unexpected file in HD archive.")
                with archive.open(member) as src, (stage / name).open("xb") as dst:
                    shutil.copyfileobj(src, dst)
                progress(90 + i * 10 // len(archive.filelist))
        stage.rename(target)
    return True
