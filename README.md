# Digital Stompbox

Firmware and hardware prototypes for a busker-friendly foot-percussion device.

![First enclosure concept with two footswitches, a display, encoder and tapping surface](pedal-concept.png)

*First enclosure concept. The render illustrates the shape and control placement. The XLR output and enclosure dimensions are still under review.*

## Try the pedal in your browser

**[Open the DigiStompBox simulator](https://paloj.github.io/digi_stompbox/)** · [Download the standalone HTML](https://github.com/paloj/digi_stompbox/raw/refs/heads/main/docs/simulator.html)

**[Explore the 15-minute gig test](https://paloj.github.io/digi_stompbox/gig-test.html)** · [Download all events (CSV)](https://paloj.github.io/digi_stompbox/gig-events.csv) · **[Set up the H743 bench firmware without an ESP32](Prototype_2_STM32F405/audio_latency/H743.md#f405-prototyypistä-h743-kokeeseen-ilman-esp32ta)**

The gig report compares three simulated performances, from soundcheck to the final crash. Select a song or jump to a missed cue, a fill or a medley transition to see how the firmware responded. The [test runner](Prototype_2_STM32F405/audio_latency/tests/run_show.py) uses the H743 playback code and the project samples. The report and bench guide are in Finnish.

Press **FS2** while stopped to switch presets. For a count-in, choose **Start count-in** and tap **Stomp** four times at a steady tempo. The groove starts on the next beat. The simulator includes the project's five drum samples and resets pedal settings on reload.

While the simulator plays, edit hits, fills, tempo or mix without restarting the groove. The live controls trigger fills at the selected time. The H743 radio build and ESP32-C3 receiver also support live edits over Wi-Fi. Physical timing tests are pending.

To change tempo mid-song, assign **Stop** to FS2 while playing and select **Tempo only**. Try **Fill A** on FS1 and **Fill B** on its **Double press**. Only switches with a double action wait 280 ms before triggering a single press. Choose **Repeat · finish bar** to end a repeating synchronized fill on the next bar line.

In **Groove**, select **Factory · Rock** and press **Load groove** to edit a copy. Tap cells, press **Listen**, then name the variation and choose **Save groove** to keep it in this browser. Use **Save preset and switches** to store the custom groove with the pedal preset.

| Wi-Fi editor · Presets | Step editor · Groove |
|:---:|:---:|
| [![Wi-Fi settings for the Rock kit and Rock groove at 120 BPM](docs/images/wifi.png)](docs/images/wifi.png) | [![Rock groove on an eight-step grid with three tom tracks](docs/images/step-editor.png)](docs/images/step-editor.png) |

### Fill editor · Fills

Each preset has two independent fills. Choose **Fill A** or **Fill B**, tap the grid to place hits and press **Listen** to audition the pattern. Use **Copy A → B** to make a variation. During playback, **FS1** triggers A and **FS2** triggers B in the simulator's default setup.

New fills use the preset’s drum kit, last one bar and start on the next bar with no automatic crash at the end. Open **Fills → Fill presets** to save a named pattern and its settings in this browser. Load it into A or B in any preset, or export a JSON file for another device.

[![Fill B in the Wi-Fi editor with an eight-step tom roll, kick and crash](docs/images/fill-editor.png)](docs/images/fill-editor.png)

*Screenshots show the receiver's web interface with simulated device data. Select any image for a larger view.*

## Project status · 2026-12-31

**[Mainboard V1.1](DigiStompBox_Mainboard_V1/README.md) is routed and ready for hardware review.**
The 104 × 78 mm, four-layer carrier takes a WeAct STM32H743VIT6 0.96″ module.
It connects the control panel, PCM5102A DAC and LM393 trigger module through headers.
Two optional expansion headers expose [39 GPIOs](DigiStompBox_Mainboard_V1/expansion.csv),
each with unpopulated 0805 pads for a pull-up, pull-down and capacitor.
Four lines are shared with the footswitch headers and three with the wireless receiver, leaving 32 unassigned in the full configuration.

| Area | Status |
|---|---|
| KiCad 11 design | [ERC](DigiStompBox_Mainboard_V1/review/erc.txt) and [DRC](DigiStompBox_Mainboard_V1/review/drc.txt) passed. No unrouted connections or schematic-to-board differences. |
| Hardware validation | Pending. Check socket fit, enclosure clearance and supply voltages under load before ordering the board. |
| Firmware | [Prototype 2](Prototype_2_STM32F405/audio_latency/README.md) runs on the STM32F405. [H743 v34](Prototype_2_STM32F405/audio_latency/H743.md) builds with SD kit loading, QSPI cache, SPI settings and a second display. Bench validation is pending. |
| Remote trigger | [Optional ESP32-C3 transmitter and receiver](RemoteTrigger/README.md) use J2 pins 37–40 for trigger, ground and UART. Both builds still need radio and latency tests. |

[KiCad project](DigiStompBox_Mainboard_V1/DigiStompBox_Mainboard_V1_1.kicad_pro) · [Component list and connections (CSV)](DigiStompBox_Mainboard_V1/components.csv) · [WeAct pin assignments](DigiStompBox_Mainboard_V1/PINS.md) · [Expansion headers (CSV)](DigiStompBox_Mainboard_V1/expansion.csv)

### Mainboard V1.1 in 3D

![KiCad 3D view of Mainboard V1.1 with the WeAct STM32H743 module and expansion headers](DigiStompBox_Mainboard_V1/review/front.png)

### Schematic

[![Mainboard V1.1 schematic with WeAct module, headers and optional GPIO networks](DigiStompBox_Mainboard_V1/review/schematic.png)](DigiStompBox_Mainboard_V1/review/sch.pdf)

[Open the zoomable schematic PDF](DigiStompBox_Mainboard_V1/review/sch.pdf). Red crosses mark parts omitted from the first assembly.

### PCB layout

![Mainboard V1.1 routing viewed from the component side](DigiStompBox_Mainboard_V1/review/layout.png)

Front copper is red and back copper is blue. The internal ground and 3.3 V planes are hidden.

### Wi-Fi editor and footswitches

Hold BOOT on the running ESP32-C3 receiver for 1.5 seconds. Join **DigiStompBox** using the password on the H743 display and open http://192.168.4.1 on your phone. The [setup guide](RemoteTrigger/README.md) covers eight presets with independent selection of eight named SD kits, an eight-track step editor, two programmable fills per preset, synchronized preset changes, the mixer, switch assignments and WAV or KIT.DSB uploads. Live edit updates the playing preset in RAM. Save the bank to the SD card to keep changes. Closing Wi-Fi leaves playback running.

J6 and J7 select the previous and next preset by default. J8 and J9 are optional. All four accept momentary or latching contacts. Each switch can have separate actions for playback and pause/stop. The [power proposal](DigiStompBox_Mainboard_V1/README.md#virransyöttö) uses a separate USB-C charging module with a protected 1S battery.

### Wireless tap trigger and power wiring

A guitar-mounted piezo feeds the ESP32-C3 transmitter. The receiver connects to J2 pin 37 (GND) and pin 38 (PD10) through the transistor circuit shown below.

[![ESP-NOW tap trigger wiring for the guitar transmitter and Mainboard V1.1 receiver](RemoteTrigger/wiring.svg)](RemoteTrigger/wiring.svg)

See the [wiring and firmware guide](RemoteTrigger/README.md) for assembly and testing. Use the `mainboard_h743_radio` build to enable the receiver input.

## Project Goal

Build a durable stompbox that detects taps from a conditioned piezo input and plays low-latency drum samples, with tempo auto-looping, pressure gestures, and an OLED-driven user interface.

<details>
<summary>Earlier Pico design, requirements and test tools</summary>

The Pico notes below are historical. The ESP32-C3 plan in [Prototype 1](Prototype_1/README.md) was never built.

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

## Pico development status

- Hardware pin map and first-pass PCB component guidance are documented.
- The firmware has detector, playback, tempo, settings, crossfade, and menu-state foundations.
- The playback engine supports configurable two-voice crossfades for same-sample and alternating-sample transitions.
- The Windows debug GUI and OLED emulator work without PlatformIO.
- Pico SDK build/flash, physical inputs, SD sample loading, CS4344/I2S output, physical OLED rendering, and persistent presets remain to be integrated and validated.

## Original Pico test plan

Validate the end-to-end path on the Dupont prototype:

```text
Stomp surface -> piezo -> existing analog board -> Pico ADC0 -> trigger/sample playback -> audio output
```

Then measure latency across sample rates and bit depths before designing the main PCB.

</details>

## Contributing

- Keep audio callback path deterministic and short.
- Avoid dynamic allocation in real-time paths.
- Document timing assumptions and measurements.

## License

TBD (choose a license before public release)
