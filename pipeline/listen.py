"""Print a self-contained player next to the H.264 film and lossless mixes."""

import json
import re
from pathlib import Path
from shutil import copyfile

from encode import CHAPTERS, DEST, FPS, SLUG

notes = [
    "Listen for the interval between the first two notes. It comes back in the hum of the bearings, long after the room has disappeared.",
    "The lights that belonged to a server now belong to a city. On the score track, the strings make room for a few widely spaced piano notes.",
    "The hinges answer each other across the stereo field. The first of the forty leaves opens where a filament crosses the Sun.",
    "As the light falls away, the music loses its upper partials. In this orbit, the battery would have to cover more than half an hour of darkness.",
    "Follow the thin line at the edge of the diagram. It runs into the copper trace, where a simulation follows the heat spreading across eighty blocks of silicon.",
    "Try the effects track. The last flecks of dust leave the rotor at 01:05.125. The motor still turns. Even the reverberation is gone.",
    "A blue ring inside the bearing opens into a liquid inlet. Small resonances pan with the flow through the plate.",
    "The light leaving these panels would be invisible to us. The amber threads and suspended chord give it a shape and a sound.",
    "Each catch has its own weight. The first contact excites a cluster of metallic resonances. Listen for the recoil just behind it.",
    "One click falls outside the rhythm. Watch the three copies vote. The sound of the upset lasts into the opening of the optical iris.",
    "The wing catches the Sun at 01:51.042. The flash coincides with the last note of a seven-note turn on the harp.",
    "A narrow beam joins two moving machines. Beneath it, the acoustic instruments begin to exchange fragments of the opening phrase.",
    "The elevation field also plays a part in the score. Nine paths across the terrain shape the resonators and the filtered air.",
    "Two muted pulses mark the patch of heat. The sound of the forest narrows with the image until both arrive at a single point.",
    "The cursor keeps its old rhythm. The last chord carries the bearings of the fan, tuned to the same fifth we heard in the room.",
]


def stamp(text):
    h, m, s, ms = map(int, re.split("[:,]", text))
    return 3600 * h + 60 * m + s + ms / 1000


def build():
    assert len(notes) == len(CHAPTERS)
    chapters = [[frame / FPS, title, note] for (frame, title), note in zip(CHAPTERS, notes)]
    cues = []
    for block in (DEST / (SLUG + ".en.srt")).read_text().strip().split("\n\n"):
        _, span, caption = block.split("\n", 2)
        start, end = span.split(" --> ")
        cues.append([stamp(start), stamp(end), caption])
    assert len(cues) == 33
    root = Path("player")
    html = (root / "index.html").read_text()
    for key, data in (("CHAPTERS", chapters), ("SUBTITLES", cues)):
        html = html.replace(f"/*{key}*/[]", json.dumps(data, ensure_ascii=False).replace("<", "\\u003c"))
    html = html.replace("/*SCRIPT*/", (root / "listen.js").read_text())
    copyfile("build/boards.mp4", DEST / "Moving-boards.mp4")
    (DEST / "Listen.html").write_text(html)
    print(DEST / "Listen.html")


if __name__ == "__main__":
    build()
