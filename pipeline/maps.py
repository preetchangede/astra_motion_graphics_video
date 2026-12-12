"""Fetch only the five reference layers used by the atlas, with pinned content."""

from pathlib import Path
import hashlib
import urllib.request
import sys

base = "https://raw.githubusercontent.com/"
daynight = base + "vasturiano/three-globe/fe672d0d5cd1c501966e64eeb8014c3e1374ed76/example/img/"
surface = base + "turban/webgl-earth/7a97cb3f7ed917540d13959ad904e0116a7bffd8/images/"
layers = [
    (daynight, "earth-blue-marble.jpg", "228deba2e4b600146bdcb6cfa359b8ead6aacc2b1c13550a29cd82824cfa1c01"),
    (daynight, "earth-night.jpg", "355ab23dd1323315b393d7b91dd2d7ee223a1cbaaba2b48dc72ba90d371ced24"),
    (surface, "elev_bump_4k.jpg", "078ce6b67ad45594bda48e5c98a60b68375174a8142f613ca4fd6041c8439341"),
    (surface, "fair_clouds_4k.png", "35c46d8b29651a99e482401f33ed752bf4625837435fb3a89bb0032f72b88a3a"),
    (surface, "water_4k.png", "fb183cb5a68e97e873e9056ec6ec87ef18e210f226f05679f11cf93ca3e6c0ef"),
]


def fetch(target):
    target.mkdir(parents=True, exist_ok=True)
    for url, name, expected in layers:
        path = target / name
        if path.exists() and hashlib.sha256(path.read_bytes()).hexdigest() == expected:
            continue
        with urllib.request.urlopen(url + name, timeout=60) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError(f"Checksum mismatch for {url}{name}")
        print(f"Retrieved and verified {name}")
        path.write_bytes(data)


if __name__ == "__main__":
    fetch(Path(sys.argv[1]) if len(sys.argv) > 1 else Path("art/earth"))
