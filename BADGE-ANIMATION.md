# Del Sol chrome badge animation

Shared by both the AFR classic and boost classic demos. The two emblems are
smooth, beveled virtual 3D chrome models based on the supplied photo reference.
A fixed virtual lighting environment, including a large light behind/above
the viewer, is reflected in the metal as the badge turns. The host renderer
uses perspective, rounded cross-sections, normals and supersampled edges.

## Behavior

- Power-on: Honda to Acura in 5 seconds (one 180-degree flip), then the existing
  gauge needle sweep begins. The startup duration includes brief face holds.
- Shutdown: continuous left-to-right rotation at constant angular speed; Honda
  to Acura in 5 seconds and Acura to Honda in the **same direction** over the
  next 5 seconds. The 200 unique frames repeat seamlessly, without reversing or
  duplicating either endpoint. Default 30 seconds is three full rotations.
- Long-press the gauge to open settings. Startup is adjustable from 0–15 seconds
  and shutdown from 0–120 seconds; zero disables the relevant animation.
  Runtime changes are in RAM only and reset to the compiled defaults on reboot.
- "Shutdown test" shows the shutdown animation and returns to the gauge when
  it finishes. Tap the badge during the test to cancel early.
- Startup duration controls the speed of its single flip; shutdown duration
  controls how long the repeating animation runs. The shutdown flip interval
  is independent and defaults to 5000 ms.
- To change power-on defaults, edit BADGE_STARTUP_SECONDS, BADGE_SHUTDOWN_SECONDS,
  or BADGE_FLIP_MS in firmware/src/badge_timing.h before building.

## Ignition-off integration (future hardware step)

The demo does not monitor a specific ignition GPIO or control retained power.
Do not wire vehicle 12 V directly to the microcontroller. Use a suitable
automotive protected ignition-sense circuit and a fused, protected power
supply with retained power for the selected shutdown duration. The real
shutdown path can be wired to a debounced ignition-off event in the main
LVGL thread via badge_start_shutdown(). The overlay goes black at the end;
badge_shutdown_complete() reports that retained power may be removed by an
external power manager. If ignition returns before power is removed, call
badge_cancel_shutdown(). No actual power cutoff or GPIO assignment is assumed.
If the current supply loses all power at key-off, no shutdown animation is
possible until retained power is provided.

## Local builds

Use the existing Waveshare package and Pico SDK 2.2.0, as before, plus a native
C compiler (cc or HOST_CC) with POSIX threads. No external art assets, Blender,
Internet access or Python packages are required for the rendering step.
From the repository root:

    export PICO_SDK_PATH=~/github/pico-sdk
    bash scripts/build-demo.sh ~/github/RP2350-Touch-LCD-2.1
    bash scripts/build-boost-demo.sh ~/github/RP2350-Touch-LCD-2.1

The scripts compile tools/render_badges.c on the host and render 200 unique
320x260 grayscale frames into a generated flash-resident header; later builds
reuse the header when the generator has not changed. The 20 FPS / 10-second
cycle is decoded by LVGL one scanline at a time. The assets occupy roughly
5 MB of flash but need no full-size additional decoded-frame buffer. The
linker is configured for the RP2350-Touch-LCD-2.1's advertised 16 MB flash.
Do not use this build configuration on boards with less flash.

Outputs are dist/rp2350-wideband-afr-v0.2.4-del-sol-classic.uf2 and
dist/rp2350-boost-v0.1.2-classic.uf2. Run only the build corresponding to the
gauge you want to flash, and do not build the two in parallel since they replace
the same vendor example source.

## Host verification

    cc -std=c11 -Wall -Wextra -Werror tests/test_badge.c -lm -o /tmp/test_badge
    /tmp/test_badge

The test validates phase progression for all 200 unique frames per cycle,
startup timing, wrapping, and malformed scanline decoding. To test every
generated row (replace the path with where the generated header is stored):

    cc -O2 -I/path/to/generated/header tests/test_badge_frames.c -o /tmp/test_badge_frames
    /tmp/test_badge_frames

To render the same animation to PGM images on the host for preview:

    cc -std=c11 -O3 -pthread tools/render_badges.c -lm -o /tmp/render_badges
    mkdir -p /tmp/badge-preview
    /tmp/render_badges /tmp/badge_frames.h /tmp/badge-preview

The firmware still requires an actual Pico SDK/Waveshare build and hardware
validation of appearance, sustained frame rate, flash usage and power integration.
