"""Fetch CC0 single notes from an immutable Git tree. The film is supplied with the selected notes."""

import subprocess, io
import soundfile as sf
import urllib.parse
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

uri = "https://raw.githubusercontent.com/sgossner/VSCO-2-CE/440300901dfe9275fd84e0b7763af1f8443ae62e/"
dest = Path("art/ensemble")


def get(line):
    name, src = line.strip().split("|")
    f = dest / (name + ".flac")
    if f.exists():
        return
    data = subprocess.check_output(
        ["curl", "--retry", "2", "--max-time", "45", "-fsSL", uri + urllib.parse.quote(src)]
    )
    x, sr = sf.read(io.BytesIO(data), always_2d=True)
    assert sr > 30000 and len(x) > sr * 0.15
    y = x[: int(10.25 * sr)]
    sf.write(f, y, sr, subtype="PCM_24")
    print(f.name, sr, len(y) / sr, flush=True)


if __name__ == "__main__":
    with ThreadPoolExecutor(5) as pool:
        list(pool.map(get, (dest / "notes.txt").read_text().strip().splitlines()))
