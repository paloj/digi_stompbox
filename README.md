# Digital Stompbox

Digital stompbox firmware and hardware planning project for a busker-friendly foot percussion device based on Raspberry Pi Pico.

## Project Goal

Build a durable stompbox that detects taps from piezo sensors and plays low-latency drum samples (kick, snare, and more), with optional tempo auto-looping and a simple OLED-driven UI.

## Core Requirements

- Very low playback latency
- Raspberry Pi Pico as the CPU
- Piezo-based stomp detection
- Multiple play modes
- Small I2C OLED display (1" to 3")
- Off / Analog / Digital selector (analog path handled by an existing PCB)
- Standard audio output jack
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
- Raspberry Pi Pico
- 3x piezo sensors on stomp area
- Small I2C OLED display
- Rotary encoder with push
- Footswitch (start/stop and control)
- Potentiometer for output level
- SD card reader for loading samples (and optionally settings)
- SPI flash for fast-access storage
- Audio output jack
- Tempo LED and status LEDs
- USB-C power input

Optional:
- 18650 battery power path
- Force sensor for long-press detection on stomp surface
- Gyro sensor as fallback stomp detection (likely not implemented initially)

Out of scope for this repository (already existing):
- Analog stompbox signal path PCB implementation details

No wireless planned at this stage:
- No Bluetooth
- No Wi-Fi

## Low-Latency Strategy (Summary)

- Preload currently used samples from SD/SPI flash into RAM
- Keep playback path allocation-free during performance
- Use interrupt-driven event capture for stomp timing
- Use fixed-size ring buffers for audio output and event queues
- Keep UI and storage tasks decoupled from real-time audio path

See [docs/LATENCY.md](docs/LATENCY.md) for details.

## Repository Layout

- `firmware/` - Pico firmware source and build files
- `hardware/` - Hardware planning, interface notes, and pin mapping docs
- `docs/` - Architecture, mode definitions, latency strategy, and roadmap
- `tools/` - Test generation, latency parsing, and Windows debug GUI

## Getting Started

1. Install Raspberry Pi Pico SDK toolchain.
2. Clone this repository.
3. Review [firmware/README.md](firmware/README.md).
4. Implement and tune stomp detection and sample playback modules.

## Windows GUI (Testing and Debug)

Use the desktop GUI during firmware bring-up and latency testing:

1. Install Python dependency: `pip install pyserial`
2. Launch PowerShell GUI starter: `tools/windows_gui/launch_windows_gui.ps1 -InstallDeps`
3. Connect to Pico COM port and observe live detector/audio events

Main GUI file: [tools/windows_gui/stompbox_debug_gui.py](tools/windows_gui/stompbox_debug_gui.py)

## Initial Milestones

1. Basic audio output with preloaded kick sample
2. Reliable tap detection from 3x piezos
3. Mode engine with kick/snare/alternating logic
4. Tempo detection and autoloop
5. OLED menu and encoder navigation
6. SD sample loading + SPI flash cache strategy

## Contributing

- Keep audio callback path deterministic and short.
- Avoid dynamic allocation in real-time paths.
- Document timing assumptions and measurements.

## License

TBD (choose a license before public release)
