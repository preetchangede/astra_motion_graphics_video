"""Shared physical quantities. Equatorial circular orbit, no beta angle, cylindrical shadow.
The flow and thermal model is intentionally a sizing example rather than flight hardware."""

from pathlib import Path
import math, json

pi = math.pi
earth = 6371.0
radius = earth + 600.0
gm = 398600.4418
period = math.tau * math.sqrt(radius**3 / gm)
alpha = math.asin(earth / radius)
dark = alpha / pi * period
flux = 1361.0
area = 2500.0
eta = 0.30
draw = 1.0e6
peak = area * eta * flux
floor = draw * dark / 3600 / 1.0e6
cell_capacity = draw / (eta * flux * (1 - dark / period))
sigma = 5.670374419e-8
emissivity = 0.90
T = 320
emitter = draw / (sigma * emissivity * T**4)
lit = 1 - dark / period
# The diagram begins 0.62 of a radian past local noon.
facts = dict(
    period_s=period,
    speed_km_per_s=math.sqrt(gm / radius),
    radius_km=radius,
    occulted_half_angle=alpha,
    shadow_s=dark,
    energy_MWh=floor,
    solar_peak_MW=peak / 1e6,
    continuous_area_m2=cell_capacity,
    heat_loss_W_m2=draw / emitter,
    radiating_m2=emitter,
)
if __name__ == "__main__":
    Path("build").mkdir(exist_ok=True)
    Path("build/sizing.json").write_text(json.dumps(facts, indent=2))
    Path("build/orbit.h").write_text(
        "#pragma once\nnamespace mission {\n"
        + "".join(f"constexpr float {key} = {v:.9f}f;\n" for key, v in facts.items())
        + "}\n"
    )
    print(facts)
