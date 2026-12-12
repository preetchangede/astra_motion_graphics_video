# A line through the film

![Four pairs of moving boards and finished frames, showing the quartz, wafers, corridor and iris](boards.jpg)

*The same four frames from the moving storyboard and the finished picture. Left to right, frames 162, 450, 1,215 and 1,558.*

The first decision was to keep one mark alive for a minute. A hairline crack in a grain of sand becomes a cutting plane, a path for current and a cursor. The mark changes what it can do every time it changes material.

The [original treatment](treatment.md) maps the beats and references. The [moving boards](../pipeline/boards.py) put those beats against a guide track before any glass, metal or circuitry was lit. The final geometry and the music share the same zero-based clock. One frame is 1,600 stereo sample pairs.

## 00–08 · The flaw

[![The crystalline surface opens along a hot internal fracture](stills/mineral.jpg)](stills/mineral.jpg)

In the opening, the camera is close enough that there is no reliable horizon. A narrow studio light first catches an edge. The wider reflection reveals the grain. The internal cut then moves across the object's own coordinates, so it stays attached to the facets as they turn.

[The crystal](../src/mineral.h) is a convex solid with a weathered optical surface. Refracted rays travel through the interior and may meet up to five surfaces before exiting. For the break at frame 172, half-space clipping divides the parent into 103 Voronoi regions. Each daughter inherits a piece of the parent's exterior. Another 2,860 pieces of faceted grit and 24,700 small particles extend the break beyond the frame.

[![Quartz pieces in flight after the fracture](stills/rupture.jpg)](stills/rupture.jpg)

## 08–18 · Drawing the cylinder

| [![Hot meniscus at the base of the silicon boule](stills/boule.jpg)](stills/boule.jpg) | [![Twenty-six reflective wafers bend into an arc](stills/wafers.jpg)](stills/wafers.jpg) |
| --- | --- |
| Frame 350 · Drawing the boule | Frame 450 · Separating the wafers |

The departing shards acquire a common rotation. The axis of that motion becomes the center of a [liquid surface](../src/silicon.h) with a wake and two families of ripples. As the crystal rises, the light moves out of the fluid and into reflected strips on the metal. Twenty-six offset cuts release a fan of discs. The score uses the cut-time equation to place each blade sound.

This is a visual compression of manufacturing. Production silicon requires chemical reduction and purification between quartz and the melt. The film omits those operations. The wafer thickness, color and layer spacing are exaggerated for visibility.

## 18–30 · Finding a way inside

[![A light sweep reveals individual dies on the silicon surface](stills/lithography.jpg)](stills/lithography.jpg)

A bright reflection advances across the [wafer](../src/surfaces.h). The camera follows a street separating the dies until it is wide enough to enter. The next four levels change the direction of the wiring. Successive parallax changes give a sense of falling past actual surfaces. Closer to the substrate, the shot turns sideways to watch [gates and contacts](../src/fab.h) rise in groups.

| [![Contacts beneath copper bridges](stills/contacts.jpg)](stills/contacts.jpg) | [![Blue light travelling through copper conductors](stills/routes.jpg)](stills/routes.jpg) |
| --- | --- |
| Frame 799 · Contacts | Frame 850 · The first current |

At the far end of the ascent, individual conductors become smaller than a pixel. The renderer traces a periodic area of the same wiring onto a 768-square floating-point texture and builds filtered versions in linear light. That [change of representation](../src/logic.h) carries the view through a 16,000-fold scale change. The repeated texture suggests billions of devices while keeping the number of individual 3D objects manageable.

## 30–42 · The room inside the chip

| [![A spectrum crosses the processor die](stills/die.jpg)](stills/die.jpg) | [![Separated layers of the processor package](stills/package.jpg)](stills/package.jpg) |
| --- | --- |
| Frame 976 · Die | Frame 1,007 · Package |

The circuit field resolves into a [processor](../src/compute.h). The package, interposer, pin arrays and memory stacks move on staggered trajectories. The camera then passes between cooling fins as the heat pipes and two eleven-bladed rotors close over the board. The [accelerator](../src/card.h) is an original design.

