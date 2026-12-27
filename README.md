# rp2350-wideband-afr
software and 3d print files for my WideBand controller to WaveGuide project

## Local firmware builds

The two classic gauge builds are maintained on separate branches:

- [Classic AFR](https://github.com/nilesingalls/rp2350-wideband-afr/tree/feature/del-sol-classic)
- [Classic boost](https://github.com/nilesingalls/rp2350-wideband-afr/tree/feature/boost-gauge)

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

### Classic AFR gauge (v0.2.2)

```bash
git switch feature/del-sol-classic
git pull --ff-only
bash scripts/build-demo.sh ~/github/RP2350-Touch-LCD-2.1
```

Output: `dist/rp2350-wideband-afr-v0.2.2-del-sol-classic.uf2`.

### Classic boost gauge (v0.1.0 demo)

```bash
git switch feature/boost-gauge
git pull --ff-only
bash scripts/build-boost-demo.sh ~/github/RP2350-Touch-LCD-2.1
```

Output: `dist/rp2350-boost-v0.1.0-classic.uf2`.

This initial boost firmware uses simulated readings only; it is not yet
connected to a live MAP sensor.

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
