# Cut / Carrier

Eight stereo tracks for *We Taught Rocks to Think.* Every file begins at the first frame of the film and runs for exactly 60 seconds. Import the FLAC files into a 48 kHz session aligned at zero. Keep each pair in stereo. Use 30 fps non-drop-frame timecode.

| Track | Material |
| --- | --- |
| 01 · Root | The low pitched foundation, pulse and sub-bass |
| 02 · Harmony | Bowed metal, slowly separating partials and sustained chords |
| 03 · Voice | Pitched reeds, strings and electronic figures. All instrumental. |
| 04 · Glass | Quartz, the cut sequence and resonances excited by the light in the film |
| 05 · Body | The fracture, pressure transients and mechanical impacts |
| 06 · Detail | Latches, small splinters, relays and electrical ticks |
| 07 · Air | Moving grit, friction, induction and the air displaced by the rotors |
| 08 · Space | The combined return from the short chamber and long diffuse field |

The fader balances are printed into each bus. Start at unity gain, group the tracks and lower the group to give the sum headroom. The tracks retain natural decays for editing. In the film, a 20 ms smooth fade reaches full mute at **53.000 seconds**. Leave the master muted through the final card. See `Markers.csv` for zero-based frame numbers, stereo sample positions and timecodes.

The stems precede the master-bus high-pass filter, width automation, tone shaping, shared dynamics and final mute. The standalone score WAV is the reference for the finished mix. Import it on a separate muted track and solo it to compare.

These files use 24-bit FLAC. The production code also prints 32-bit floating-point WAV stems with `python3 sound/score.py --stems`. Run `make stems` from the repository root to rebuild and test this archive.
