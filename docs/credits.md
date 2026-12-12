# Source notes

*We Gave the Sky a Mind.* is an original work of speculative animation, made with AI assistance in the [Astra Motion Graphics Video](https://github.com/preetchangede/astra_motion_graphics_video) project. The programme, camera paths, geometry, terrain, particle choreography, dialogue, music and effects are specific to this film.

## Image

The nocturnal lights and day colours of Earth come from the [three-globe example images](https://github.com/vasturiano/three-globe/tree/fe672d0d5cd1c501966e64eeb8014c3e1374ed76/example/img). The elevation, ocean mask and cloud references come from [Bjørn Sandvik’s WebGL Earth project](https://github.com/turban/webgl-earth/tree/7a97cb3f7ed917540d13959ad904e0116a7bffd8/images). Acknowledgements to NASA Earth Observatory and Visible Earth, including the Blue Marble work of Reto Stöckli, NASA Goddard Space Flight Center, the Earth at Night imagery teams and the [planet texture work of James Hastings-Trew](https://planetpixelemporium.com/earth.html). The fetched layers are reference maps for a synthetic globe. The [pinned downloads](../pipeline/maps.py) identify the actual files used. The maps stay outside this source archive. Check each upstream source before separate reuse.

The [atlas](../pipeline/atlas.py) isolates emissive city lights, moderates bathymetric colour, warps the cloud layer and filters the results for changing image scale. The solar close-up and the final mountain landscape use their own generated fields. Every forest shot depicts invented terrain. Any resemblance to an actual event or site is incidental.

The title uses [Space Grotesk](https://github.com/floriankarsten/space-grotesk). The terminal and instrument lettering use [IBM Plex Mono](https://github.com/IBM/plex). Both use the SIL Open Font License 1.1. Their notices are in [art/type](../art/type).

## Music and voice

The score was sequenced and mixed in Python, note by note. Acoustic sources are single notes of the **Versilian Studios Chamber Orchestra 2 Community Edition**, by Sam Gossner and contributors, released under [CC0 1.0](../art/ensemble/CC0.txt). The [recording list](../art/ensemble/notes.txt) and [retrieval script](../pipeline/ensemble.py) identify the source of each FLAC. Sustain loops, tuning, attack, dynamics, panning, short reflections, late decay and electronic voices are in [studio.py](../sound/studio.py).

The narrator is synthetic. [Kokoro 82M](https://huggingface.co/hexgrad/Kokoro-82M), run locally with [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx), rendered 33 separate English takes. The style vector blends af_heart, af_nicole and af_bella at 56%, 34% and 10%. The recordings are supplied along with the script. The models remain external. There is no sampled music bed, field-recording library or stock film footage.

## Tools and technical reading

* [Embree](https://github.com/RenderKit/embree) handles CPU ray intersections. OpenMP divides scanlines among threads. [FFmpeg](https://ffmpeg.org/) encodes and decodes the final prints.
* [NASA Small Spacecraft Technology](https://www.nasa.gov/smallsat-institute/sst-soa/) covers the electrical power, thermal control and communications subsystems that motivate the engineering scenes.
* [NASA Earth Observatory](https://earthobservatory.nasa.gov/) and [NASA FIRMS](https://firms.modaps.eosdis.nasa.gov/) give real examples of Earth observation and thermal anomaly products. No live fire data is used.
* [NIST fundamental constants](https://physics.nist.gov/cuu/Constants/) include the Stefan–Boltzmann constant used for the radiator estimate.

Third-party components retain their respective terms. The film is independent of the named institutions and software projects.
