"""Collect the eleven original session buses as aligned 24-bit stereo files for remix."""

from io import BytesIO
from pathlib import Path
from zipfile import ZIP_STORED, ZipFile

import numpy as np
import soundfile as sf
from studio import SR, N

names = [
    ("voice", "The machine"),
    ("chamber", "Strings and horn"),
    ("felt", "Piano and harp"),
    ("glass", "Porcelain and glass"),
    ("strings", "Air pad"),
    ("body", "Bass"),
    ("motor", "Pulse"),
    ("objects", "Metal and contacts"),
    ("current", "Current"),
    ("air", "Air and machinery"),
    ("field", "Liquid and landscape"),
]

notes = """WE GAVE THE SKY A MIND.     /     SOUND SESSION

11 tracks      02:36      48,000 Hz      stereo      24 bit

Drop all tracks at sample zero. Each picture frame spans 2,000 samples.
Track 01 is the processed synthetic voice. Tracks 02 through 07
are the six musical parts of A Room with a View. Tracks 08 through
11 carry the effects.

These are the individual session tracks before group gain, shared
reverb, dialogue ducking or master processing. Preserve the opening
silence on each track when importing. Start with the master fader
down. The original session tracks contain the full performances
through the fan cut. For the film, mute music, effects and all their
returns at 01:05.125, restore them from 01:09.400 over 164 ms.

The supplied listening mixes include this automation. To reproduce
them, use the original floating point session and sound/mix.py.
Source notes and third-party credits are in credits.md.
"""


def export():
    out = Path("exports/We-Gave-the-Sky-a-Mind-Session.zip")
    out.parent.mkdir(exist_ok=True)
    with ZipFile(out, "w", compression=ZIP_STORED) as z:
        z.writestr("Session.txt", notes)
        z.write("docs/credits.md", "credits.md")
        for i, (bus, label) in enumerate(names, 1):
            x, hz = sf.read("build/session/" + bus + ".wav", dtype="float32", always_2d=True)
            assert hz == SR and x.shape == (N, 2) and np.max(abs(x)) < 1
            stream = BytesIO()
            sf.write(stream, x, SR, format="FLAC", subtype="PCM_24", compression_level=0.5)
            stream.seek(0)
            check, sr = sf.read(stream, dtype="float32", always_2d=True)
            assert sr == SR and np.max(abs(x - check)) <= 2**-23
            z.writestr(f"{i:02} - {label}.flac", stream.getvalue())
            print(bus, stream.tell(), flush=True)
    with ZipFile(out) as z:
        assert z.testzip() is None
    print(out, out.stat().st_size)


if __name__ == "__main__":
    export()
