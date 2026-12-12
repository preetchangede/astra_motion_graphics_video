# The listening room

The first time through, play the H.264 MP4 with the lights down. Headphones help with the smallest sounds.

For a second look, open **`media/Listen.html`** in the extracted release ZIP on a desktop. Keep the neighbouring `docs`, `media` and `art` folders together. The player reads the local files. There are no external scripts, accounts or analytics.

| Key | Action |
| --- | --- |
| Space | Play or pause |
| 1 | Hear the full film with narration |
| 2 | Remove the voice and hear the undipped score and effects |
| 3 | Isolate the music |
| 4 | Isolate the effects |
| B | Switch between the original moving drawings and the final pictures at the current time |
| C | Toggle the English captions |
| F | Enter or leave fullscreen |
| ← / → | Move five seconds |
| Shift + ← / → | Move one frame, easiest when paused |

Choose a chapter from its title or scrub the strip of colours under the film. Each column is a slice of the picture at that time. The [score map](score.png) lines up the eleven tracks underneath it.

Try switching to effects at **01:00**, then back to the full mix as the fan goes silent. In the storyboard the fan is still a line drawing. At **01:51**, isolate the score and listen to the end of the harp phrase as the right wing catches the Sun. At **02:04**, switch to effects again to hear what a landscape sounds like.

The board plays muted underneath the selected soundtrack. Open `Moving-boards.mp4` separately to hear the early guide track. The final MP4 itself has two embedded audio tracks. The extra listening modes in the player run from 48 kHz FLACs with drift correction. For editing or sample-accurate comparisons use the original files, each aligned to zero.

Some managed browsers restrict local media. In that case the film and audio files can be played in a native player such as VLC. For a local web server, run `python3 -m http.server 8000 --bind 127.0.0.1` in the extracted folder and open `http://127.0.0.1:8000/media/Listen.html` in a modern browser with H.264 and FLAC support.

## Rebuild

In the [source tree](build.md), `make listen` assembles the H.264 movie, album, storyboard, score map and the page in `exports/Listen.html`. If you already have those renders, `python3 pipeline/listen.py` regenerates just the player and copies in the board. The typography, poster and timeline come from the project. The notes, caption times and chapter menu come from [listen.py](../pipeline/listen.py).
