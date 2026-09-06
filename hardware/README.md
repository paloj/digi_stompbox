# Hardware Status

## Current Architecture

- Raspberry Pi Pico W is the digital controller.
- The existing analog board receives the raw stomp piezos and provides filtered, attenuated outputs to the Pico. Raw piezos do not connect directly to the Pico.
- ADC0 / GP26 is the main piezo trigger input.
- ADC1 / GP27 is reserved for an optional second piezo input.
- ADC2 / GP28 reads the required Pololu 1.5-inch square force-sensing resistor for foot-pressure, hold, and long-press gestures.
- A DIYSER 1.3-inch I2C OLED, rotary encoder, `confirm`, and `back` buttons form the user interface.
- SD card and external SPI flash share SPI0 using separate chip-select pins.
- Tempo and status LEDs use GPIO outputs.
- USB provides the initial 5 V power input.

## Audio Output

The first prototype may use Pico PWM plus a low-pass filter for basic playback validation. The planned performer-facing output uses a CS4344 I2S DAC module, then adapts the module's internal 3.5 mm output to the enclosure's 1/4-inch output jack for a mixer or powered speaker.

## Signal Paths

```text
Stomp surface -> piezo -> existing analog board -> Pico ADC -> detection/mode engine -> I2S DAC -> 3.5 mm to 1/4 in jack
Foot pressure -> Pololu FSR divider -> Pico ADC2 -> hold/gesture engine
```

## Current Hardware Scope

- Pico W prototype on a Dupont/breadboard-style test setup
- Existing analog piezo-conditioning board
- DIYSER OLED control panel
- Pololu FSR circuit: 3V3 -> FSR -> ADC2 node -> 47 kOhm -> GND, with optional 100 nF filter capacitor
- SD card reader and SPI flash
- CS4344 I2S DAC module for the later mainboard
- Tempo/status LEDs and enclosure-mounted 1/4-inch output jack

The main PCB is planned after the first prototype validates the main tap-to-sample path, sample quality/latency measurements, OLED controls, and DAC output.

## Pinout and PCB Notes

See [PINOUT_DETAILED.md](PINOUT_DETAILED.md) for the final GPIO map, force-sensor and optional-piezo circuits, and through-hole/SMD component recommendations.

## Remaining Hardware Validation

- Verify analog-board voltage range and ground reference at Pico ADC0/ADC1.
- Tune main-piezo threshold and debounce using physical stomps.
- Tune FSR pressure and long-press thresholds on the real stomp surface.
- Validate CS4344 output level/noise with the target mixer.
- Measure end-to-end trigger-to-audio latency for the intended sample rates and bit depths.
