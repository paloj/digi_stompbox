# Architecture Overview

## High-Level Blocks

1. Input Sensing
- 3x piezo channels (primary stomp detection)
- Optional force sensor (long-press support)
- Optional gyro sensor (future fallback)

2. Detection and Timing
- ADC sampling and envelope/peak extraction
- Debounce and hit classification
- Tap history buffer for tempo detection

3. Mode Engine
- Mode selection and behavior logic
- Hit-to-sample mapping
- Alternation state management
- Autoloop scheduler

4. Audio Engine
- Sample playback with low-latency triggering
- Per-voice envelope and mixer
- Output gain control (digital + analog pot interaction)

5. Storage
- SD card loader for user sample packs
- SPI flash cache for quick startup content
- RAM working set for active playback samples

6. UI and Controls
- OLED rendering
- Rotary encoder + push button navigation
- Footswitch action handling
- LED updates (tempo and status)

## Real-Time Partitioning

Time-critical path:
- Piezo hit capture
- Trigger-to-sample scheduling
- Audio buffer fill

Non-time-critical path:
- OLED drawing
- File browsing/loading
- Settings save/load

The non-time-critical path must never block the audio buffer generation.

## Data Flow

1. Piezo interrupt/ADC sample enters detector.
2. Detector emits a hit event with timestamp and strength.
3. Mode engine maps the event to a sample trigger.
4. Audio engine mixes active voices into output buffer.
5. Output stream goes to DAC/PWM/I2S audio path and then output jack stage.

## Suggested Firmware Modules

- `sensors.c/.h`
- `detector.c/.h`
- `tempo.c/.h`
- `modes.c/.h`
- `audio_engine.c/.h`
- `sample_store.c/.h`
- `ui.c/.h`
- `settings.c/.h`
