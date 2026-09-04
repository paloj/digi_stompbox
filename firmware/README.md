# Firmware

Initial firmware scaffold for Raspberry Pi Pico-based digital stompbox.

## Quick Start

1. Follow [../docs/DEVELOPMENT.md](../docs/DEVELOPMENT.md) to set up the Pico SDK and build environment.
2. Build the firmware: `cd firmware/build && cmake .. && make -j4`
3. Flash to Pico and monitor serial output for tap detection and audio playback events.

## Architecture

Firmware is organized into independent modules:

- `main.c`: Startup and main loop (integrates all subsystems).
- `detector.h/c`: Piezo tap detection and hit classification.
- `audio_playback.h/c`: Sample playback engine (triggered by detector events).
- `modes.h/c`: Mode selection and behavior logic (kick, snare, autoloop, alternating).
- `tempo.h/c`: Tap-based tempo estimation for autoloop modes.
- `sensors.h/c` (TODO): ADC sampling, potentiometer reading, etc.
- `sample_store.h/c` (TODO): SD/SPI flash loading and RAM caching.
- `ui.h/c` (TODO): OLED menu and encoder handling.
- `settings.h/c`: Runtime configuration, including crossfade presets and per-transition duration.

## Crossfade Settings

The future OLED settings menu should expose a `Crossfade` section with these entries:

- `Preset`: `Instant` (0 ms), `Tight` (15 ms), `Natural` (50 ms), and `Long` (120 ms).
- `Same Sample`: fade duration for sample 1 -> sample 1, or sample 2 -> sample 2.
- `Sample 1 -> 2`: fade duration for alternating kick -> snare transitions.
- `Sample 2 -> 1`: fade duration for alternating snare -> kick transitions.

Applying a preset sets all three transitions together. Each transition can then be adjusted independently. The playback engine keeps the prior sample playing while fading in the new sample, preventing longer samples from being abruptly cut when tempo or mode changes trigger another sample.

## Testing and Measurement

- **Development setup:** See [../docs/DEVELOPMENT.md](../docs/DEVELOPMENT.md)
- **Testing strategy:** See [../docs/TESTING.md](../docs/TESTING.md)
- **Latency measurement:** See [../docs/LATENCY_MEASUREMENT.md](../docs/LATENCY_MEASUREMENT.md)

## Test Samples

Generate test samples at various quality levels:

```bash
python ../tools/gen_test_samples.py --output test_samples/ --rates 22050 44100 --depths 8 16
```

Samples are used for latency characterization (Phase 3 of testing).
