# STM32F405 diagnostics

Separate PlatformIO project; the working blink project in the parent directory
is preserved. No LED blinking or external connections are used here.

Open this directory in VS Code, build, then enter ROM DFU with BOOT0 + RESET
as described in the [parent README](../README.md):

```powershell
pio run
pio run -e weact_f405 -t upload
```

Release BOOT0 and reset. Find the application COM port with `pio device list`,
then open it (replace COM7):

```powershell
pio device monitor -p COM7 -b 115200
```

Tests start when the USB terminal connects with DTR asserted. Each report
lists PASS/FAIL and a cumulative failure count. Send `r` to repeat immediately;
otherwise reports repeat every 10 seconds. Reconnecting also starts a run.
Reset clears counters and the flash baseline. Leave connected for a longer
soak test and retain the terminal output. An unexplained reset, hang or missing
report is also a failed observation, even if no FAIL line was printed.

## Coverage and limits

| Test | What it establishes |
|---|---|
| CPUID, family ID, UID, flash size | Identity registers; family ID is shared with F407, not proof of exact package/authenticity |
| Clock registers | HSE/PLL ready, expected PLL dividers and 168 MHz configuration |
| Integer and FPU operations | Small arithmetic smoke tests, not exhaustive CPU instruction coverage |
| Ordinary SRAM | Walking one/zero data and address-derived patterns over an owned 64 KiB buffer |
| CCM RAM | Same patterns over all 64 KiB at 0x10000000; CPU accesses only |
| Internal flash | Read-only CRC32 of all 1 MiB, compared with the first read of this boot; no known-good host checksum |
| SysTick/DWT | Timer interrupts and cycle counter progress; both derive from the same clock, so this does not independently measure oscillator accuracy |
| USB CDC | Interactive command/report traffic; not USB compliance or sustained bandwidth testing |

RAM tests overwrite only diagnostic scratch space and CCM. The other 64 KiB
of ordinary SRAM includes live program data, USB buffers, stack and heap and
is not exhaustively tested. This standalone project uses the default linker,
which places no objects in CCM; **do not merge the raw CCM test into firmware
that allocates CCM memory**. A complete SRAM test needs a dedicated startup
test that relocates execution state. Backup SRAM is not tested.

Flash is never erased/programmed by the diagnostics. CRC consistency can detect
changing reads, but cannot prove initial image correctness, retention across
power cycles or erase/write endurance. Firmware uploading itself writes flash.
No OTP, option bytes or system boot ROM are modified. ROM bootloader upload
exercises part of system ROM; there is no exhaustive ROM test here.

Still to verify separately: flash erase/write using an explicitly reserved
sector, DMA, RNG, watchdog recovery, RTC/LSE and backup supply, ADC/DAC
accuracy, GPIO continuity, UART/SPI/I2C loopbacks, SDIO/SD card, external SPI
flash (if fitted), I2S/DAC audio and latency, power rails and operation across
temperature/supply conditions. These need dedicated fixtures or procedures.
Passing this software test is useful bring-up evidence, not proof that every
MCU function works perfectly.

Reference: [ST STM32F405/407 datasheet](https://www.st.com/resource/en/datasheet/stm32f405rg.pdf)
(192 KiB SRAM including 64 KiB CCM, internal flash, CPU/FPU and peripherals).
The clock and USB setup is copied from the working parent project.

Build verification (2026-11-07): default DFU environment built successfully
with PlatformIO Core 6.2.0, ST STM32 20.0.0 and STM32 Arduino 3.0.0.
Flash: 21,716 bytes; ordinary SRAM: 70,188 bytes (includes scratch buffer).
The raw CCM test additionally uses 65,536 bytes, outside that SRAM figure.
Runtime results still require uploading to the board and inspecting the reports.
