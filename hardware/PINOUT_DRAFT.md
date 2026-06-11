# Pinout Draft (Raspberry Pi Pico)

This file is a placeholder for final pin mapping.

## Suggested Allocation Strategy

- Reserve low-noise ADC-capable pins for piezo inputs
- Reserve one ADC channel for optional force sensor
- Use one SPI bus for SD and SPI flash with separate chip selects
- Keep I2C pins for OLED isolated from noisy outputs
- Assign interrupt-capable pins to encoder channels and footswitch

## To Be Defined

- Final GPIO/ADC pin numbers
- Audio output interface selection (PWM vs I2S DAC)
- LED PWM-capable pin usage
