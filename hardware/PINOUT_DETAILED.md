# Raspberry Pi Pico W – Final Hardware Pin Table

## Power

| Function | Pin | Signal |
|----------|-----|--------|
| GND | 3, 8, 13, 18, 23, 28, 33, 38, 43 | GND |
| 3V3 rail | 36 | 3V3_OUT |
| USB 5V input | 40 | VBUS |

## OLED display

| Function | Pico GPIO | Physical Pin | Notes |
|----------|-----------|--------------|-------|
| oled_sda | GP0 | 1 | I2C SDA |
| oled_scl | GP1 | 2 | I2C SCL |
| GND | GND | 3 | OLED ground |
| 3V3-5V | 3V3_OUT | 36 | Prefer 3.3V |

## User controls

| Function | Pico GPIO | Physical Pin | Notes |
|----------|-----------|--------------|-------|
| encoder_tra | GP2 | 4 | Rotary encoder A |
| encoder_trb | GP3 | 5 | Rotary encoder B |
| encoder_push | GP4 | 6 | Encoder push button |
| confirm | GP5 | 7 | Confirm / select button |
| back | GP6 | 9 | Back / cancel button |

## Force sensor input

| Function | Pico GPIO | Physical Pin | Notes |
|----------|-----------|--------------|-------|
| Force sensor / FSR 1.5" | GP28 | 34 | Required input for foot-pressure / long-press detection; use ADC2 to read the FSR divider |

## Analog inputs

| Function | Pico GPIO | Physical Pin | ADC Channel | Notes |
|----------|-----------|--------------|-------------|-------|
| Main piezo conditioned output | GP26 | 31 | ADC0 | Primary trigger input |
| Optional second piezo conditioned output | GP27 | 32 | ADC1 | Optional secondary trigger input |
| Force sensor / FSR 1.5" | GP28 | 34 | ADC2 | Required pressure input |

## Audio / status outputs

| Function | Pico GPIO | Physical Pin | Notes |
|----------|-----------|--------------|-------|
| Tempo LED | GP8 | 11 | Status LED / PWM |
| Status LED 1 | GP9 | 12 | Status output |
| Status LED 2 | GP10 | 14 | Status output |
| Audio PWM | GP11 | 15 | Main audio output |
| Audio PWM 2 | GP12 | 16 | Optional secondary audio output |

## SPI storage bus

| Function | Pico GPIO | Physical Pin | Notes |
|----------|-----------|--------------|-------|
| SD MOSI | GP19 | 25 | SPI0 MOSI |
| SD MISO | GP16 | 21 | SPI0 MISO |
| SD SCK | GP18 | 24 | SPI0 SCK |
| SD CS | GP17 | 22 | SD chip select |
| Flash CS | GP20 | 26 | External flash chip select |

## Force sensor circuit

Use a simple voltage-divider with the Pololu 1.5" FSR on ADC2:

- 3V3 -> FSR -> ADC2 node -> 47 kΩ -> GND
- Optional 100 nF capacitor from ADC2 node to GND for noise filtering
- This gives a pressure-dependent analog voltage for tap, hold, and long-press detection
- No trim pot is required for the first build; tune thresholds in firmware instead

## Optional second piezo circuit

The optional second piezo can be wired directly to ADC1 with the same front-end pattern used for the main piezo input:

- Piezo -> 100 kΩ series resistor -> ADC1 node
- ADC1 node -> 1 µF capacitor -> GND (AC coupling / DC blocking)
- Optional 100 nF capacitor from ADC1 node to GND for extra noise filtering
- This input is optional and can be left unpopulated if only the main trigger input is needed
- Recommended part values: 100 kΩ, 1 µF, 100 nF; 100 kΩ may be through-hole or SMD thick-film

## PCB component list (through-hole and SMD variants)

### Power and decoupling

| Function | Recommended value | Through-hole option | SMD option | Notes |
|----------|-------------------|--------------------|-----------|-------|
| Bulk input decoupling | 100 µF, 16 V, low ESR | 100 µF electrolytic | 100 µF tantalum / polymer | Near USB or 5V input |
| Local 3V3 bulk | 10 µF, 10 V | 10 µF electrolytic | 10 µF X5R/X7R ceramic | Pico 3V3 rail |
| MCU decoupling | 100 nF, 50 V | 100 nF film or ceramic | 100 nF X7R ceramic | Place close to Pico 3V3/GND |
| Additional rail decoupling | 1 µF, 25 V | 1 µF electrolytic | 1 µF X7R/X5R | For OLED / logic stability |
| USB input protection | 0.1 µF + 1 µF | ceramic + electrolytic | X7R + polymer | Optional input filtering |

### Audio output

| Function | Recommended value | Through-hole option | SMD option | Notes |
|----------|-------------------|--------------------|-----------|-------|
| PWM output RC filter | 1 kΩ, 1/4 W | 1 kΩ carbon film | 1 kΩ thick-film | Series resistor for PWM low-pass |
| PWM filter capacitor | 100 nF, 50 V | 100 nF film | 100 nF X7R | RC low-pass to audio jack |
| Output coupling cap | 4.7 µF, 16 V | 4.7 µF electrolytic | 4.7 µF tantalum / X5R | Optional AC coupling |
| Output resistor | 47 Ω to 100 Ω | 47 Ω / 100 Ω resistor | 47 Ω / 100 Ω thick-film | Optional damping / load resistor |

