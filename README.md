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

## Local firmware builds

### Prerequisites (Pop!_OS / Ubuntu)

Install the build tools if they are not already installed:

```bash
sudo apt update
sudo apt install -y git cmake ninja-build gcc-arm-none-eabi \
    libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib \
    libusb-1.0-0-dev
```

Use Raspberry Pi Pico SDK **2.2.0** (including its submodules).
If you do not already have that SDK, install it under your home directory:

```bash
mkdir -p ~/github
git clone --branch 2.2.0 --depth 1 --recurse-submodules \
    https://github.com/raspberrypi/pico-sdk.git ~/github/pico-sdk
```

Set the SDK path in your build shell, adjusting it if your SDK is elsewhere:

```bash
export PICO_SDK_PATH="$HOME/github/pico-sdk"
```

Download and extract the original [Waveshare RP2350-Touch-LCD-2.1 demo ZIP](https://files.waveshare.com/wiki/RP2350-Touch-LCD-2.1/RP2350-Touch-LCD-2.1.zip)
if not already present. These examples assume its extracted project directory
is `~/github/RP2350-Touch-LCD-2.1` (the directory containing `CMakeLists.txt`).

### Get the repository

If you have not already cloned it:

```bash
git clone https://github.com/nilesingalls/rp2350-wideband-afr.git ~/github/rp2350-wideband-afr
```

In subsequent examples, run commands from the checkout:

```bash
cd ~/github/rp2350-wideband-afr
git fetch origin
```

### Classic boost gauge (v0.1.0 demo)

```bash
git switch feature/boost-gauge
git pull --ff-only
bash scripts/build-boost-demo.sh ~/github/RP2350-Touch-LCD-2.1
```

Output: `dist/rp2350-boost-v0.1.0-classic.uf2`.

This initial boost firmware uses simulated readings only; it is not yet
connected to a live MAP sensor.

### Classic AFR gauge (v0.2.2)

```bash
git switch feature/del-sol-classic
git pull --ff-only
bash scripts/build-demo.sh ~/github/RP2350-Touch-LCD-2.1
```

Output: `dist/rp2350-wideband-afr-v0.2.2-del-sol-classic.uf2`.

### Flashing and build notes

- To flash the gauge, enter the board's BOOTSEL USB mass-storage mode
  using its BOOT/RESET controls (see the Waveshare board instructions),
  then copy the appropriate UF2 from `dist/` onto the USB boot drive.
- The scripts replace the vendor LVGL example source and enable the
  Montserrat 48 font in the vendor configuration. Each script copies in
  its own gauge source before building, so the same vendor checkout can
  be reused sequentially.
- AFR and boost use distinct build directories (`build-afr-classic` and
  `build-boost-classic` respectively). Do not build both concurrently
  against the same vendor source tree.
- If your SDK or Waveshare demo is stored elsewhere, adjust the paths.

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
