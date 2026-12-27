# rp2350-wideband-afr
software and 3d print files for my WideBand controller to WaveGuide project

## Classic boost gauge (v0.1.0 demo)

The boost gauge uses the same 480 x 480 RP2350-Touch-LCD-2.1
platform and classic theme as the v0.2.2 AFR gauge. It is a separate
firmware image; the AFR source and build script are unchanged.

- Analog positive-boost scale: 0-15 PSI, numbered every 3 PSI, ticks every 0.5 PSI.
- Signed digital gauge pressure (PSI relative to atmosphere). Below zero the
  needle rests at zero and the readout shows vacuum as negative PSI.
  Above 15 the needle rests at 15 and the readout continues to show the
  simulated pressure, with an OVER 15 status.
- Graduated numeral/tick colors follow the needle: green at the lower part of
  the dial, amber in the middle/upper portion and red near full scale.
  These are illustrative colors, not validated safe engine operating limits.
- Initial sweep, repeating vacuum/boost demo, tap to pause and long-press
  for brightness/dynamic color controls as on the AFR gauge.

### Build locally

Use your existing Pico SDK 2.2.0 and Waveshare demo source (same prerequisites
as the AFR build).

```bash
git fetch origin
git switch feature/boost-gauge
# Set PICO_SDK_PATH to your existing SDK 2.2.0 path if needed.
bash scripts/build-boost-demo.sh ~/github/RP2350-Touch-LCD-2.1
```

Output: `dist/rp2350-boost-v0.1.0-classic.uf2`.
The script copies the boost source into the vendor LVGL example (just like the
AFR script), enables the 48-point LVGL font, and uses a separate
`build-boost-classic` directory. Run the AFR script again before building AFR
to restore its source in the vendor tree. Do not build both concurrently
from the same vendor checkout.

### Sensor integration (future work; demo only for now)

Use a dedicated 3-3.5 bar absolute automotive MAP sensor connected to the
existing manifold-pressure line, downstream of the supercharger and throttle
as appropriate to the manifold layout. AEM 30-2130-50 (stainless steel,
0-50 PSIA) is a candidate; AEM 30-2131-50 is a lower-cost brass alternative.
The 0.5-4.5 V transfer function is nominally
`absolute_psi = 12.5 * (sensor_volts - 0.5)`. Subtract measured local
atmospheric pressure (e.g. verified key-on/engine-off reading) for gauge PSI.
A fixed 14.7 PSIA baseline is sea-level only.
The 50 PSIA sensor has approximately 35.3 PSI of positive range at sea level.
The display range is not the sensor range.

- Supply the sensor with clean regulated 5 V and a common signal reference.
- Do not connect the 5 V sensor signal directly to the RP2350 ADC. Use a
  suitably scaled and protected analog interface, verified against board
  pinout, ADC reference and automotive transient requirements.
- Keep the ECU MAP circuit independent. Verify sensor media compatibility,
  hose/fitting pressure rating, leak-free connection, and pressure calibration.
- Add live sampling, signal fault detection, atmospheric calibration and
  peak capture only after hardware is selected and validated. This build
  deliberately reads simulated data, not manifold pressure, and cannot be
  used for engine tuning, boost protection or nitrous control.

[AEM stainless sensor](https://www.aemelectronics.com/products/sensors/map_sensor/parts/30-2130-50) |
[AEM brass sensor](https://www.aemelectronics.com/products/sensors/map_sensor/parts/30-2131-50)