### Piezo / analog conditioning

| Function | Recommended value | Through-hole option | SMD option | Notes |
|----------|-------------------|--------------------|-----------|-------|
| Piezo input protection resistor | 100 kΩ, 1/4 W | 100 kΩ metal film | 100 kΩ thick-film | Optional series resistor |
| Piezo AC coupling cap | 1 µF, 16 V | 1 µF electrolytic | 1 µF X7R/X5R | If needed after analog board |
| ADC filter cap | 100 nF, 50 V | 100 nF film | 100 nF X7R | Good near ADC pins |
| FSR pull-down | 47 kΩ, 1/4 W | 47 kΩ metal film | 47 kΩ thick-film | Divider to GND |
| FSR optional smoothing cap | 100 nF, 50 V | 100 nF film | 100 nF X7R | Smoother pressure readings |

### LED and controls

| Function | Recommended value | Through-hole option | SMD option | Notes |
|----------|-------------------|--------------------|-----------|-------|
| LED current limit | 220 Ω to 470 Ω, 1/4 W | 220 Ω / 330 Ω resistor | 220 Ω / 330 Ω thick-film | For status LEDs |
| Tempo LED resistor | 220 Ω to 330 Ω | 220 Ω / 330 Ω | 220 Ω / 330 Ω | If LED brightness is high |
| Encoder pull-ups | 10 kΩ, 1/4 W | 10 kΩ resistor | 10 kΩ thick-film | Optional if module lacks internal pull-ups |
| Button pull-ups | 10 kΩ, 1/4 W | 10 kΩ resistor | 10 kΩ thick-film | For confirm/back/encoder push |
| Debounce filter cap | 10 nF to 100 nF | 10 nF ceramic | 10 nF / 100 nF X7R | Optional on noisy inputs |

### OLED and I2C

| Function | Recommended value | Through-hole option | SMD option | Notes |
|----------|-------------------|--------------------|-----------|-------|
| I2C pull-up | 4.7 kΩ, 1/4 W | 4.7 kΩ resistor | 4.7 kΩ thick-film | Use if module does not include them |
| I2C decoupling | 100 nF, 50 V | 100 nF ceramic | 100 nF X7R | Close to OLED supply |

### Storage bus

| Function | Recommended value | Through-hole option | SMD option | Notes |
|----------|-------------------|--------------------|-----------|-------|
| SD/Flash SPI series resistors | 22 Ω to 100 Ω | 22 Ω / 47 Ω resistor | 22 Ω / 47 Ω thick-film | Optional signal damping |
| SPI decoupling | 100 nF, 50 V | 100 nF ceramic | 100 nF X7R | Near storage device |
| Flash/SD bypass | 1 µF, 25 V | 1 µF electrolytic | 1 µF X7R | Optional local stabilization |

### Recommended capacitor dielectric notes

- Use X7R or X5R for small ceramic decoupling and ADC smoothing
- Use C0G/NP0 if precise timing or high-frequency filtering is needed
- Use polypropylene film for cleaner analog audio or high-Q filtering where audio purity matters
- Avoid electrolytics for tight high-frequency decoupling; use ceramics close to the chip
- Use low-ESR tantalum/polymer only when needed for bulk storage or audio rails

### Suggested first-pass PCB BOM

For a first proto/mainboard revision, a good practical set is:

- 1x 100 µF electrolytic, 16 V
- 2x 10 µF ceramic, 10 V, X5R/X7R
- 10x 100 nF ceramic, 50 V, X7R
- 2x 1 µF ceramic, 25 V, X7R
- 1x 47 kΩ resistor, 1/4 W
- 1x 1 kΩ resistor, 1/4 W
- 3x 220 Ω to 330 Ω resistors, 1/4 W
- 2x 4.7 kΩ resistors, 1/4 W
- 2x 10 kΩ resistors, 1/4 W
- 1x 100 nF film capacitor (optional analog filtering)

This is a sensible prototype set that is easy to buy in both through-hole and SMD formats.

## Full signal map

| GPIO | Physical | Function |
|------|----------|----------|
| 0 | 1 | oled_sda |
| 1 | 2 | oled_scl |
| 2 | 4 | encoder_tra |
| 3 | 5 | encoder_trb |
| 4 | 6 | encoder_push |
| 5 | 7 | confirm |
| 6 | 9 | back |
| 7 | 10 | Reserved / spare digital input |
| 8 | 11 | Tempo LED |
| 9 | 12 | Status LED 1 |
| 10 | 14 | Status LED 2 |
| 11 | 15 | Audio PWM |
| 12 | 16 | Audio PWM 2 |
| 16 | 21 | SD MISO |
| 17 | 22 | SD CS |
| 18 | 24 | SD SCK |
| 19 | 25 | SD MOSI |
| 20 | 26 | Flash CS |
| 26 | 31 | Main piezo conditioned (ADC0) |
| 27 | 32 | Optional second piezo conditioned (ADC1) |
| 28 | 34 | Force sensor FSR (ADC2) |
| — | 36 | 3V3_OUT |
| — | 40 | VBUS |
| — | 3, 8, 13, 18, 23, 28, 33, 38, 43 | GND |

