# Hardware Planning Notes

## Main Components

- Raspberry Pi Pico
- 3x piezo sensors
- I2C OLED display (1" to 3")
- Rotary encoder with push
- Durable footswitch
- Potentiometer (output level)
- SD card reader
- SPI flash module
- Audio output jack
- Tempo/status LEDs
- USB-C power input

Optional:
- 18650 battery subsystem
- Force sensor
- Gyro sensor (future)

## Interface Intent (Draft)

- Piezos -> ADC inputs via proper conditioning network
- OLED -> I2C
- Encoder -> GPIO interrupts
- SD card -> SPI
- SPI flash -> SPI (shared bus possible with separate CS)
- LEDs -> GPIO/PWM
- Audio out -> chosen DAC/PWM/I2S frontend into output stage

## Pinout and Integration

See [PINOUT_DETAILED.md](PINOUT_DETAILED.md) for a comprehensive pin map, component connections, signal conditioning, and design guidelines.

## Notes

- Analog mode circuitry exists already and is outside this repo scope.
- Mechanical stomp surface and sensor mounting strongly affect detection quality.
