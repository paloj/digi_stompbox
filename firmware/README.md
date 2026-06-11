# Firmware

Initial firmware scaffold for Raspberry Pi Pico-based digital stompbox.

## Planned Modules

- `main.c`: startup and scheduler wiring
- `sensors.*`: piezo and control input acquisition
- `detector.*`: stomp event extraction
- `tempo.*`: BPM detection from tap intervals
- `modes.*`: kick/snare/autoloop behavior
- `audio_engine.*`: sample playback and mixing
- `sample_store.*`: SD/SPI flash loading and RAM staging
- `ui.*`: OLED and menu handling
- `settings.*`: persistent configuration

## Build

This scaffold includes CMake placeholders. Update paths to your local Pico SDK and selected libraries.
