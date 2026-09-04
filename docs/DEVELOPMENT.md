# Development Environment Setup

## Prerequisites

1. **Raspberry Pi Pico SDK**
   ```bash
   # Clone the SDK
   git clone https://github.com/raspberrypi/pico-sdk.git
   export PICO_SDK_PATH=$(pwd)/pico-sdk
   
   # Install ARM toolchain
   # Windows: Download from arm.com or use chocolatey
   #   choco install gcc-arm-embedded
   # macOS:
   #   brew install arm-none-eabi-gcc
   # Linux (Debian/Ubuntu):
   #   sudo apt-get install cmake gcc-arm-none-eabi libnewlib-arm-none-eabi
   ```

2. **CMake** (3.13+)
   ```bash
   # Windows: https://cmake.org/download or choco install cmake
   # macOS: brew install cmake
   # Linux: sudo apt-get install cmake
   ```

3. **Python 3.8+** (for sample generation and measurement scripts)
   ```bash
   pip install numpy scipy
   ```

4. **Serial monitor** (for latency logging)
   - Windows: PuTTY, Termite, or VS Code Serial Monitor
   - macOS/Linux: minicom, screen, or picocom

5. **Windows GUI dependencies** (optional but recommended on Windows)
   ```bash
   pip install pyserial
   ```

## Build and Flash

### Initial Build

```bash
cd firmware
mkdir build
cd build
cmake ..
make -j4
```

Output: `digi_stompbox.uf2` in the build directory.

### Flash to Pico

1. Connect Pico to USB while holding BOOTSEL button.
2. Wait for RPI-RP2 drive to appear.
3. Copy `.uf2` file to the drive.
4. Pico reboots and firmware runs.

### Rebuild Iteration

```bash
cd firmware/build
make -j4
# Copy .uf2 to Pico (repeat step 3 above)
```

## Serial Debug Output

Connect a USB-to-UART adapter to GP0 (TX) and GND (optional GP1 for RX if two-way comm needed), then open a serial terminal at 115,200 baud.

Alternatively, use Pico's native USB serial for printf() output if `pico_enable_stdio_usb` is enabled in CMakeLists.txt.

## Windows Debug GUI

The repository includes a Windows desktop GUI for development/testing:

- `tools/windows_gui/stompbox_debug_gui.py`
- `tools/windows_gui/stompbox_debug_gui.ps1`
- `tools/windows_gui/launch_windows_gui.ps1`
- `tools/windows_gui/launch_windows_gui.bat`

Features:

- COM port connect/disconnect
- Live serial log monitor
- Event counters for detector/audio milestones
- Real-time latency stats from log events
- Tap command and auto-tap test controls
- Sample profile command sender
- Log capture to file and offline latency analysis

Launch from PowerShell:

```powershell
cd tools/windows_gui
.\launch_windows_gui.ps1 -InstallDeps
```

The launcher now prefers a standard Windows Python installation (for example `Python312`) and avoids PlatformIO virtual-environment Python by default.

If your Python environment does not include `tkinter`, the launcher automatically falls back to the native PowerShell GUI.

You can explicitly force a backend:

```powershell
.\launch_windows_gui.ps1 -GuiBackend python
.\launch_windows_gui.ps1 -GuiBackend powershell
```

Or launch directly:

```powershell
python tools/windows_gui/stompbox_debug_gui.py
```

## Testing Workflow

### Phase 1: Tap Detection Only (No Audio)

1. Load firmware with tap detector stub enabled.
2. Tap on a piezo sensor and watch serial output for hit events.
3. Adjust ADC thresholds and debounce in `detector.c`.
4. Log hit timestamps to serial.

### Phase 2: Single Sample Playback

1. Preload a kick sample into RAM (hardcoded address initially).
2. On tap event, trigger audio playback.
3. Measure time from hit detection to first audio sample output.

### Phase 3: Latency Sweep

1. Generate test samples at multiple bit-depths and sample rates.
2. Play each sample and measure end-to-end latency.
3. Log results to CSV file on USB or SD card.

## Useful CMake Toggles

Add to `firmware/CMakeLists.txt` or pass via command line:

```cmake
# Enable USB serial output for printf()
target_compile_definitions(digi_stompbox PRIVATE PICO_STDIO_USB=1)

# Enable latency measurement (timestamp logging)
target_compile_definitions(digi_stompbox PRIVATE ENABLE_LATENCY_MEASUREMENT=1)

# Enable test mode (sine wave instead of sample playback)
target_compile_definitions(digi_stompbox PRIVATE TEST_SINE_MODE=1)
```

## Quick Commands Cheat Sheet

| Task | Command |
|------|---------|
| Clean build | `cd firmware/build && rm -rf * && cmake .. && make -j4` |
| Rebuild only | `cd firmware/build && make -j4` |
| Flash (after copy to RPI-RP2 drive) | Drag `.uf2` to RPI-RP2 |
| Monitor serial at 115200 baud | `minicom -D /dev/ttyUSB0 -b 115200` (or use PuTTY) |
| Generate test samples | `python ../tools/gen_test_samples.py` |
| Parse latency logs | `python ../tools/parse_latency_logs.py <logfile>` |

## Next Steps

1. Review [TESTING.md](TESTING.md) for the validation strategy.
2. Review [LATENCY_MEASUREMENT.md](LATENCY_MEASUREMENT.md) for measurement methodology.
3. Start with Phase 1 in the testing workflow above.
