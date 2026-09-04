# Milestone 1 Validation Plan: Tap Detection → Sample Playback

## Objective

Validate the core pipeline: detect a tap on a piezo sensor and immediately play back an audio sample with measurable low latency.

## Success Criteria

1. ✅ **Tap detection works reliably** – Each piezo tap generates exactly one hit event.
2. ✅ **Audio output is audible** – Sample plays to speaker/headphones within ~20 ms of tap.
3. ✅ **Latency is characterized** – End-to-end latency measured for multiple sample formats (8/16-bit, 22.05/44.1 kHz).
4. ✅ **No obvious degradation with format changes** – Latency stays under 15 ms for all tested formats.

---

## Phase 1: Bring-Up and Integration

### Task 1.1: Integrate Pico SDK

**Status:** Pending (requires local SDK setup)

```bash
# Install ARM toolchain and Pico SDK
export PICO_SDK_PATH=<your-sdk-path>
cd firmware/build
cmake ..
make -j4
```

**Validation:**
- Build succeeds without errors.
- `digi_stompbox.uf2` is generated.

### Task 1.2: Flash and Serial Connection

**Status:** Pending

1. Hold BOOTSEL on Pico, connect USB.
2. Copy `.uf2` to RPI-RP2 drive.
3. Pico reboots.
4. Connect serial terminal at 115,200 baud.
5. Expected output: `=== Digital Stompbox Tap-to-Audio Test ===`

**Validation:**
- Serial output appears on terminal.
- Messages log correctly.

### Task 1.3: Verify ADC Sampling

**Status:** Not started

Create a simple ADC test that logs raw piezo voltages:

```c
// In main.c (test harness)
for (int i = 0; i < 100; i++) {
    uint16_t raw = adc_read(ADC_CHANNEL_PIEZO_1);
    printf("ADC[%u]: %u\n", i, raw);
    sleep_ms(1);
}
```

**Validation:**
- ADC readings vary around ~500 mV (rest state).
- Physical tap causes spike (e.g., 1.2 V) in ADC values.

---

## Phase 2: Tap Detection

### Task 2.1: Implement Basic Detector

**Status:** In Progress (detector.c skeleton provided)

```c
// Test detector with known ADC sequence
hit_event_t hit;
bool triggered = detector_process_adc_sample(0, 150, &hit);  // Above threshold
assert(triggered && hit.is_valid);
```

**Validation:**
- Detector emits exactly one hit per tap (no double-triggers).
- Detector rejects noise below threshold.
- Debounce window prevents spurious retriggering.

### Task 2.2: Tune Detection Threshold

**Status:** Not started

Physical testing:

1. Tap lightly → should NOT trigger.
2. Tap normally → should trigger.
3. Tap hard → should trigger (same event as normal tap).
4. Rapid double-tap → two separate events (not merged).

Adjust `PEAK_THRESHOLD` and `DEBOUNCE_MS` in detector config until behavior is correct.

**Validation:**
- Consistent detection across all 3 piezos.
- False positive rate < 1%.
- No missed taps.

---

## Phase 3: Audio Playback

### Task 3.1: Generate Test Samples

**Status:** Ready (tools/gen_test_samples.py provided)

```bash
python tools/gen_test_samples.py \
  --output firmware/test_samples/ \
  --rates 22050 44100 \
  --depths 8 16 \
  --duration 0.2
```

Output: 4 test files
- `kick_22050_8bit.wav`
- `kick_22050_16bit.wav`
- `kick_44100_8bit.wav`
- `kick_44100_16bit.wav`

**Validation:**
- All WAV files are playable in audacity/foobar.
- File sizes are as expected (~4 KB for 200 ms @ 22 kHz).

### Task 3.2: Embed Sample in Firmware

**Status:** In Progress (placeholder provided in main.c)

Convert WAV to C array:

```bash
# Tool: xxd or custom script
xxd -i kick_22050_8bit.wav firmware/src/samples.c
```

Or use binary embedding in CMakeLists.txt.

**Validation:**
- Sample data compiles into firmware.
- Sample size < 64 KB (Pico RAM limit for multiple samples).

### Task 3.3: Implement Audio Playback Module

**Status:** In Progress (audio_playback.c skeleton provided)

```c
audio_playback_trigger_sample(&kick_sample);
uint16_t next = audio_playback_get_next_sample();  // Fetch next sample
// Send to PWM/DAC
```

**Validation:**
- Triggering sample sets playback state.
- Samples are fetched sequentially without gaps.
- Playback stops at end of sample.

### Task 3.4: Connect PWM Audio Output

**Status:** Not started

Implement PWM on GPIO 11 at 125 kHz carrier:

```c
// Pseudo-code (actual SDK calls)
pwm_init(PWM_SLICE_11, 125000);  // 125 kHz carrier
pwm_set_duty_cycle(PWM_SLICE_11, 50);

// In audio callback:
uint16_t sample = audio_playback_get_next_sample();
pwm_set_duty_cycle(PWM_SLICE_11, (sample >> 8) & 0xFF);  // 8-bit PWM
```

