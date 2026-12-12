# Rebuilding the film

The scene, camera, light rig, edit and composite live in code. Render from the repository root. A build uses local CPU threads. No model downloads, GPU, plug-ins, stock plates or system fonts are required.

## Workstation

The production machine ran Debian 13 on x86-64 with four CPU cores available to the job and 32 GiB of RAM. The tested toolchain was GCC 14.2, Embree 4.3.3, Python 3.12, the three Python packages in [requirements.txt](../requirements.txt), and FFmpeg 7.1.5 with libx264, 10-bit libx265, prores_ks and AAC.

Reserve at least 16 GiB of free storage for the frames, audio, review files and MP4s. Allow 22 GiB if also making ProRes intermediates or stems. Storage grows with each extra preview directory. The 1,800 raw RGB frames occupy exactly 11,197,440,000 bytes.

```sh
git clone --single-branch --branch we-taught-rocks --depth 1 https://github.com/preetchangede/astra_motion_graphics_video.git
cd astra_motion_graphics_video
sudo apt-get install build-essential libembree-dev ffmpeg python3-venv
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements.txt
make test
```

When the machine already has the **Debian 13 amd64 Embree 4.3.3 runtime** but lacks headers, `bash pipeline/headers.sh` downloads the corresponding Debian package, checks its SHA-256 digest and unpacks just the headers into `build/include`. The standard development package above already provides them.

`make test` compiles the renderer, trains the coordinate model, prepares type and renders 19 small tests. The first and the intervening black hold should be fully black. The other tests check that the scenes contain visible detail. The Makefile sets a four-thread OpenMP default and a passive wait policy. The Embree device also requests four worker threads.

## From boards to picture

```sh
make boards
python3 pipeline/render.py 1230 1320 --width 640 --samples 1
ffmpeg -v error -y -f image2 -video_size 640x360 -pixel_format rgb24 -framerate 30 \
  -start_number 1230 -c:v rawvideo -i 'build/test-640/%04d.rgb' \
  -frames:v 90 -c:v libx264 -crf 16 -pix_fmt yuv420p build/turn.mp4
```

`build/boards.mp4` is the moving storyboard with a temporary guide track. `build/turn.mp4` previews the three-second handoff between the server indicators and the number planes. Its one exposure per frame is useful for timing. The finished shot integrates up to 26 exposures.

| Example | Result |
| --- | --- |
| `python3 pipeline/render.py 162 163` | One native exposure stack, written to `build/negative/0162.rgb` |
| `python3 pipeline/render.py 405 540 --width 960 --samples 2 --step 6` | A sparse wafer study in `build/test-960` |
| `python3 pipeline/render.py 1240 1438 --force` | Replace a selected range after changing the network shot |
| `make render` | Fill the entire negative, skipping complete frames |

The start is inclusive and the end exclusive. Widths must be multiples of 16. Use `--dest` for independent preview variants. `--samples` explicitly selects the preview path, even at 1920. Each frame is written to a partial file and renamed once complete. **The cache checks file size only.** Use `--force` after changing a shot, the sampling plan or an asset. Run `make prepare` first after a source edit. A rebuilt executable can render any frame without playing the preceding frames.

## Score and master

The fastest route to both MP4s is `make release`. It renders, scores, encodes and verifies locally. Publishing is separate. To work in stages, run the following.

```sh
make render
make music
make encode
make verify
```

The score uses the checked-in light measurements. After changing the picture, regenerate the measurements before making a new mix.

```sh
make review
python3 sound/light.py
make music
make encode
```

If you only changed the mix and the existing `build/image-*.mp4` files still contain the current pictures, `python3 pipeline/encode.py share master --mux-only` skips video compression.

```sh
make prores
make gallery
make stems
```

- `make prores` makes a ProRes 422 HQ MOV with 24-bit stereo PCM. It is a large editing copy.
- `make gallery` regenerates the 15 stills, animated WebP loop, storyboard comparison, shutter study and annotated score chart. Both the negative and the score must be available.
- `make stems` creates `exports/Cut-Carrier-Stems.zip` with [eight isolated tracks](stems.md) and a CSV of edit markers. Each 24-bit FLAC is decoded and compared with the floating-point source. The maximum permitted difference is one 24-bit quantization step.
- `python3 sound/score.py --stems` writes eight 48 kHz float WAVs to `build/stem-*.wav`. The seven instrument groups and spatial return are printed before stereo-width control, mastering, dynamics and the final mute. Their raw sum will differ from the print. The complete score is in `build/print.wav`. `make music` exports a 24-bit WAV.
- Set `MIX_ROOT`, `MIX_HARMONY`, `MIX_VOICE`, `MIX_GLASS`, `MIX_BODY`, `MIX_DETAIL`, `MIX_AIR`, `MIX_SPACE` or `MIX_TRIM` to override a linear mix gain. Use `make -B music` to force the mix to rebuild after changing the environment. Defaults are in [console.py](../sound/console.py). The voice bus contains pitched instruments.

## Quality control

```sh
python3 pipeline/review.py exports/We-Taught-Rocks-to-Think-1080p-Master.mp4 --dest build/review-master
python3 pipeline/compare.py exports/We-Taught-Rocks-to-Think-1080p-Master.mp4
python3 pipeline/verify.py exports/We-Taught-Rocks-to-Think-ProRes-HQ.mov
```

`review.py` decodes 1,800 frames and writes eighteen sheets, a thumbnail array, exposure statistics and a list of discontinuities worth checking. Inspect rows left to right. The full cut contains deliberate abrupt changes at fracture, contact closure, the blink and the title.

`compare.py` needs the RGB negative. It uses the same RGB-to-YUV conversion as the relevant codec and records SSIM and PSNR for each frame. Inspect the frame numbers with the largest losses at 100% scale. The flat black sections lift the overall scores, so the moving section is also measured separately.

`verify.py` checks both stream durations, every presentation timestamp, the color tags, audio format, integrated loudness, true peak, the last active sample and the silent tail. With a reference score it also cross-correlates both channels at 15 cues. The picture clock starts at zero. Video ends at frame 1,800 exclusive. A 60-second AAC track may decode an extra 512 zero-valued padding samples with FFmpeg. The MP4 edit duration remains exactly 60 seconds.

For integrity checks of the published files, download the release archive and run these commands from its extracted root.

```sh
(cd media && sha256sum -c SHA256SUMS)
python3 pipeline/verify.py media/*.mp4 --reference media/We-Taught-Rocks-to-Think-Score.wav
```

Seeds, fonts, shot boundaries and the score are fixed. CPU instruction sets, compiler flags, BLAS and codec versions can change the last few bits of a rebuild. Use the published checksums for downloads and the frame and audio tests for rerenders.