[![A machined enclosure and two rotors over a dense array of heat fins](stills/accelerator.jpg)](stills/accelerator.jpg)

For the pullback, the code traces three projections of the detailed model. These become the top, front and side materials of the distant devices. Perspective and the edges of each body still come from 3D geometry. Columns turn into [cabinets](../src/fleet.h) as the gaps become a corridor. Two fronts of light travel in opposite directions. A secondary ray provides the floor reflection.

[![Indicator lights moving down the length of the server aisle](stills/corridor.jpg)](stills/corridor.jpg)

## 42–53 · Learning a shape

The signal leaves its physical mounts in the aisle. Each moving point has a destination in one of ten 28 × 17 planes. The camera passes close enough to read individual binary digits, then the planes turn, deform into a trefoil and open into a network.

[![Two shutter treatments of the same fast digit movement](shutter.png)](shutter.png)

*Frame 1,267 at native scale. The four-exposure test on the left made fast digits appear several times. On the right, 26 samples and a tapered shutter retain the stroke while tracing its direction.*

| [![Ten planes of binary digits](stills/matrix.jpg)](stills/matrix.jpg) | [![Signals bending into a trefoil](stills/knot.jpg)](stills/knot.jpg) |
| --- | --- |
| Frame 1,315 · The stack in perspective | Frame 1,393 · Trefoil |

The animation uses [a small network trained from scratch](../pipeline/learn.py). Twenty input features encode the angular, radial and depth coordinates. Two tanh layers with 32 and 24 units predict three spatial coordinates. Adam learns the curved surface of an iris from a procedurally specified target. The model reaches a mean squared error of about 0.000665 after 320 updates on this machine.

The renderer reads 48 saved states, each with 47,600 predicted positions and 768 hidden-layer weights. The [drawing system](../src/neural.h) uses the predictions and strengths of the connections to move from disorder to the circular pattern. The training task is deliberately small and geometric. The terminal greeting is typeset separately.

[![A web of learned connections just before resolving into a circle](stills/learning.jpg)](stills/learning.jpg)

The finished [iris](../src/iris.h) combines a periodic 4,096 × 832 texture, 2,160 fiber bundles and a corona of 13,163 particles. Inside it, the renderer traces the original grain a second time through a curved optical surface. The fracture is still advancing. The whole aperture turns edge-on, leaving a single vertical stroke.

[![The original mineral reflected in a blue and gold iris](stills/iris.jpg)](stills/iris.jpg)

## 53–60 · The answer

The pupil closes into the cursor at frame 1,590. The first glyph appears at 1,630. A short hold on black separates the reply from the title at 1,716. The period is the last amber point. [IBM Plex Mono and Space Grotesk](../art/type) are rasterized at four times the target scale. The [title renderer](../src/type.h) advances the cursor by measured glyph positions.

## Cut / Carrier

[![Per-frame light measurements and stereo waveform under six shots](score.png)](score.png)

The original [score](../sound/score.py) begins with a five-note cell, F♯–C♯–G♯–A–C♯. In the crystal, the upper partials pull away from integer ratios. As the assembly gains precision, the notes reappear in shorter interlocking patterns. The last harmonic change lifts A to A♯. Shortly before the stop, the stereo field collapses with the aperture.

The middle strip shows the picture reduced to twelve columns of light. Each horizontal pixel represents one frame. [The measurement pass](../sound/light.py) computes brightness, warm light and cool light in each column. The [optical instrument](../sound/materials.py) turns those values and their rates of change into amplitudes for twelve pitched voices. The lower plot shows left and right peak magnitudes around the center line, with the brighter region indicating RMS.

The [mix](../sound/console.py) combines seven instrument groups and a stereo reflection return. The low end narrows below 115 Hz. Shared gain control protects transients and stereo placement. The lossless print reaches zero at sample 2,544,000. AAC needs a short guard against overlap from the last transform block. Its last audible frame remains 1,589. Both formats stay silent until the end.

[Return to the film](../README.md) · [Rebuild the project](build.md)
