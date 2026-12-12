# What would it take?

Firefly is an imagined computer with a solar collector about 105 metres from tip to tip. Its purpose in the story is to read images that already originate in orbit. Each on-screen number belongs to a specific example. The arithmetic lives in [mission.py](../pipeline/mission.py) and runs before the renderer starts.

![An idealised orbit in and out of shadow](stills/orbit.jpg)

## A day in 96 minutes

Assume a circular orbit at 600 km, a spherical Earth of radius 6,371 km and a gravitational parameter of 398,600.4418 km³/s². The orbital radius is 6,971 km. A Keplerian orbit has speed `sqrt(μ / r)` and period `2π sqrt(r³ / μ)`. That gives **7.56 km/s** and **96.54 minutes**.

For the long eclipse drawn here, the orbit plane contains the Earth–Sun line. Approximate the shadow as a cylinder. Its half-angle at Earth’s centre is `asin(R / r)`. Divide that angle by π and multiply by the period for **35.43 minutes of darkness**. The shadow interval varies with the plane of the orbit and the season. Some geometries have no eclipse.

## The missing silicon

Forty leaves have about 4.63 × 13.5 m of active cells each. The film rounds the total to a quarter of a hectare. Assume 1,361 watts of incident sunlight per square metre and 30% conversion, with cells square to the Sun.

| Question | Ideal calculation | Answer |
| --- | --- | --- |
| How much can the pictured wing collect? | 2,500 m² × 1,361 W/m² × 0.30 | **1.021 MW peak** |
| How much energy would a 1 MW load draw in shadow? | 1,000 kW × 2,125.6 s / 3,600 | **590 kWh** |
| What average load could that wing sustain over this orbit? | 1.021 MW × 0.633 | **646 kW** |
| What array could sustain 1 MW and recharge an ideal battery? | 1,000,000 W / (1,361 W/m² × 0.30 × 0.633) | **3,869 m²** |

The moment that reads **1 MW / PEAK** matters. A battery shifts the energy in time. It cannot make up the shortfall over a whole orbit. A real spacecraft would have to enlarge the collector, reduce the load or schedule some work for daylight. Storage losses, ageing, packing, temperature and off-pointing would raise the required area. The 590 kWh figure represents usable energy drawn during eclipse, before battery margins.

## Where the heat goes

A fan can move gas inside a pressurised box. At the spacecraft boundary, the surrounding vacuum leaves very little matter to carry energy away by convection. The cooling loop in the film conducts heat from the chips to a liquid, pumps it to a panel, and ultimately rejects it as infrared radiation.

![A spiral of coolant before the hot side of the plate](stills/liquid.jpg)

At 320 K, about 47 °C, an ideal surface with emissivity 0.90 facing cold space radiates `εσT⁴ ≈ 535 W/m²`. Rejecting 1 MW calls for **1,869 m² of emitting surface**, displayed as 1,870 m². Both sides can count if both see cold space. The four separate radiator banks illustrate this distinction. Direct Sun, reflected sunlight, Earth’s infrared, shadows, pump power, temperature gradients, plumbing and unavailable area all change an actual design. The warm coloured lines are a visual translation of heat and radiation.

## The cost of a bit

An energetic particle can produce enough charge in a circuit to upset a stored value. The three cells show a single incorrect copy being outvoted. Practical spacecraft also need error correction, memory scrubbing, radiation qualification, redundancy and protection against failures with common causes. This example handles one upset in three independent copies.

## When a small answer helps

![The orbital computer and an imager joined by a chord](stills/link.jpg)

A sensor with a direct view of the computer might send it observations over an optical link. An inference system could compare thermal images and prioritise a compact alert for downlink. Imagine a square 1,000 km² area sampled every 10 metres. A single uncompressed 16-bit band would contain about ten million samples or 20 MB. A time, position and confidence estimate could fit in tens of bytes. Operators would still need image evidence, context and a way to check false alarms.

The forest, hot pixels, smoke, alert and coordinates are illustrative. The camera travels freely between views at different scales. The scene makes no claim that an existing satellite can provide that particular resolution, band and one-minute revisit time. Light travel is stretched for visibility. In practice, link availability, precision pointing, weather at ground stations, sensor calibration and observation cadence often dominate the time to an alert.

This is a use case for **processing close to the sensor**. A smaller processor on the imager itself may be the better answer. Launch mass and price, maintenance, orbital debris, end-of-life disposal and the value of a shared orbital facility remain open questions. The film asks the machine to earn its view.
