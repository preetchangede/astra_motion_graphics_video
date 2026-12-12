# The release prints

The two MP4s contain the same 3,744 pictures in the same order. Each starts at zero, lasts 156 seconds and runs at exactly 24 frames per second. Both use square pixels and the BT.709 colour matrix, primaries and transfer function. The grade is an eight-bit RGB print. The HEVC version uses ten bits for the conversion and storage of each video sample.

| | [H.264 High](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-1080p.mp4) | [HEVC Main 10](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-1080p-HEVC.mp4) |
| --- | ---: | ---: |
| Frame | 1920 × 1080 | 1920 × 1080 |
| File size in bytes | 102,368,684 | 100,885,016 |
| Mean video rate | 4.683 Mb/s | 4.845 Mb/s |
| Full mix | -14.74 LUFS | -14.74 LUFS |
| Music and effects | -14.78 LUFS | [Separate FLAC](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/We-Gave-the-Sky-a-Mind-Music-and-Effects.flac) |
| English captions | 33 | 33 |
| Named chapters | 15 | 15 |
| Mean frame SSIM | 0.9677 | 0.9748 |

## Checking the clock

The [playback test](../pipeline/verify.py) reads all presentation timestamps, decodes each movie to the end and checks the sound against the 24-bit studio mixes. Each picture spans exactly 2,000 audio samples per channel. Fourteen one-second windows distributed from the opening to the last chord showed **zero samples of relative offset** in each decoded audio track. This measures alignment after encoding. The [production notes](production.md) describe how the original sounds and gestures line up.

The captions were extracted from the MP4s and compared with the original times and text. The verifier checks all 15 chapter names and start times too. The independent FLAC decodes match the corresponding 24-bit WAV prints sample for sample.

## Finding difficult frames

The [comparison](../pipeline/fidelity.py) pairs each decoded picture with its own encoder input after conversion to the matching pixel format. Structural similarity is useful for locating details lost to compression, particularly moving tree crowns, fine conductors and mist. These numbers include all three image components. The different source formats make them unsuitable for ranking codecs.

| Chapter | H.264 mean | HEVC mean |
| --- | ---: | ---: |
| A room with no windows | 0.9770 | 0.9792 |
| A view | 0.9705 | 0.9758 |
| Stored sunlight | 0.9593 | 0.9704 |
| Earth’s shadow | 0.9865 | 0.9895 |
| Every watt | 0.9525 | 0.9670 |
| The last breath | 0.9749 | 0.9776 |
| A way out | 0.9580 | 0.9719 |
| Invisible light | 0.9640 | 0.9740 |
| Assembly | 0.9772 | 0.9828 |
| A single particle | 0.9870 | 0.9904 |
| Firefly | 0.9664 | 0.9741 |
| The relay | 0.9730 | 0.9786 |
| One thousand square kilometres | 0.9436 | 0.9529 |
| A few pixels | 0.9538 | 0.9611 |
| Hello, Earth. | 0.9993 | 0.9997 |


## File integrity

The [SHA-256 manifest](https://raw.githubusercontent.com/preetchangede/astra_motion_graphics_video/sky-v1.0/media/SHA256SUMS) lists the films, captions, audio, player and moving board. In the extracted release archive, run the check inside the `media` directory.

```sh
cd media
sha256sum -c SHA256SUMS
```

The MP4 digests are also recorded here.

```text
682d34a3f5afe86323329f5d3da69b114a4fbaba9e7a45ec706d6bb8eac47c04  We-Gave-the-Sky-a-Mind-1080p.mp4
2305558d8503dffc7fddd6d9d454f1ea3264f2e18f1048288f5c1c9f03f4adcf  We-Gave-the-Sky-a-Mind-1080p-HEVC.mp4
```
