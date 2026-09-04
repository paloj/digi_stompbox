# Testing and Validation Strategy

## Overview

Testing is divided into three phases:
1. **Tap Detection** – Validate piezo sensor reading and hit classification.
2. **Sample Playback** – Confirm audio output and basic latency.
3. **Latency Characterization** – Measure end-to-end latency with different sample formats.

---

## Phase 1: Tap Detection Validation

### Goal
Ensure that piezo hits are reliably detected with minimal false positives and that detection latency is predictable.

### Method
1. Load firmware with `detector.c` stub active and serial output enabled.
2. Physically tap each piezo sensor 5–10 times.
3. Capture serial output log showing detected hits and their timestamps.

### Expected Output

```
[T=0ms] Piezo 1 hit detected, level=450
[T=5ms] Piezo 1 hit detected, level=480
[T=2340ms] Piezo 2 hit detected, level=320
...
```

### Acceptance Criteria
- Each physical tap generates exactly one detected hit (no double-triggers within 50 ms).
- Hit detection latency from ADC sample to detection event ≤ 5 ms.
- False positive rate (untapped channels) < 1 per 100 taps.

### Tuning Parameters (in `detector.c`)
- `PEAK_THRESHOLD` – Minimum ADC level to trigger a hit.
- `DEBOUNCE_MS` – Minimum time between hits on same channel.
- `ENVELOPE_DECAY_TIME_MS` – Decay time for false-positive filtering.

---

## Phase 2: Sample Playback Validation

### Goal
Confirm audio path works end-to-end: tap → trigger → audible kick/snare.

### Method

1. **Prepare test sample:**
   - Generate a short kick sample (mono, 16-bit, 44.1 kHz, ~200 ms duration).
   - Place in firmware as hardcoded array or embed via binary include.

2. **Build and flash firmware** with `audio_playback.c` enabled.

3. **Connect audio output** to a speaker or headphones.

4. **Tap and listen:**
   - Tap piezo → should hear kick sound with low latency.
   - Tap multiple piezos → all trigger same sample initially.

### Expected Behavior
- Sound is audible within ~20 ms of tap.
- No audio clipping or distortion.
- Sound plays to completion or loops as expected.

### Measurement
Connect oscilloscope to audio PWM output (GP11) and log:
- Time from tap GPIO trigger to first non-zero PWM sample.
- Total playback duration and envelope shape.

---

## Phase 3: Latency Characterization

### Goal
Quantify end-to-end latency across different sample bit-depths and sample rates.

### Test Matrix

| Sample Rate | Bit-Depth | Duration | Format |
|-------------|-----------|----------|--------|
| 22.05 kHz | 8-bit | 100 ms | mono PCM |
| 44.1 kHz | 8-bit | 100 ms | mono PCM |
| 44.1 kHz | 16-bit | 100 ms | mono PCM |
| 22.05 kHz | 16-bit | 100 ms | mono PCM |

### Measurement Setup

**Hardware:**
- Oscilloscope connected to:
  - Piezo analog input (to trigger measurement)
  - Audio PWM output (to detect playback start)
- Serial debug output logging timestamps

**Software:**
- Firmware in `ENABLE_LATENCY_MEASUREMENT` mode logs:
  - ADC sample timestamp (when piezo peak detected)
  - Hit event timestamp (after detection algorithm)
  - Trigger timestamp (when audio callback schedules playback)
  - First audio sample timestamp (when DAC/PWM emits sound)

### Data Collection

1. Tap each test sample 10 times, recording:
   - Oscilloscope capture (for visual verification)
   - Serial log with timestamps
   - Audio output waveform

2. Run [parse_latency_logs.py](../tools/parse_latency_logs.py) to extract:
   - Min/max/mean latency
   - Latency variance
   - Latency distribution histogram

### Example Output

```
Sample: kick_44k1_16bit.wav
  Tap count: 10
  Mean latency: 8.3 ms
  Min latency:  6.2 ms
  Max latency:  11.1 ms
  Std Dev:      1.8 ms

Sample: kick_22k05_8bit.wav
  Tap count: 10
  Mean latency: 5.1 ms
  Min latency:  4.8 ms
  Max latency:  6.9 ms
  Std Dev:      0.7 ms
```

### Acceptance Criteria
- All samples playback with latency ≤ 15 ms.
- Lower sample rates / bit-depths have lower latency (as expected).
- Latency variance (std dev) ≤ 3 ms for repeatable behavior.

---

## Test Artifacts

### Required Files

- **Test samples:** `firmware/test_samples/` directory with kick/snare at multiple rates/depths.
- **Test harness:** `firmware/src/detector.c` and `audio_playback.c` (stubs with printf logging).
- **Serial log:** Captured from minicom/PuTTY during each test phase.
- **Latency report:** CSV with min/max/mean for each sample type.

### Log Format

Each line in serial log:
```
[TIME_MS] [SOURCE] [MESSAGE]
[0] [ADC] Piezo 1 peak detected at ADC=512
[1] [DETECTOR] Hit event: channel=1, level=512
[2] [AUDIO] Trigger sample: kick_44k1_16bit
[3] [DAC] First audio frame output
```

---

## Regression Testing

After each major firmware change:
1. Re-run Phase 1 (tap detection).
2. Re-run Phase 2 (playback basic).
3. If latency-critical changes, re-run Phase 3.

---

## Future Enhancements

- Automated tap simulation via GPIO bit-banging (removes manual tapping variability).
- Capture log data directly to SD card for large datasets.
- Statistical anomaly detection (flag outliers in latency distribution).
- Mode-specific latency testing (e.g., alternating kick/snare latency).
