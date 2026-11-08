# Digital Stompbox

Firmware and hardware prototypes for a busker-friendly foot-percussion device.

Current bring-up targets the **WeAct Studio STM32F405 CoreBoard**: see
[Prototype_2_STM32F405](Prototype_2_STM32F405/README.md) for the standalone
VS Code + PlatformIO LED/USB Hello World test. `Prototype_1/` preserves the
earlier ESP32-C3 plan, which was never built. The Pico firmware and the
Pico-specific requirements below remain as historical design work.

## Project Goal

Build a durable stompbox that detects taps from a conditioned piezo input and plays low-latency drum samples, with tempo auto-looping, pressure gestures, and an OLED-driven user interface.

## Core Requirements

- Very low playback latency
- Raspberry Pi Pico W as the CPU
- Piezo-based stomp detection through an existing analog-conditioning board
- Multiple play modes
- DIYSER 1.3-inch I2C OLED, rotary encoder, confirm, and back controls
- Pololu 1.5-inch square force-sensing resistor for pressure and long-press gestures
- CS4344 I2S DAC path, adapted internally from 3.5 mm to the enclosure's 1/4-inch output jack
- Portable, busker-oriented workflow

## Planned Modes

1. `kick`
2. `snare`
3. `kick+snare_alternating`
4. `kick+autoloop`
5. `snare+autoloop`
6. `kick+snare_alternating_autoloop`

### Autoloop Behavior

Autoloop detects tempo from a few user taps, then continues sample playback at the detected BPM.

## Hardware Scope

In scope:

- Raspberry Pi Pico W
- Existing analog board and main conditioned piezo input on ADC0
- Optional second conditioned piezo input on ADC1
- Pololu FSR pressure input on ADC2
- DIYSER 1.3-inch I2C OLED, encoder, confirm, and back controls
- SD card reader for sample packs and future persistent presets
- SPI flash for fast-access storage
- CS4344 I2S DAC module and 1/4-inch enclosure output
- Tempo and status LEDs
- USB 5 V input

Optional:

- 18650 battery power path
- Gyro sensor as fallback stomp detection (likely not implemented initially)

Out of scope for this repository (already existing):

- Raw piezo conditioning circuit design on the existing analog board

No wireless planned at this stage:

- No Bluetooth
- No Wi-Fi

## Low-Latency Strategy (Summary)

- Preload currently used samples from SD/SPI flash into RAM
- Keep playback path allocation-free during performance
- Use interrupt-driven event capture for stomp timing
- Use fixed-size ring buffers for audio output and event queues
- Keep UI and storage tasks decoupled from real-time audio path

See [docs/LATENCY_MEASUREMENT.md](docs/LATENCY_MEASUREMENT.md) for details.

## Repository Layout

- `Prototype_2_STM32F405/` - Current STM32F405 PlatformIO bring-up test
- `Prototype_2_STM32F405/diagnostics/` - Separate RAM/CPU/clock/flash-read diagnostics
- `Prototype_2_STM32F405/audio_latency/` - Alternating kick/snare PCM5102A playback, latency measurement and immediate retrigger live mode
- `Prototype_1/` - Preserved, unbuilt ESP32-C3 prototype plan
- `firmware/` - Pico firmware source and build files
- `hardware/` - Hardware planning, interface notes, and pin mapping docs
- `docs/` - Architecture, mode definitions, latency strategy, and roadmap
- `tools/` - Test generation, latency parsing, and Windows debug GUI

## Getting Started

For the current STM32 prototype, follow [its quick start](Prototype_2_STM32F405/README.md).
The steps below apply to the earlier Pico implementation.

1. Install Raspberry Pi Pico SDK toolchain.
2. Clone this repository.
3. Review [firmware/README.md](firmware/README.md).
4. Follow [hardware/README.md](hardware/README.md) for the confirmed prototype wiring.
5. Build and flash firmware once the Pico SDK/toolchain is installed.

## Windows GUI (Testing and Debug)

Use the desktop GUI during firmware bring-up and latency testing:

1. Install Python dependency: `pip install pyserial`
2. Launch PowerShell GUI starter: `tools/windows_gui/launch_windows_gui.ps1 -InstallDeps`
3. Connect to Pico COM port and observe live detector/audio events

Main GUI file: [tools/windows_gui/stompbox_debug_gui.py](tools/windows_gui/stompbox_debug_gui.py)

The GUI also includes an OLED emulator: it runs menu navigation without a Pico and can mirror display frames from a connected Pico. See [docs/OLED_EMULATOR.md](docs/OLED_EMULATOR.md).

## Current Status

- Hardware pin map and first-pass PCB component guidance are documented.
- The firmware has detector, playback, tempo, settings, crossfade, and menu-state foundations.
- The playback engine supports configurable two-voice crossfades for same-sample and alternating-sample transitions.
- The Windows debug GUI and OLED emulator work without PlatformIO.
- Pico SDK build/flash, physical inputs, SD sample loading, CS4344/I2S output, physical OLED rendering, and persistent presets remain to be integrated and validated.

## Next Hardware Milestone

Validate the end-to-end path on the Dupont prototype:

```text
Stomp surface -> piezo -> existing analog board -> Pico ADC0 -> trigger/sample playback -> audio output
```

Then measure latency across sample rates and bit depths before designing the main PCB.

## Contributing

- Keep audio callback path deterministic and short.
- Avoid dynamic allocation in real-time paths.
- Document timing assumptions and measurements.

## License

TBD (choose a license before public release)
