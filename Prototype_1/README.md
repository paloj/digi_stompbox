# Digi StompBox — ESP32-C3 Prototype

Technical project document · 17 October 2026 · Revision 1

## 1. Scope and evidence status

This document describes the current ESP32-C3, piezo-triggered kick-sample prototype. It does not describe the later i.MX RT1064 custom PCB, and no specifications or validation results from that design are carried into this prototype.

The objective is a responsive foot-operated instrument: detect a stomp with a piezo sensor, play a kick sample through a PCM5102A DAC, and provide basic controls and an OLED interface. Low latency is a primary requirement.

**The sub-2 ms latency objective is a goal, not a measured result. The earlier piezo front end is unresolved and must not be treated as an approved circuit.**

Evidence used:

- The user's current project summary is the primary record of wiring, settings, and unresolved problems.
- The accessible portion of the conversation “Proto_2026_10” confirms the change to the HIGH filter setting to prioritize latency. Earlier assistant answers appear only as content-reference placeholders; they cannot substantiate missing circuit details or measurements.
- A local inventory copy, `outputs/komponenttivarasto/komponenttivarasto_yksinkertainen.csv`, was read. The original `/mnt/data/komponenttivarasto_yksinkertainen.csv` path is unavailable in this session. The local copy is useful for candidate parts, but is not established as byte-identical to that upload.
- `/mnt/data/image.png`, the referenced module schematic, is unavailable, and the retrieved conversation contains no accessible attachment. Consequently the module's jumper-to-chip mapping, regulator, and SCK termination have **not** been checked against that image.
- Manufacturer documentation was consulted for chip pin capabilities, DAC controls, I2S, and Cubase export. These sources verify component behavior, not the physical prototype.

Throughout this document, **reported** means supplied by the user, **proposed** means an implementation recommendation, and **unverified** means inspection or measurement is still required. No firmware build, hardware test, or oscilloscope measurement was performed for this document.

## 2. System overview

```text
Foot strike
    |
Piezo sensor
    |
Protected analog front end [redesign required]
    |
GPIO0 / ADC1_CH0 --> trigger detector --> sample player
                                             |
Flash sample --> validated/preloaded PCM -----+
                                             |
                                   stereo I2S DMA
                                    |    |    |
                                 GPIO4 GPIO5 GPIO6
                                   BCK  LRCK  DIN
                                             |
                                        PCM5102A
                                             |
                                  line-level L / R outputs

GPIO1: potentiometer     GPIO3: AUTO     GPIO7: MENU [tentative]
GPIO8: OLED SDA          GPIO9: OLED SCL [reported onboard wiring]
```

The file stores one mono channel. Firmware duplicates each processed sample into the left and right I2S slots. This produces identical channels, not a stereo effect. Use one DAC output for a mono destination; do not directly short the two DAC outputs together.

## 3. Pin assignment and availability audit

The assignments below do not duplicate one another. Chip-level feasibility does **not** prove a pin is broken out, free of onboard circuitry, or accessible on the actual development board. The exact manufacturer, board model, revision, and schematic remain missing.

| Function | Proposed/reported pin | Chip-level assessment | Board-level check required |
|---|---|---|---|
| Piezo input | GPIO0 | ADC1_CH0; suitable analog-capable pin | Confirm header access and no 32.768 kHz crystal or other load |
| Potentiometer | GPIO1 | ADC1_CH1; suitable analog-capable pin | Confirm access and no 32.768 kHz crystal or other load |
| AUTO switch | GPIO3 | Digital input is feasible | Confirm onboard use and switch wiring |
| DAC BCK | GPIO4 | Routable digital output; also MTMS/JTAG | External JTAG cannot simultaneously own this pin |
| DAC LRCK | GPIO5 | Routable digital output; also MTDI/JTAG | External JTAG conflict; use as digital output, not ADC here |
| DAC DIN | GPIO6 | Routable digital output; also MTCK/JTAG | External JTAG conflict; check header exposure |
| MENU switch | GPIO7, tentative | Digital input; also MTDO/JTAG | Confirm physical availability before committing |
| OLED SDA | GPIO8 | I2C routing feasible; strapping pin | Inspect OLED pull-up, onboard LED, and reset-time loading |
| OLED SCL | GPIO9 | I2C routing feasible; strapping pin | Inspect BOOT button/pull-up and reset-time loading |

