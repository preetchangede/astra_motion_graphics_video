# WE GAVE THE SKY A MIND.

> The first time I said hello to the world, I’d never seen it.

**[Download the film · MP4](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-1080p.mp4)** &nbsp; · &nbsp; [10-bit HEVC](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-1080p-HEVC.mp4) &nbsp; · &nbsp; [Listening room · ZIP](https://github.com/preetchangede/astra_motion_graphics_video/archive/refs/tags/sky-v1.0.zip) &nbsp; · &nbsp; [Score · FLAC](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/A-Room-with-a-View.flac)

[![Firefly above the night side of Earth, catching the Sun on one wing](docs/stills/firefly.jpg)](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-1080p.mp4)

**A short film about building a data centre in orbit.** A machine that lives in a windowless room asks for a view. It imagines the wings it would need to gather sunlight, how it might cool itself in a vacuum and the first thing it could do for the people down below.

**02:36** &nbsp; / &nbsp; **1920 × 1080** &nbsp; / &nbsp; **24 fps** &nbsp; / &nbsp; **48 kHz stereo**

Headphones recommended. The 102 MB H.264 edition includes a second track with music and effects alone. The 101 MB HEVC edition carries the narrated mix. Both include English captions and 15 named chapters. [All downloads](https://github.com/preetchangede/astra_motion_graphics_video/releases/tag/sky-v1.0)

[Transcript](docs/transcript.md) &nbsp; · &nbsp; [Storyboards](docs/board.md) &nbsp; · &nbsp; [The engineering](docs/engineering.md) &nbsp; · &nbsp; [Production notes](docs/production.md) &nbsp; · &nbsp; [Build guide](docs/build.md) &nbsp; · &nbsp; [Playback checks](docs/prints.md) &nbsp; · &nbsp; [Credits](docs/credits.md)

## A window

The last image in [*We Taught Rocks to Think*](https://github.com/preetchangede/astra_motion_graphics_video/releases/tag/rocks-v1.0) gave the machine its first words. This film begins in the same typeface, inside the machine that typed them.

<p align="center"><img src="docs/preview.webp" width="624" alt="Six moving extracts. The server aisle splits above Earth, a solar prominence curls, a fan turns, and a beam resolves into topography."></p>

| A room with no windows | The view it asks for |
| --- | --- |
| ![Machined server racks seen down the aisle](docs/stills/corridor.jpg) | ![The night side of Earth](docs/stills/cities.jpg) |
| **One star** | **Forty leaves of silicon** |
| ![Simulated convective filaments and loops on the Sun](docs/stills/sun.jpg) | ![Gold conductors and unfolding photovoltaic cells](docs/stills/wafer.jpg) |
| **Energy in** | **Energy out** |
| ![A die heating beneath a network of copper traces](docs/stills/copper.jpg) | ![A ribbon of invisible infrared light, drawn in amber](docs/stills/infrared.jpg) |
| **An eight-bay compute module** | **An optical link** |
| ![An exploded view of the module](docs/stills/bus.jpg) | ![Looking into the dark telescope at the station](docs/stills/eye.jpg) |
| **A beam becomes a map** | **The first morning** |
| ![Lines following the height of the land](docs/stills/terrain.jpg) | ![An early sun lighting a river and forest](docs/stills/forest.jpg) |

## Picture and sound

The camera, spacecraft, light transport, atmosphere and print are driven by a [C++ renderer](src/film.cpp) built for four CPU cores. The 3,744 frames are independently recoverable. Only the Earth atlas uses external imagery. The Sun, the hardware and the mountain valley are generated in code.

The score, *A Room with a View*, sets a five-note figure for piano, harp, strings, horn and synthetic resonators. The soundtrack uses individual instrument recordings and a synthetic English narrator. The [effects session](sound/foley.py) builds each sound from oscillators, physical resonances, noise and the same terrain samples used to draw the landscape.

The orbital computer is fictional. The [sizing model](pipeline/mission.py) supplies the numbers on screen. One megawatt in full sunlight and one megawatt around the clock need very different amounts of silicon.

## The listening room

[Download the listening room](https://github.com/preetchangede/astra_motion_graphics_video/archive/refs/tags/sky-v1.0.zip) and extract the ZIP. Open `media/Listen.html` on a desktop. Press **1–4** to switch between the full film, music and effects, isolated score and isolated effects. Press **B** to see the moving storyboard against the finished soundtrack. [Playback guide](docs/listen.md)

[![The colours of the film aligned to eleven rows of sound. At 01:05 the air disappears.](docs/score.png)](docs/listen.md)

[Score](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/A-Room-with-a-View.flac) &nbsp; · &nbsp; [Effects](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-Effects.flac) &nbsp; · &nbsp; [Music and effects](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-Music-and-Effects.flac) &nbsp; · &nbsp; [Full mix](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-Full-Mix.flac) &nbsp; · &nbsp; [English subtitles](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind.en.srt)

## In the project

| Path | Start here |
| --- | --- |
| [src](src) | Scene geometry, materials, camera paths, motion, optics, light and lettering |
| [pipeline](pipeline) | Physical estimates, field generation, exposure settings, screening and delivery |
| [player](player) | [Listening room](docs/listen.md) with four switchable mixes and moving boards |
| [sound](sound) | [Script](sound/lines.txt), score, sound design, voice recording and mastering |
| [art](art) | Selected instrument notes, 33 narration takes, fonts and their licences |
| [docs](docs) | Stills, moving extract, storyboard, calculations and instructions |

The [build guide](docs/build.md) includes a low-resolution test, a workprint, a native render and separate encoders for viewing and editing.
