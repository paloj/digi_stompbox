# WeAct STM32F405 bring-up

Mixer and persistent settings: [volumes, Mono/Stereo, pan, Info and Flash settings](audio_latency/MIXER_SETTINGS.md).

Foot control: [Manual / follow / continue / loop, foot rate, BPM and tap tempo](audio_latency/FOOT_CONTROL.md).

Current groove player: [10 piezo-stepped grooves, hihat/ride and crash](audio_latency/GROOVES.md).

Current panel test: [OLED + EC11 + buttons and play-mode menu](audio_latency/PANEL_WIRING.md).

Audio bring-up: [PCM5102A + LM393 audio latency test](audio_latency/README.md)
includes its own PlatformIO project and ADC feedback wiring, alternating
kick/snare measurement, and a live mode without the measurement holdoff.

The LED blink has been confirmed working on the user's board. For the next
step, open the separate [diagnostics project](diagnostics/README.md) to run
RAM, CPU, clock and read-only flash checks over USB.

Standalone VS Code + PlatformIO test for the **WeAct Studio STM32F405RGT6
64-pin CoreBoard**. Blinks the onboard blue LED (500 ms on / 500 ms off)
and prints `Hello World from WeAct STM32F405! uptime_ms=...` once per second
over native USB CDC while a serial monitor is connected. No audio hardware
or external wiring is needed.

This is the current prototype's first test. `../Prototype_1/` is the preserved
ESP32-C3 plan, never built; `../firmware/` contains earlier Pico work. Neither
is moved or reused by this project.

## Setup and build

1. Install VS Code and the **PlatformIO IDE** extension.
2. Open **this directory** (`Prototype_2_STM32F405`) as the PlatformIO project.
3. Run PlatformIO **Build**, or use its terminal:

```powershell
pio run
```

From the repository root, use `pio run -d Prototype_2_STM32F405`.
The pinned `ststm32@20.0.0` platform uses the STM32 Arduino core with
`genericSTM32F405RG`; the first build downloads its toolchain/framework.
Build outputs stay in the ignored `.pio/` directory.

## Upload over USB (default)

Connect the board's USB-C port with a data-capable cable. Enter the STM32 ROM
DFU bootloader: hold **BOOT0**, press and release **RESET**, then release
BOOT0. Windows should enumerate **STM32 BOOTLOADER** (USB VID:PID `0483:df11`).
Use BOOT0, not the PC13 user button.

```powershell
pio run -e weact_f405 -t upload
```

PlatformIO uses `dfu-util`. If Windows reports a driver/access error, install
the WinUSB driver for **STM32 BOOTLOADER** using Zadig; select only that DFU
device, not the running application's COM port. Close the serial monitor
before uploading. After upload, release BOOT0 and press RESET to run the app.
Repeat the BOOT0/reset sequence for subsequent uploads; this example does
not implement automatic reboot into DFU. No custom bootloader is required.

Alternatively, connect an external ST-Link: SWDIO to PA13, SWCLK to PA14,
common GND and the probe's target-voltage reference to 3.3 V (NRST optional).
Power the board through USB; do not connect a second power output from the
probe. Build/upload with `pio run -e weact_f405_stlink -t upload`.

## USB Hello World

With BOOT0 released, reset the board and find its application COM port:

```powershell
pio device list
pio device monitor -p COM7 -b 115200
```

Replace `COM7` with the actual port. PlatformIO asserts DTR via
`monitor_dtr = 1`; other terminals should also assert DTR. 115200 is a
terminal setting, not the USB transfer rate. The application CDC COM port
and the ROM DFU device are different USB modes. No USB-to-UART adapter is
needed. Output repeats so opening the terminal late does not miss it.
The blink never waits for a terminal connection.

If no COM port appears, check that BOOT0 is released, reset, and verify the
USB data cable. Confirm the MCU is F405RG and the board has an 8 MHz crystal;
this project is not configured for the F411/F412/F446 versions.

## Verified board configuration

| Item | Configuration |
|---|---|
| User LED | PB2, active HIGH (not a generic board LED alias) |
| USB FS | PA11 D-, PA12 D+, native USB-C connector |
| HSE crystal | 8 MHz |
| CPU / USB clock | 168 MHz / 48 MHz, PLL M=8, N=336, P=2, Q=7 |
| Framework | STM32 Arduino; CDC enabled with `PIO_FRAMEWORK_ARDUINO_ENABLE_CDC` and `USBCON`; `Serial` maps to USB |
| Flash / ordinary SRAM | 1 MiB / 128 KiB in the PlatformIO board definition; the MCU's additional 64 KiB CCM is not used here |

`src/clock.cpp` overrides the generic variant's internal-HSI clock setup
to use the board's crystal for USB timing. Setting `HSE_VALUE` alone would
not change the generic clock's source. `src/main.cpp` uses wrap-safe millis
timers and only writes serial data when the host is connected.

Sources checked on 2026-11-07:

- [WeAct board configuration](https://github.com/WeActStudio/WeActStudio.STM32F4_64Pin_CoreBoard/blob/42cdd4dded606318afc698618b3414bfa8420540/Examples/STM32F405/mpy/WeActStudio_F405RG/mpconfigboard.h): PB2 polarity, 8 MHz HSE and PLL configuration.
- [WeAct USB configuration](https://github.com/WeActStudio/WeActStudio.STM32F4_64Pin_CoreBoard/blob/42cdd4dded606318afc698618b3414bfa8420540/Examples/STM32F405/HAL/02-MSC/USB_DEVICE/Target/usbd_conf.c): PA11/PA12 USB FS.
- [PlatformIO generic F405RG](https://docs.platformio.org/en/latest/boards/ststm32/genericSTM32F405RG.html): board ID, Arduino framework and DFU/ST-Link support.
- [STM32duino USB options](https://stm32duino.github.io/dev/Tools-menu/#usb-support): CDC and generic `Serial` behavior.
- [STM32duino 3.0.0 generic clock](https://github.com/stm32duino/Arduino_Core_STM32/blob/3.0.0/variants/STM32F4xx/F405RGT_F415RGT/generic_clock.c): default HSI source overridden here.

## Validation

Built successfully on Windows on 2026-11-07 with PlatformIO Core 6.2.0,
ST STM32 20.0.0, STM32 Arduino 3.0.0 and GCC 12.3.1:
`pio run -d Prototype_2_STM32F405` (default `weact_f405` environment).
Flash: 24,324 bytes; RAM: 4,728 bytes. ELF inspection confirmed USB CDC,
`SerialUSB` and the strong `SystemClock_Config` override are linked.
The optional ST-Link upload environment has not been tested with a probe.

Hardware acceptance remains to be checked on the physical board: flash,
observe the 1 Hz LED cycle, open the CDC port and verify increasing uptime,
then close the monitor and confirm the LED continues blinking.