Pin functions and strap/JTAG restrictions are documented by [Espressif's ESP32-C3 datasheet](https://documentation.espressif.com/esp32-c3_datasheet_en.html) and [WROOM-02 pin table](https://documentation.espressif.com/esp32-c3-wroom-02_datasheet_en.html). The latter is a module example, not identification of this prototype.

Additional integration checks:

- GPIO9 being held low during reset can select the download path depending on the other strap levels. GPIO8 also participates in boot configuration. Confirm reliable boot with the OLED attached, disconnected, and through power cycles; do not assume normal I2C operation proves valid reset behavior.
- Check all I2C pull-ups connect to 3.3 V, not 5 V. Check whether multiple pull-ups are present.
- GPIO8 may drive an LED on some boards. Do not assume every ESP32-C3 board has the same LED wiring.
- Native USB uses GPIO18/19; UART0 commonly uses GPIO20/21. These are not allocated above, but actual upload/debug connectivity remains board-dependent.
- The inventory contains an **ESP32-C3 SuperMini**, which is not proof that it is the current board with the reported onboard OLED. Do not substitute its pinout without identification.
- Confirm GPIO numbering rather than relying on an Arduino-style board pin alias.

**Availability conclusion:** GPIO0, 1, 3, 4, 5, 6, and 7 are conditionally feasible; GPIO8/9 require particular boot-circuit attention. Actual board-level availability is not yet verified.

## 4. PCM5102A wiring and configuration

### 4.1 Reported external connections

| Module terminal | Connection | Status |
|---|---|---|
| VIN | 5 V supply | Reported; verify this exact module accepts 5 V |
| GND | Common ESP32-C3/power ground | Required connection |
| BCK | GPIO4 | Reported assignment |
| LRCK / LCK | GPIO5 | Reported assignment |
| DIN | GPIO6 | Reported assignment |
| SCK | No MCU connection | Reported; electrical termination still needs checking |
| L / R output | Suitable line input | Final jack arrangement and load unspecified |

The DAC chip supply requirements differ from a module's VIN rating. Never infer that the bare PCM5102A accepts 5 V because the module is powered from 5 V. Confirm its regulator and logic rails before use. Keep digital signals at compatible 3.3 V levels. [TI datasheet](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf)

### 4.2 Reported jumper settings

| Module marking | Selected level | Intended chip control | Meaning |
|---|---|---|---|
| H1L | HIGH | FLT | Low-latency interpolation filter |
| H2L | LOW | DEMP | De-emphasis disabled |
| H3L | HIGH | XSMT | Unmuted |
| H4L | LOW | FMT | Standard I2S format |

These logic meanings agree with TI's chip documentation; the H1L–H4L mapping is user-supplied and must be checked against the actual module. FLT HIGH selects the low-latency IIR filter; LOW selects the normal FIR filter. This changes filter behavior and delay, but is not evidence of a particular audible change in this build. [TI control pins and interpolation filters](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf)

### 4.3 SCK and startup

Three-wire operation uses the BCK-derived internal PLL. **No external MCLK is needed, but an unused module header is not proof that the chip's SCK is held low.** TI describes startup with SCK at ground level. Check the module's ground link/pull-down; do not leave a truly floating chip input or add a link without inspecting its connections. [TI clocking and startup sections](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf)

Proposed firmware behavior: start the audio stream once, keep clocks running, and supply silence between hits. Separately measure the first hit after prolonged silence; keeping clocks alive does not prove that the first-hit behavior matches continuous playback. Do not toggle mute or restart I2S for each stomp.

Route short BCK/LRCK/DIN wires with nearby ground returns. Keep piezo wiring away from digital clocks. Test into a line input or appropriate amplifier; the output is not intended to drive a loudspeaker directly.

## 5. Piezo front end: unresolved design

### 5.1 Historical circuit

The prior circuit used **BAT54S, R1 = 100 kΩ, R2 = 10 kΩ, R3 = 1 MΩ, and C1 = 22 nF**. Suspicious DC voltages were reported, and the circuit was slated for redesign.

The exact netlist, diode orientation, measurement points, voltage readings, and powered/unpowered conditions are not available here. Component values alone cannot establish resistor roles, expected DC bias, or the cause of the fault. This document therefore does not reconstruct a supposedly tested schematic or prescribe reconnecting it unchanged.

Possible causes to investigate include a misidentified BAT54S pinout, incorrect rail-clamp orientation, a missing reference ground, unintended bias, a floating node, a wrong component value, solder/breadboard faults, and a damaged device. These are hypotheses, not findings.

### 5.2 Redesign requirements

A piezo can produce bipolar transients with high open-circuit amplitude. The redesigned interface must provide:

1. **A defined DC return and operating point.** Choose either a protected unipolar detector or a biased bipolar measurement path. Record the expected idle voltage and tolerances. Do not combine the assumptions of both approaches.
2. **Input current limitation.** Size the series network using the maximum credible measured sensor transient, selected clamp voltage, pulse energy, and resistor ratings. Use `I ≈ (Vpiezo − Vclamp) / Rseries` as a first-order bound, then account for the actual source and transient behavior.
3. **Positive and negative protection.** Keep the ADC node within the chip's absolute limits under faults, and within the configured ADC measurement range during useful operation. A nominal 3.3 V rail does not imply the entire 0–3.3 V span is accurately measurable.
4. **A valid clamp current destination.** Rail clamps can inject current into the 3.3 V rail or back-power an unpowered MCU. Design for both powered and unpowered strikes; do not assume the regulator can absorb current.
5. **Verified diode topology.** Confirm manufacturer, marking, package orientation, and individual junctions of the BAT54S or replacement. Do not treat every dual Schottky package as interchangeable.
6. **Controlled source impedance.** Account for ADC acquisition settling. If buffering is required, select an amplifier whose supply, input common-mode range, output swing, recovery, and input protection fit this circuit.
7. **Deliberate filtering.** Select the RC response from observed noise and the minimum strike rise time. Excessive filtering can delay or suppress weak hits. Document delay introduced by analog filtering separately from software debounce.
8. **Repeatable construction.** Provide a labeled schematic, test points, component tolerances, grounding layout, connector polarity, and measured waveforms before declaring the redesign ready.

For perspective only, a simple 100 kΩ/22 nF pair has a 2.2 ms time constant; 10 kΩ/22 nF gives 0.22 ms; 1 MΩ/22 nF gives 22 ms. These calculations **do not identify the time constant of the historical circuit**, because its topology and equivalent source resistance are unknown. They show why C1 cannot be retained without analysis when the entire latency goal is below 2 ms.

Begin redesign testing with the MCU disconnected and a controlled, current-limited stimulus. Measure idle voltage and positive/negative transients at the intended ADC node. Connect the ADC only after those results satisfy the documented limits. A multimeter alone will not reveal short overshoot.

## 6. Sample format and Cubase Pro 15 export

### 6.1 Required asset contract

| Property | Prototype requirement |
|---|---|
| Container | RIFF/WAVE (`.wav`) |
| Encoding | Uncompressed signed 16-bit little-endian integer PCM |
| Sample rate | 44,100 Hz |
| Stored channels | One, mono |
| Playback channels | Two identical I2S channels |
| Start | Minimal intentional pre-onset silence; preserve the transient |
| End | Complete useful decay, with a short fade if needed to avoid a discontinuity |
| Final sample | Not selected or verified in the available evidence |

Mono storage requires 88,200 bytes per second, excluding the WAV header: approximately 44,100 bytes for 0.5 seconds or 88,200 bytes for one second. Stereo 16-bit transmission requires 176,400 bytes per second. These are calculated data rates, not memory measurements of firmware.

### 6.2 Export procedure

1. Select an isolated kick in Cubase Pro 15. Audition its mono sum before export, especially if the source or effects are stereo.
2. Set the left/right locators around one hit and its useful tail. Avoid including a beat of silence before the attack.
3. Open **File → Export → Audio Mixdown** and select the intended output channel.
4. Choose **Wave**, **44.100 kHz**, **16 bit**, and a mono export path/Mono Downmix as appropriate. Do not export floating-point PCM, MP3, or a stereo file for the initial firmware contract.
5. Inspect levels after mono summing. Leave some headroom for gain processing; approximately −1 dBFS peak is a reasonable starting target, not a mandatory or tested project setting.
6. If reducing processed high-resolution audio to 16 bits, apply dither once at the final reduction if desired. Avoid multiple dither stages and re-quantization passes.
7. Disable optional metadata chunks if convenient for the initial asset workflow, but implement robust chunk parsing regardless. Preserve a higher-resolution source master separately.
8. Re-import or inspect the result: confirm channel count, PCM encoding, sample rate, duration, onset, tail, and absence of clipping. Audition the exact exported file.

Cubase's format and mono-export controls are documented in [Wave Files — Cubase Pro 15](https://www.steinberg.help/r/cubase-pro/15.0/en/cubase_nuendo/topics/export_audio_mixdown/export_audio_mixdown_file_format_wave_files_r.html) and [Export Audio Mixdown](https://www.steinberg.help/r/cubase-pro/15.0/en/cubase_nuendo/topics/export_audio_mixdown/export_audio_mixdown_r.html). The trimming, headroom, and asset-validation steps above are project recommendations.

No universally “best” kick is established. Choose for the actual enclosure, playback system, and musical use. Record the asset's name, source, license, export settings, and hash. Verify redistribution rights before embedding a commercial-library sample in shared firmware or a product; ownership of Cubase alone does not establish those rights.

## 7. Proposed firmware architecture

This is a design specification, not a description of inspected source code. Record the chosen ESP-IDF or Arduino core version before implementation and use its matching APIs.

### 7.1 Initialization

1. Set safe GPIO modes and initialize diagnostic counters.
2. Load settings with defaults and bounds checking.
3. Validate the WAV: RIFF/WAVE signature, `fmt ` encoding, channels, rate, bit depth, block alignment, `data` length, and file bounds. Skip unknown chunks with RIFF padding; do not assume every WAV has a 44-byte header. Reject unsupported formats with a clear error.
4. Preload PCM into RAM if measured available memory permits. Otherwise design and measure a deterministic read-ahead scheme. Do not open a file on every strike.
5. Initialize stereo I2S TX and its DMA buffers; prefill silence.
6. Initialize the ADC and establish an idle baseline only after the front end is electrically safe.
7. Enable trigger detection and then the lower-priority UI.

### 7.2 Trigger acquisition and detection

Use a predictable ADC acquisition cadence. A proposed starting target is 10–20 ksample/s **for the piezo channel**, subject to API support and measured execution cost; this corresponds to 0.1–0.05 ms between observations. If channels are scanned together, calculate the actual per-channel rate.

The detector should include an idle baseline/noise estimate, a trigger threshold, hysteresis, and a retrigger suppression state. Adapt the baseline slowly while idle and avoid adapting it through a strike. Rearm after decay and a minimum suppression interval, tuning against both sensor ringing and the fastest required playing pattern.

For the first latency experiment, trigger at threshold crossing with fixed playback gain. A long peak-search window before playback directly adds latency. Velocity response can be introduced later using an early estimate or another explicitly measured strategy. Do not claim final velocity can be known at the first crossing.

Timestamp accepted events and hand them to the audio renderer through a bounded queue or equivalent synchronized mechanism. Count overflow, missed acquisition deadlines, and rejected retriggers. Keep interrupt work brief; use only APIs allowed in that execution context.

### 7.3 Audio rendering

- Keep a continuously running stereo I2S stream. Supply silence when no voice is active.
- Use standard I2S framing consistent with FMT LOW. Sample width and slot width are separate settings; document both.
- Initially use a single voice and define whether a new hit restarts it or uses a short transition. Abruptly restarting a nonzero waveform may click; a transition consumes samples and must be evaluated.
- Apply gain with sufficient intermediate precision, saturate safely to signed 16-bit range, and duplicate the result into L and R.
- Keep allocations, file operations, display updates, logging, and settings writes out of the time-critical rendering path.
- Do not overwrite DMA buffers while hardware owns them. Measure how much already-queued silence must play before newly triggered audio can reach the output.

With two 16-bit slots, the calculated bit clock is `44,100 × 2 × 16 = 1.4112 MHz`. Two 32-bit slots instead require 2.8224 MHz, with sample packing adjusted accordingly. Verify LRCK and framing with an analyzer rather than inferring them from the WAV file. [ESP-IDF I2S guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2s.html)

### 7.4 Controls and scheduling

- **GPIO1 potentiometer:** its function is unspecified. Decide whether it controls output gain, sensitivity, or a menu parameter. Use 3.3 V-compatible wiring and verify the full wiper range against the configured ADC range. Read and smooth it at a much lower rate than the piezo.
- **GPIO3 AUTO:** physical input is planned; AUTO behavior is undefined. Do not silently assume automatic rhythm, calibration, or gain control.
- **GPIO7 MENU:** assignment remains tentative. Debounce the switch without blocking audio or piezo sampling.
- **OLED on GPIO8/9:** verify controller, address, dimensions, pull-ups, and board wiring. Refresh at a modest proposed rate such as 10–20 Hz, preferably only changed content.
- ESP32-C3 is single-core. UI and audio share CPU time; a second-core separation must not be assumed. Disable unused wireless functionality for the initial controlled latency tests. [ESP32-C3 architecture](https://documentation.espressif.com/esp32-c3_datasheet_en.html)

Store settings outside active playback where possible. Record worst-case scheduling behavior with the display and controls operating, not only in an idle test.

## 8. Latency model and DMA target

Define end-to-end electrical latency as the interval between a documented piezo-onset criterion and a documented analog DAC-output onset criterion. Also measure threshold-to-output latency to separate the detector's contribution. Neither measurement alone includes acoustic travel from a loudspeaker to a listener.

```text
Total latency = front-end response + ADC observation delay
              + detection/velocity wait + event scheduling
              + queued audio delay + sample pre-onset time
              + DAC/output response
```

**Target:** explore 32–64 stereo frames per DMA buffer at 44.1 kHz. A frame contains both channel slots; it is not a single channel sample or a byte count.

| Frames | Buffer duration | Bytes with two 16-bit slots | Status |
|---:|---:|---:|---|
| 32 | 0.726 ms | 128 | Calculated candidate |
| 64 | 1.451 ms | 256 | Calculated candidate |

Duration is `frames / 44,100`. Buffer count, queue occupancy, callback timing, and which buffer can first contain the hit all matter. Two complete 64-frame buffers queued ahead already represent approximately 2.902 ms, before other delays. A 64-frame setting therefore does not establish a sub-2 ms instrument. [ESP-IDF DMA sizing relationships](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2s.html)

Smaller buffers reduce individual block duration but increase service frequency and deadline pressure. Start with a stable stream, reduce buffers methodically, and retain the smallest configuration that meets both measured timing and underrun requirements. Record descriptor count and effective queue depth separately from frame count.

The low-latency DAC setting helps one portion of the chain. It does not eliminate ADC delay, piezo filtering, sample leading silence, buffering, or scheduling. Do not assign a fixed measured DAC delay to this prototype without data.

Report minimum, median, 95th percentile, and maximum observed delay, trial count, strike conditions, and measurement uncertainty. The sub-2 ms goal should be evaluated against a declared acceptance criterion, preferably maximum observed latency across the agreed test set rather than a favorable average alone.

## 9. Bring-up and test procedure

### A. Identify and inspect

1. Photograph both sides of the ESP32-C3 board and DAC module; record markings and revisions.
2. Obtain the missing module schematic and the correct ESP32 board schematic.
3. With power disconnected, check pin continuity, power shorts, jumper connections, switch wiring, and I2C pull-ups. Resolve GPIO7 availability and GPIO8/9 reset behavior.
4. Record the actual wiring in a dated schematic before powering the assembled prototype.

### B. Power and DAC only

1. Disconnect the piezo front end from GPIO0.
2. Apply a current-limited supply through the correct board power input. Check 5 V, 3.3 V, ground continuity, and abnormal current draw. Do not parallel USB and external power without understanding the board's power path.
3. Stream silence, then a low-level test tone or known diagnostic sample.
4. Verify LRCK near the configured 44.1 kHz, expected BCK, standard I2S framing, channel alignment, and equal L/R data.
5. Listen and capture at a conservative output level. Check DC, distortion, clicks, first-sound behavior, and startup/shutdown transients. Record actual load and capture equipment.

### C. Front-end verification

1. Diagnose the historical DC issue with labeled measurement points; retain the readings as a fault record.
2. Test the replacement circuit without the MCU connected using controlled positive and negative input pulses.
3. Record idle level, clamp extrema, pulse response, recovery, and powered/unpowered behavior. Validate component stresses and ADC compatibility.
4. Only then connect GPIO0 and compare ADC readings with the measured node waveform.
5. Test soft, medium, and hard strikes, reversed sensor polarity where relevant, handling, vibration, and cable disturbance.

### D. Trigger quality and latency

1. Establish fixed-gain playback first. Count missed hits, double triggers, and false triggers.
2. Use a multi-channel oscilloscope or suitable synchronized acquisition: capture the protected sensor signal and DAC analog output. Use an optional debug strobe only on a verified free pin; do not borrow a required signal.
3. Define voltage/onset thresholds and account for probe/loading effects. A GPIO event-to-output trace measures firmware/audio delay, not the full foot-strike path.
4. Capture at least 100 varied hits as an initial engineering test, including rapid pairs and hits at different positions relative to DMA boundaries. This is a proposed test count, not completed evidence.
5. Compare 32 and 64 frames with the actual descriptor counts. Repeat with OLED refresh, button use, and potentiometer movement.
6. Test first hits after silence, long runtime, and power cycles. Count underruns and deadline misses throughout.

### E. Acceptance record

| Check | Evidence to record | Current result |
|---|---|---|
| Correct boot with OLED | Reset/power-cycle conditions and observations | Not tested here |
| Safe ADC input | Idle voltage, positive/negative extrema, power-off behavior | Unresolved |
| Audio format | Clock capture, packing, mono-to-stereo result | Not verified |
| Trigger reliability | Misses, doubles, false triggers and strike count | Not measured |
| Audio stability | Underrun count and run duration | Not measured |
| Latency | Distribution, maximum, onset definition, uncertainty | Sub-2 ms goal only |
| UI behavior | AUTO definition, MENU actions, pot mapping | Not finalized |

Record board revision, firmware commit/build, toolchain, sample hash, supply, front-end schematic revision, ADC settings, DMA configuration, and DAC jumpers with every result.

## 10. Prototype BOM and inventory cross-reference

Quantities below are **project requirements**, not confirmed stock counts. Inventory package quantities are not remaining stock; the relevant `nykyvarasto_kpl` fields are blank. Labels and photographs are not electrical qualification.

| Item | Required quantity | Inventory reference / status |
|---|---:|---|
| Exact ESP32-C3 development board | 1 | C0342 lists ESP32-C3 SuperMini; relationship to current OLED board unconfirmed |
| PCM5102A DAC module | 1 | C0341; exact module revision and schematic still required |
| Piezo sensor and mechanical mounting | 1 set | Model, dimensions, capacitance, mounting and stock unconfirmed |
| OLED | 1, possibly integrated | C0325 lists SSD1315 I2C 128×64; C0326 lists 1.3-inch OLED + EC11; neither proves the current onboard display identity |
| Potentiometer | 1 | Value/taper, knob and role to be selected |
| AUTO switch | 1 | Momentary/latching behavior and wiring to be decided |
| MENU switch | 1 | Pin and behavior tentative |
| Protected analog front end | 1 assembly | Design and component count pending |
| BAT54S | Design-dependent | C0233; package label says 100, remaining count unknown; candidate only |
| 100 kΩ resistor | Historical R1: 1 | C0212 (0805), C0139 (2 W metal film); redesign value not approved |
| 10 kΩ resistor | Historical R2: 1 | C0204 (0805), C0136 (2 W metal film); redesign value not approved |
| 1 MΩ resistor | Historical R3: 1 | C0218 (0805), C0143 (2 W metal film); redesign value not approved |
| 22 nF capacitor | Historical C1: 1 | C0020 ceramic, C0285 polypropylene; choose ratings/package after redesign |
| Additional bias/protection/filter parts | TBD | Select from verified ratings, not availability alone |
| Regulated power, decoupling and wiring | 1 set | Verify board supply arrangement and module provisions |
| Line-output connector and cable | 1 set | Destination and jack wiring unspecified |
| Enclosure, foot surface, strain relief | 1 set | Mechanical design and sensor coupling unspecified |

The inventory also lists amplifiers/comparators, but none is approved here as a suitable piezo buffer. Confirm supply, common-mode range, output swing, speed, and protection first. Likewise, a 4.3 V Zener or a TVS with a nominal voltage above the ADC range is not by itself adequate ADC protection; actual transient clamp voltage matters.

## 11. Open questions and next decisions

1. What is the exact ESP32-C3 board and revision? Is its OLED truly onboard, and are GPIO0/1/3/4/5/6/7 exposed and unused?
2. What does the missing PCM5102A schematic show for H1L–H4L, VIN regulation, and SCK termination?
3. What were the suspicious DC readings, where were they measured, and what was the exact old netlist?
4. Which piezo and mechanical mounting are used, and what are the largest positive/negative transients?
5. Which protected analog topology will be built, and what idle voltage, ADC range, and acquisition rate will it use?
6. Which firmware framework/version and asset storage arrangement will be used? How much RAM remains after audio/UI initialization?
7. What does AUTO do? What does the potentiometer control? Is MENU a single button or part of an encoder?
8. Which kick sample is selected, and is its license suitable for the intended distribution?
9. Should a new hit restart the current sample, crossfade, or add another voice? Is velocity response required in this prototype?
10. What playback destination, output level, jack arrangement, power source, and enclosure are required?
11. What latency endpoints and pass criterion define success, and which test equipment will establish them?

Recommended sequence: identify boards and resolve wiring; validate DAC playback independently; redesign and qualify the piezo interface; implement fixed-gain triggering; measure and tune DMA latency; then add velocity and UI behavior incrementally.

## 12. Reference index

Manufacturer sources consulted on 17 October 2026:

- [Espressif ESP32-C3 datasheet](https://documentation.espressif.com/esp32-c3_datasheet_en.html): pin functions, strapping, electrical characteristics and architecture.
- [Espressif ESP32-C3-WROOM-02 datasheet](https://documentation.espressif.com/esp32-c3-wroom-02_datasheet_en.html): example module pin exposure; not the prototype board schematic.
- [ESP-IDF I2S programming guide for ESP32-C3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2s.html): framing and DMA concepts. Pin the implementation's SDK version instead of assuming the moving stable page matches it.
- [Texas Instruments PCM510xA datasheet, revision C](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf): chip controls, supply requirements and clocking; not a substitute for the module schematic.
- [Steinberg Cubase Pro 15 — Wave Files](https://www.steinberg.help/r/cubase-pro/15.0/en/cubase_nuendo/topics/export_audio_mixdown/export_audio_mixdown_file_format_wave_files_r.html).
- [Steinberg Cubase Pro 15 — Export Audio Mixdown](https://www.steinberg.help/r/cubase-pro/15.0/en/cubase_nuendo/topics/export_audio_mixdown/export_audio_mixdown_r.html).

Project sources: the user's current specification, accessible messages from “Proto_2026_10,” and the local inventory CSV identified in Section 1. The original module image remains an outstanding reference.