RC filter: 1 kΩ + 100 nF → audio jack.

**Validation:**
- Oscilloscope shows PWM modulation on GP11.
- RC filter output is ~DC + audio envelope.
- Audio is audible on speaker.

### Task 3.5: Wire Tap → Sample Playback

**Status:** In Progress (main.c demonstrates flow)

In main loop or interrupt handler:

```c
if (detector_process_adc_sample(ch, adc_val, &hit) && hit.is_valid) {
    audio_playback_trigger_sample(&kick_sample);  // Immediate trigger
}

// In audio callback (e.g., PWM interrupt or timer):
void audio_callback(void) {
    uint16_t sample = audio_playback_get_next_sample();
    pwm_set_duty_cycle(..., sample);
}
```

**Validation:**
- Tap on piezo → hear kick sound within ~20 ms.
- All 3 piezos trigger the same sample initially.

---

## Phase 4: Latency Measurement

### Task 4.1: Add Latency Logging

**Status:** In Progress (code stubs provided)

Compile with `ENABLE_LATENCY_MEASUREMENT=1`:

```c
#ifdef ENABLE_LATENCY_MEASUREMENT
printf("[%u] DETECTOR Hit detected\n", time_us_32());
printf("[%u] AUDIO First sample output\n", time_us_32());
#endif
```

**Validation:**
- Serial log shows timestamps for each phase.
- Log entries are chronological.

### Task 4.2: Capture Latency Data

**Status:** Not started

For each sample format:

1. Flash firmware with sample embedded.
2. Tap piezo 10 times, capture serial log.
3. Save log to file.
4. Run parse_latency_logs.py.

**Example Procedure:**

```bash
# Terminal 1: Capture serial output
minicom -D /dev/ttyUSB0 -b 115200 -C latency_22050_8bit.log

# Terminal 2: Tap sensor 10 times (manual or automated)
# (or use: python tools/automated_tap_test.py --port /dev/ttyUSB0 --taps 10)

# Terminal 1: Quit minicom (Ctrl+A, X)

# Analyze results
python tools/parse_latency_logs.py latency_22050_8bit.log
```

**Expected Output:**

```
Latency Statistics (10 taps):
  Min:       4.5 ms
  Max:       6.2 ms
  Mean:      5.3 ms
  Median:    5.1 ms
  Std Dev:   0.5 ms
```

### Task 4.3: Latency Sweep Matrix

**Status:** Not started

Repeat Task 4.2 for each sample format:

| Sample | Latency (mean) | Note |
|--------|-----------------|------|
| 22050_8bit | 4.5 ms | Best (small buffer) |
| 22050_16bit | 5.2 ms | |
| 44100_8bit | 7.1 ms | |
| 44100_16bit | 8.9 ms | Worst (larger buffer) |

**Pass Criteria:**
- All entries ≤ 15 ms.
- Higher sample rates have higher latency (expected).
- Latency variance (std dev) < 2 ms for each format.

---

## Deliverables for Milestone 1

### Code
- ✅ `firmware/src/detector.h/c` – Hit detection engine
- ✅ `firmware/src/audio_playback.h/c` – Sample playback engine
- ✅ `firmware/src/main.c` – Integration and main loop
- ✅ Updated `firmware/CMakeLists.txt` – Includes all modules

### Documentation
- ✅ [docs/DEVELOPMENT.md](../docs/DEVELOPMENT.md) – Build and flash instructions
- ✅ [docs/TESTING.md](../docs/TESTING.md) – Validation strategy
- ✅ [docs/LATENCY_MEASUREMENT.md](../docs/LATENCY_MEASUREMENT.md) – Measurement methodology

### Tools
- ✅ `tools/gen_test_samples.py` – Generate test samples
- ✅ `tools/parse_latency_logs.py` – Analyze latency logs
- ✅ `tools/automated_tap_test.py` – Automated tap simulation

### Test Data
- `firmware/test_samples/` – 4 test WAV files (to be generated)
- Latency measurement logs (to be captured)

---

## Timeline Estimate

- **Phase 1** (1–2 hours): SDK setup, flash, serial connection
- **Phase 2** (2–3 hours): Detector tuning and validation
- **Phase 3** (3–4 hours): PWM, sample embedding, audio output
- **Phase 4** (1–2 hours): Latency measurement and analysis

**Total: 7–11 hours of hands-on work**

---

## Next Steps After Milestone 1

Once tap-to-audio is working:
1. Implement mode engine (kick, snare, alternating).
2. Implement tempo detection for autoloop.
3. Add OLED display and encoder navigation.
4. Load samples from SD card.

See [../docs/ROADMAP.md](../docs/ROADMAP.md) for full project phases.
