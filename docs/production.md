# Giving the machine a point of view

The machine finished [the previous film](https://github.com/preetchangede/astra_motion_graphics_video/releases/tag/rocks-v1.0) by typing two words. It could write the name of the world before it had ever seen it. That small contradiction became the voice of this film.

## The same mark at every scale

![A server lamp becomes a field of city lights](stills/cities.jpg)

The cursor, a server status light, a sunlit contact, a warm pixel and the full stop of the title all share a narrow family of yellows. The first shot moves close enough to a white caret that it fills the height of an amber indicator. When the room opens, the indicators give way to the gold of cities at night.

The [moving boards](../pipeline/sketch.py) set the intervals before final animation. On the finished timeline, [scene setup](../src/film.cpp) builds the world at an exact subframe time. [The compositor](../src/post.h) combines it with lens and atmospheric passes. Computer type is rasterised from the two original fonts at four times the final linear resolution and sampled back through the moving camera.

| Film clock | Handoff |
| --- | --- |
| 00:25 | The glare over Earth’s limb covers the projection change. A texture with two velocity channels convects across a sphere under strands of plasma. |
| 00:32 | Vertical filaments shutter the Sun. They have the spacing of the edge-on folds of a photovoltaic wing. |
| 00:37 | The wing tips towards the Sun. An exponential camera move takes us down to a leaf. Its local origin becomes a point on the full four-wing assembly. |
| 00:52 | A line crosses the shadow diagram, brightens and turns into a copper conductor leading to a die. A heat kernel diffuses a shifting source over 80 blocks. |
| 01:00 | The blades of a fan start life as thirteen families of hot charge paths. Both images use the same curved blade profile. |
| 01:10 | The centre of the bearing fills with blue. The inlet in a liquid cooling plate takes its place. |
| 01:23 | Strands of radiant heat leave the panel. Their envelope wraps around the cylinder of a removable compute module. |
| 01:38 | A status strip separates into individual points of light. One bit changes. The other two copies carry the vote. |
| 01:44 | The dot inside a zero becomes a pin of light inside a thirteen-leaf optical aperture. Pulling away reveals the complete machine for the first time. |
| 02:04 | Beam samples acquire the actual elevations of the terrain. The land appears underneath its own moving contours. |
| 02:24 | The depth of the forest determines how its samples fold into a message. The last point of the message becomes the cursor again. |

## Four cores

The renderer builds triangle meshes in metres where the pieces fit together. It switches to local coordinates for the much smaller components. Embree tests rays against the geometry. Code specific to each material shades the intersection, including anisotropic foil, coated glass, contact fingers and the radiator’s fine tube relief. Shadows, reflections, local occlusion and a depth-aware lens give the components weight.

The planet is an analytic sphere with separate mips for geographic colour, relief, city light and clouds. [The shader](../src/planet.h) displaces cloud shadows according to the solar direction. At the other end of the scale, the die uses 96 time slices of a 512 × 512 heat field. These are visual models.

![A mountain basin lit through the early haze](stills/forest.jpg)

Four nested grids range from 64 m to 1 m spacing. The forest uses 20 branching tree prototypes and instance arrays. There are **391,003 conifers** in the wide view. The near pass adds 677 saplings and limits the height of a few leaders along the camera path. The final composition represents about 770 million instanced triangles. The memory cost largely follows the prototypes and transforms.

Light is integrated through the mist using the shadow heights of the ridges and crowns. The [smoke](../src/plume.h) has a separate 208 × 164 × 220 density volume at quarter-metre spacing. One pass integrates incoming sunlight through this volume. A second pass follows the camera rays. The full-resolution depth buffer handles the fine edges where branches cover the smoke. The instrument colours and heat signature are authored for the shot.

![Smoke lit from above and sparks caught between two out-of-focus trees](stills/embers.jpg)

The 3,744 frames use 18,788 exposures. Most combine light sampled at slightly different times and pixel offsets. The fast fold into the message uses eleven. After integration, the print gets a multi-scale glow, a restrained warm halo, lens dispersion, a highlight shoulder and grain.

![Camera samples leave the branches and collapse into one point](stills/fold.jpg)

## A Room with a View

The five notes F♯, C♯, G♯, A and C♯ connect the score to the first film. The opening spaces them out, the assembly repeats them in displaced groups and the station reveal gives the phrase to the strings, horn and piano.

* At **01:05.125**, as the last particles pass the fan, the dry instruments, air and reverberation all stop. The motor still turns. The voice returns in that empty space.
* At **01:42.188**, one out-of-time impact interrupts the run of tiny contacts. The corrected bit and optical iris share the same ringing tail.
* At **01:51.042**, the glint travels across the right wing. It lands on the last note of a seven-note harp turn.
* At **02:04**, nine traverses of the elevation field shape the resonators and filtered air. The terrain enters the soundtrack before it is fully visible.
* At **02:15.625**, the warm pixels trigger a muted double impulse. The two synthetic whistles heard earlier were modelled after a thrush. Here the camera moves close enough to hear the crackle of individual cinders.
* At **02:25.375**, the stereo width and pitch range of a grain cloud collapse to a small contact at the centre. The terminal keeps the original typing rhythm.

The [music](../sound/score.py) goes through six buses. The [sound effects](../sound/foley.py) use four more. The [mix](../sound/mix.py) applies dialogue-sensitive gain and a small reduction in the speech band. The alternate music-and-effects track has its own undipped master.


### Reading the score

![Timeline of rendered colours, voice, six instruments and four sound-effects groups](score.png)

Each column covers two frames of picture and 4,000 stereo samples. The strip preserves the vertical arrangement of colour in the second frame of each pair. The brighter core of each waveform shows its root mean square level. The fainter edge follows the peak. Each row has its own scale so even the small transients are legible.

The shaded interval after the fan shows the gap between the air disappearing and the liquid entering. The only sound in the middle of that space is the machine speaking. These traces come from eleven session buses with the fan mute applied. Shared reverberation, speech ducking and final limiting happen separately. [Regenerate the chart](../pipeline/scorecard.py) with `make scorecard`.
