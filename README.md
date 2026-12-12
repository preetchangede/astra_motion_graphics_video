# WE TAUGHT ROCKS TO THINK.

A grain of sand catches the light. Sixty seconds later, it has something to say.

**[Download the film](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/We-Taught-Rocks-to-Think-1080p.mp4)** &nbsp; · &nbsp; **[10-bit master](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/We-Taught-Rocks-to-Think-1080p-Master.mp4)** &nbsp; · &nbsp; [All release files](https://github.com/preetchangede/astra_motion_graphics_video/releases/tag/rocks-v1.0)

[![Animated sequence from quartz to molten silicon, semiconductor layers, a computer and an iris](docs/preview.webp)](https://github.com/preetchangede/astra_motion_graphics_video/releases/tag/rocks-v1.0)

*An abbreviated loop. The full film runs exactly one minute, including seven seconds of silence. Listen in stereo.*

## Screening copies

Both MP4s are 1920 × 1080 at 30 fps, progressive, SDR Rec. 709. The release archive includes both movies, the score, separate audio tracks, code and artwork.

| File | Format | Intended use |
| --- | --- | --- |
| [Viewing copy](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/We-Taught-Rocks-to-Think-1080p.mp4) | H.264 High · stereo AAC · 61.2 MB | Phones, laptops and browser playback |
| [Master](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/We-Taught-Rocks-to-Think-1080p-Master.mp4) | HEVC Main 10 · stereo AAC · 98.1 MB | Large screens and HEVC-capable players |
| [Cut / Carrier](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/We-Taught-Rocks-to-Think-Score.wav) | Stereo PCM · 48 kHz · 24-bit WAV · 17.3 MB | Lossless soundtrack, with the original silent tail |
| [Eight audio stems](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/Cut-Carrier-Stems.zip) | 48 kHz · 24-bit FLAC · 41.4 MB | [Editing and remixing](docs/stems.md) |
| [Complete edition](https://github.com/preetchangede/astra_motion_graphics_video/archive/refs/tags/rocks-v1.0.zip) | ZIP · source and media | Offline viewing, verification and rebuilding |

[Checksums](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/rocks-v1.0/media/SHA256SUMS) &nbsp; · &nbsp; [Source only](https://github.com/preetchangede/astra_motion_graphics_video/archive/refs/heads/we-taught-rocks.zip) &nbsp; · &nbsp; [Rendering instructions](docs/build.md) &nbsp; · &nbsp; [Screening report](docs/verification.md)

## A single fracture

The grain breaks along a bright seam. The same line cuts the silicon, separates traces on a wafer and carries electricity down a rack of machines. In the final shot it has just enough width to become a cursor.

| [![A bright vein inside an irregular grain of quartz](docs/stills/mineral.jpg)](docs/stills/mineral.jpg) | [![A series of iridescent wafers bending through the light](docs/stills/wafers.jpg)](docs/stills/wafers.jpg) |
| --- | --- |
| **05.40 s** &nbsp; The fault | **15.00 s** &nbsp; The fan |
| [![Copper contacts rising above the substrate](docs/stills/contacts.jpg)](docs/stills/contacts.jpg) | [![An exploded semiconductor package above a bed of pins](docs/stills/package.jpg)](docs/stills/package.jpg) |
| **26.63 s** &nbsp; The contacts | **33.57 s** &nbsp; The package |
| [![A mirrored aisle of illuminated servers](docs/stills/corridor.jpg)](docs/stills/corridor.jpg) | [![Electrical paths form a trefoil knot](docs/stills/knot.jpg)](docs/stills/knot.jpg) |
| **40.50 s** &nbsp; The aisle | **46.43 s** &nbsp; The knot |

## How it was made

- **Optics.** A custom C++17 renderer uses Embree and OpenMP on four CPU cores. It models internal refraction in quartz, moving studio reflections, rough metal and the shallow focus of the wafer descent. The final composite integrates a variable shutter, depth, halation and a common grade.
- **Scale.** As the camera leaves the wiring, the same conductors are traced into a filtered repeating texture. The accelerator model undergoes a similar change on its way to becoming a room full of machines.
- **Learning.** A small network trained with NumPy predicts 47,600 positions at each of 48 saved states. Its changing predictions and connection weights drive the last transformation. The original mineral is traced again in the eye.
- **Sound.** The original score starts with inharmonic quartz resonances and a five-note figure. Twenty-six blade sounds follow the wafer cut times. Twelve strips of light from the picture play an additional bank of pitched voices.

[![A per-frame score chart showing the warm-to-cold transition and the sudden end of the waveform at 53 seconds](docs/score.png)](docs/score.png)

[Production breakdown and stills](docs/production.md) &nbsp; · &nbsp; [Storyboard, references and cues](docs/treatment.md)

## Reproduce

On Debian 13 with GCC, Make, Embree 4, Python 3.12 and FFmpeg 7 installed, run from the repository root.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements.txt
make test
make release
```

`make test` prepares the learned geometry, font masks and renderer, then checks 19 exposures. `make release` creates the score and both verified MP4s in `exports/`. `make stems` prints the isolated audio tracks. `make prores` produces an additional ProRes 422 HQ MOV with uncompressed stereo audio. The [build guide](docs/build.md) covers previews, individual shots, stems, hardware and disk space.

[![A reflected grain inside the iris, frame 1565](docs/stills/iris.jpg)](docs/stills/iris.jpg)

All geometry, animation and sound were created for this film. The equipment is an original design and the manufacturing sequence is condensed. The bundled fonts are [IBM Plex Mono](art/type/OFL-ibmplexmono.txt) and [Space Grotesk](art/type/OFL-spacegrotesk.txt), both under the SIL Open Font License.
