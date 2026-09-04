# Latency Measurement Methodology

## Definition

**Total Tap-to-Audio Latency** = Time from piezo peak crossing ADC threshold to first non-zero audio sample output.

This latency is composed of:
1. **Detection latency** (~1–2 ms): ADC sample → peak detection algorithm.
2. **Scheduling latency** (~0.5–1 ms): Detection event → audio callback trigger.
3. **Buffer fill latency** (~2–5 ms): Audio buffer ready → first sample DAC output.

Total typical: 5–10 ms under normal conditions.

---

## Measurement Methods

### Method A: Oscilloscope (Most Accurate)

**Hardware:**
- Dual-channel digital oscilloscope or mixed-signal scope.
- Channel 1: Tap simulation signal (piezo input or GPIO trigger).
- Channel 2: Audio PWM output.

**Procedure:**
1. Set up probe on piezo analog input (after conditioning resistor).
2. Set up probe on audio output PWM (GPIO11).
3. Configure oscilloscope to trigger on rising edge of piezo signal.
4. Tap sensor and capture waveform.
5. Measure time delay from trigger to first rising edge in PWM output.

**Accuracy:** ±10 µs (depends on scope resolution).

**Example Measurement:**
```
Trigger event: 1.234 ms (rising edge of piezo input)
First PWM high: 1.241 ms
Latency:        7 µs
```

### Method B: Firmware Timestamps (Medium Accuracy)

**Hardware:**
- Pico with serial debug enabled.
- Serial monitor capturing log output at 115,200 baud.

**Procedure:**
1. Enable `ENABLE_LATENCY_MEASUREMENT` in CMakeLists.txt.
2. Modify `detector.c` to log ADC sample timestamp on every peak detection.
3. Modify `audio_playback.c` to log "first audio output" timestamp.
4. Tap sensor and capture serial log.
5. Calculate difference between logged timestamps.

**Accuracy:** ±100 µs (limited by UART baud rate and jitter).

**Code Example (detector.c):**
```c
// Log on ADC peak
uint32_t peak_time_us = time_us_32();
printf("[%u] ADC peak detected\n", peak_time_us);
```

**Code Example (audio_playback.c):**
```c
// Log on first output
uint32_t first_audio_time_us = time_us_32();
printf("[%u] First audio sample output\n", first_audio_time_us);
```

**Calculation:**
```
Latency_us = first_audio_time_us - peak_time_us
Latency_ms = Latency_us / 1000.0
```

### Method C: GPIO Toggling (Coarse, Real-Time)

**Hardware:**
- Oscilloscope observing two GPIO pins.
- GPIO A: Toggled by detector on hit.
- GPIO B: Toggled by audio_playback on first output.

**Procedure:**
1. In `detector.c`, toggle GPIO on hit detection.
2. In `audio_playback.c`, toggle GPIO on first output.
3. Oscilloscope measures time between GPIO transitions.

**Accuracy:** ±1 µs (GPIO toggle is deterministic).

**Code Example:**
```c
// In detector.c
gpio_put(DEBUG_GPIO_A, 1);  // Signal: hit detected
// ... do detection logic ...
gpio_put(DEBUG_GPIO_A, 0);

// In audio_playback.c
gpio_put(DEBUG_GPIO_B, 1);  // Signal: audio output started
// ... fill first audio buffer ...
gpio_put(DEBUG_GPIO_B, 0);
```

---

## Sample Preparation

### Generate Test Samples

Use `tools/gen_test_samples.py` to create test samples:

```bash
python tools/gen_test_samples.py \
  --output firmware/test_samples/ \
  --rates 22050 44100 \
  --depths 8 16 \
  --duration 0.2
```

Output:
```
firmware/test_samples/
  kick_22050_8bit.wav
  kick_44100_8bit.wav
  kick_44100_16bit.wav
  kick_22050_16bit.wav
  snare_22050_8bit.wav
  ...
```

### Sample Specifications

- **Format:** Mono PCM WAV
- **Duration:** 100–200 ms
- **Content:** Synthetic kick (100 Hz decay) or snare (band-limited noise)
- **Amplitude:** Normalized to 90% of full scale (leave 10% headroom)
- **Bit-depths:** 8-bit, 16-bit (24-bit if RAM permits)
- **Sample rates:** 22.05 kHz, 44.1 kHz (lower rates = lower latency due to fewer samples in buffer)

---

## Latency Sweep Procedure

### Step 1: Load Test Samples to Firmware

Embed one test sample at a time in firmware as a C array:

```c
// In firmware/src/samples.h
extern const uint8_t kick_44k1_16bit[];
extern const uint32_t kick_44k1_16bit_len;
```

Or use SD/SPI flash loader to dynamically fetch samples.

### Step 2: Capture Latency for Each Sample

For each sample format:

1. Flash firmware with sample loaded.
2. Tap piezo 10 times, recording latency measurements via method A, B, or C.
3. Log all measurements to CSV:
   ```
   sample, tap_number, latency_ms
   kick_44k1_16bit, 1, 8.2
   kick_44k1_16bit, 2, 7.9
   kick_44k1_16bit, 3, 8.5
   ...
   ```

### Step 3: Analyze Results

Run `tools/parse_latency_logs.py`:

```bash
python tools/parse_latency_logs.py latency_measurements.csv
```

Output:
```
Sample Format          | N   | Min    | Max    | Mean   | StdDev | Notes
---------------------- | --- | ------ | ------ | ------ | ------ | --------
kick_22050_8bit       | 10  | 4.1 ms | 5.2 ms | 4.7 ms | 0.3 ms | BEST
kick_22050_16bit      | 10  | 5.0 ms | 6.1 ms | 5.5 ms | 0.4 ms |
kick_44100_8bit       | 10  | 7.2 ms | 9.3 ms | 8.1 ms | 0.8 ms |
kick_44100_16bit      | 10  | 8.5 ms | 10.1ms | 9.2 ms | 0.6 ms | WORST
```

---

## Statistical Requirements

For each sample format, collect at least 10 measurements to ensure:
- Mean latency is stable (±0.5 ms between runs).
- Variance is acceptably low (std dev < 2 ms).
- No outliers >50% higher than mean (indicates occasional scheduling delay).

---

## Tools Location

- **Sample generator:** `tools/gen_test_samples.py`
- **Log parser:** `tools/parse_latency_logs.py`
- **Test sample directory:** `firmware/test_samples/`

---

## Expected Results

Based on Pico architecture:
- **22.05 kHz, 8-bit:** 4–6 ms latency (lower buffer size, fewer samples).
- **44.1 kHz, 8-bit:** 6–8 ms latency (standard rate, acceptable for live use).
- **44.1 kHz, 16-bit:** 8–12 ms latency (more data to move, more buffer overhead).

Target for busking use: **≤10 ms average latency** across the most common sample format (44.1 kHz, 16-bit).

---

## Troubleshooting

| Symptom | Likely Cause | Fix |
|---------|--------------|-----|
| Latency > 15 ms | Buffer size too large | Reduce `AUDIO_BUFFER_SIZE` in `audio_playback.c` |
| Latency highly variable (std dev > 3 ms) | Task preemption | Increase priority of audio callback |
| No audio output | Sample data not loaded | Verify sample address and size |
| Audio distortion | Clipping | Reduce playback amplitude in audio_playback.c |
| Serial output shows gaps | Baud rate too low | Increase to 230,400 or use USB serial |
