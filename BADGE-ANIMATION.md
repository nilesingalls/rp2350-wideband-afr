# Del Sol chrome badge animation

Shared by both the AFR classic and boost classic demos. The animation is a
two-faced vector emblem, based on the supplied Honda/Acura chrome reference,
with reflected chrome bands, a perspective yaw around the vertical axis and a
thin visible edge. No full-size animation frames or framebuffer are allocated.

## Behavior

- Power-on: Honda to Acura in 5 seconds (one 180-degree flip), then the existing
  gauge needle sweep begins. The startup duration includes brief face holds.
- Shutdown: alternate Honda and Acura, 5 seconds per face-to-face transition,
  for 30 seconds by default. A full 360-degree turn takes 10 seconds.
- Long-press the gauge to open settings. Startup is adjustable from 0–15 seconds
  and shutdown from 0–120 seconds; zero disables the relevant animation.
  Runtime changes are in RAM only and reset to the compiled defaults on reboot.
- "Shutdown test" shows the shutdown animation and returns to the gauge when
  it finishes. Tap the badge during the test to cancel early.
- The startup duration controls the speed of its single flip; the shutdown
  duration controls how long the repeating animation runs. The shutdown flip
  interval is independent and defaults to 5000 ms.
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

Use the existing Waveshare package and Pico SDK 2.2.0, as before.
From the repository root:

    export PICO_SDK_PATH=~/github/pico-sdk
    bash scripts/build-demo.sh ~/github/RP2350-Touch-LCD-2.1
    bash scripts/build-boost-demo.sh ~/github/RP2350-Touch-LCD-2.1

The two build scripts copy the shared badge headers into the vendor example.
Outputs are dist/rp2350-wideband-afr-v0.2.3-del-sol-classic.uf2 and
dist/rp2350-boost-v0.1.1-classic.uf2. Run only the build corresponding to the
gauge you want to flash, and do not build the two in parallel since they replace
the same vendor example source.

## Host verification

    cc -std=c11 -Wall -Wextra -Werror tests/test_badge.c -lm -o /tmp/test_badge
    /tmp/test_badge

The test validates the two phase functions, edge transitions, and finite
on-display coordinates for the complete 30-second animation. The firmware
still requires an actual Pico SDK/Waveshare build and hardware validation of
appearance, frame rate, and power integration.
