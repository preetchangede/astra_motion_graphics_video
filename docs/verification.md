# Screening report

## Picture and sound

The two MP4s and the optional editing copy have 1,800 progressive frames, 30 frames per second, square pixels, 1920 × 1080 resolution and BT.709 color tags. Both streams start at zero and last exactly 60.000 seconds.

| Output | Video | Mean video rate | Audio | Integrated level | True peak |
| --- | --- | ---: | --- | ---: | ---: |
| Viewing MP4 | H.264 High, 4:2:0 | 7.86 Mb/s | AAC-LC | −13.8 LUFS | −1.9 dBTP |
| Master MP4 | HEVC Main 10, 4:2:0 | 12.77 Mb/s | AAC-LC | −13.8 LUFS | −1.9 dBTP |
| Local editing copy | ProRes 422 HQ | 201.09 Mb/s | PCM, 24-bit | −13.7 LUFS | −1.9 dBTP |

The renderer lights and composites in floating point. It caches the graded output as dithered 8-bit RGB. The HEVC and ProRes encodes use 10-bit YUV for the color conversion and compression. All three files are SDR. The ProRes copy is a build option and is separate from the GitHub archive.

## Time

[The delivery tests](../pipeline/verify.py) decode each file and check every display timestamp. They compare both audio channels against the 48 kHz print at fifteen cues spanning the fracture, slicing, routing, assembly, training and final collapse. The largest measured offset was zero samples.

| Frame | Time in seconds | Event |
| ---: | ---: | --- |
| 172 | 5.733 | Crystal breaks |
| 645 | 21.500 | Camera enters the wafer |
| 1,260 | 42.000 | The last physical room disappears |
| 1,590 | 53.000 | Silent cursor |
| 1,630 | 54.333 | First letter |
| 1,674 | 55.800 | Period in the greeting |
| 1,703 | 56.767 | Black |
| 1,716 | 57.200 | Title begins |

The AAC encodes contain a short guard for overlapping transform windows. FFmpeg decoded the last nonzero sample at index 2,543,615 in both MP4s, inside frame 1,589. The entire final seven seconds decode to zero on both channels. The editing copy's audio matches the reference WAV sample for sample.

## Compression

Comparisons use a reference made from each original RGB frame with the same color transform and chroma subsampling as the tested output. The table covers frames 24 through 1,589, excluding the opening darkness and the still end cards. The ProRes reference retains twice as many vertical chroma samples as the MP4 references.

| Output | Mean SSIM | Aggregate PSNR |
| --- | ---: | ---: |
| Viewing MP4 | 0.95946 | 38.12 dB |
| Master MP4 | 0.97623 | 41.67 dB |
| Local editing copy | 0.99477 | 47.91 dB |

The review concentrated on the crystal surface, crossing wafer edges, fine copper routes, the repeating rack pattern, fast digits and radial fibers. The H.264 viewing copy uses two passes and extra bit allocation around the densest motion. A single-pass test had lost the trails behind the digits.

## Reproduction

A clean checkout with the pinned Python packages regenerated identical coordinate data, text masks, 32-bit floating-point print and 24-bit WAV. Across 16 sampled full-size renders, the largest per-frame mean absolute RGB difference was below 0.006 on a 0–255 scale. The [build guide](build.md) describes the tests and the [production notes](production.md) show the shutter comparison.
