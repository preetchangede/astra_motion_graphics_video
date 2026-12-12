# Rebuilding the film

The picture master runs at **24 frames per second**. Sound runs at **48,000 stereo samples per second**. Frame zero begins at sample zero. Each frame spans exactly 2,000 samples.

## Workstation

Production used Debian 13 on x86-64 with a four-core CPU allocation, 32 GiB of RAM, GCC 14.2, Python 3.12, Embree 4.3.3 and FFmpeg 7.1.5. The project uses the Embree 4 instance-array API. FFmpeg needs libx264, libx265 with 10-bit support, AAC and optionally prores_ks. The code makes no GPU calls.

The raw negative alone uses 23,290,675,200 bytes. Allow about **30 GiB free** for a full build including the working audio, fields, encodes and previews. Leave several extra GiB for the editing master or repeated preview directories. The low-resolution test can run with much less storage.

```sh
git clone --single-branch --branch sky --depth 1 https://github.com/preetchangede/astra_motion_graphics_video.git
cd astra_motion_graphics_video
sudo apt-get install build-essential libembree-dev ffmpeg python3-venv
python3 -m venv build/env
. build/env/bin/activate
python3 -m pip install -r requirements.txt
make test
```

For a machine with just the Debian 13 amd64 Embree 4.3.3 runtime, `bash pipeline/headers.sh` retrieves and verifies the matching development package and extracts the headers locally. Omit that step with the development package installed.

During setup, [maps.py](../pipeline/maps.py) fetches five pinned reference layers from public GitHub repositories. The SHA-256 digests are in the source. The atlas builder processes them locally. The fonts, 64 individual notes, 33 recorded voice takes and all geometry generators are included in this branch. Rendering can proceed offline once these dependencies and layers are present.

## Timing and review

```sh
make boards
make sound
make workprint
```

* `build/boards.mp4` is the original moving storyboard at eight drawings per second, with guide sound.
* `build/mix.wav` and `build/instrumental.wav` are the narrated print and the music-and-effects print. `build/score.wav` is the score alone. All three are 24-bit PCM. `make album` writes lossless FLAC editions and an isolated effects mix. `make stems` exports the eleven individual session buses as aligned 24-bit FLACs in a ZIP. The buses precede the final automation, shared reverberation and mastering.
* `build/Screening.mp4` is a 960 × 540 review with the current mix. The editor uses finished frames where present and makes single exposures for the missing shots. This is a useful intermediate cut. It takes a while to make all 3,744 pictures from scratch.

Inspect a single transition much faster.

```sh
python3 pipeline/look.py -w 768 -s 2 -o inlet 69.50 69.875 70.00 70.25
python3 pipeline/render.py 1656 1728 --width 640 --samples 1
python3 pipeline/animatic.py --size 640 --start 1656 --end 1728 --output build/inlet.mp4
```

The first command makes a contact sheet and individual PNGs in `build/`. The next two make three seconds of picture and matching sound. Frame ranges include the first index and exclude the end. In the camera executable the time is sampled near the middle of each frame. The plotter takes seconds.

## Native render

```sh
make render
make share
make hevc
make verify
```

The [recipe](../pipeline/render.py) owns the exposure counts and shutter duration. Each pass averages subframes in linear light before a single grade. Four OpenMP threads share a frame. Scene ranges run in separate processes to release geometry and scratch buffers between cuts. Run on the local Linux filesystem. The renderer stores 1920 × 1080 RGB24 rasters in `build/negative/`, named `0000.rgb` through `3743.rgb`.

The driver writes a temporary file before renaming each complete frame. Repeating `make render` skips complete files. **After changing a shot, explicitly replace its cached frames.** For the last part of the solar move, for example, run the following.

```sh
make prepare
python3 pipeline/render.py 888 906 --force
python3 pipeline/look.py --cache build/negative -w 1920 -o revised 37.08 37.41 37.71 37.79
make share
```

After a change affecting every shot, run `python3 pipeline/render.py --force`. A different CPU instruction set, floating-point implementation, thread policy or encoder version can make small differences to pixels and compressed files. Each scene is driven by a fixed clock and seeded state.

## Deliverables

| Command | Output |
| --- | --- |
| `make share` | H.264 High MP4. Two stereo mixes, chapters and selectable English text |
| `make hevc` | HEVC Main 10 MP4 with the full mix, chapters and English text |
| `make master` | ProRes 422 HQ MOV with both 24-bit PCM mixes |
| `make archive` | Higher-rate H.264 MP4 at CRF 12 with both mixes |
| `make gallery` | Full-frame stills and a 13-second moving extract |
| `make scorecard` | Colour strip of the final negative and amplitude envelopes of the eleven session tracks |
| `make listen` | Local [listening room](listen.md) with four mixes, chapters, captions and a moving storyboard |
| `make review` | Time-coded contact sheets and per-frame change measurements from the H.264 movie |
| `make verify` | Full picture and audio decode of every delivered MP4 and MOV in `exports/` |

Use the standard H.264 file for broad compatibility. Switch the sound in VLC under **Audio → Audio Track**. The ProRes file is a local editing master. You can rebuild it from the same frames without re-running the renderer.

The public MP4 profiles use two passes and the same BT.709 conversion. The print is rendered to RGB24. The 10-bit encoders preserve additional precision in colour conversion. They cannot recover values lost to the 8-bit print. The 100 MiB check in the public encoder profiles is for single-file distribution in Git.

Use `python3 pipeline/encode.py --mux-only share` after changing sound alone, if `build/picture-share.mp4` is still present. The verifier expects the matching PCM prints and English caption file. It checks the frame clock, every presentation timestamp, chapter positions, subtitle round-trip, stereo sample rates, duration, integrated loudness and audio offsets at 14 anchors.

For an additional check on compression, run `python3 pipeline/fidelity.py exports/We-Gave-the-Sky-a-Mind-*.mp4` before removing the native frames. This decodes each movie against a fresh BT.709 conversion of its source. It writes per-frame structural similarity measurements and a chapter summary in `build/`. The metric can locate a shot worth inspecting. It cannot judge the composition or motion of that shot.

## Voice

`sound/lines.txt` holds onset, rate and copy for each take. Replaying the included takes needs no speech model. For new speech, install `requirements-voice.txt`, place the [Kokoro ONNX v1.0 files](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0) in `build/tts/` and run `python3 sound/read.py 12` to replace zero-based take 12. `all` replaces every take. The [recording script](../sound/read.py) includes the blend and trimming logic. Check the gap after the edited take before running `make sound` again.

| Optional model file | SHA-256 |
| --- | --- |
| kokoro-v1.0.onnx | `7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5` |
| voices-v1.0.bin | `bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d` |
