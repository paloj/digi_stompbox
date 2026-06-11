# Low-Latency Design Notes

## Latency Targets

- Trigger-to-audio-start perceived as immediate for live playing.
- Practical engineering target: keep total pipeline latency under about 10 ms where feasible.

## Main Contributors to Latency

1. Sensor detection delay
2. Event processing and scheduling delay
3. Audio buffer size and output driver latency
4. Sample fetch delay (storage to RAM)

## Design Rules

1. Keep active samples in RAM
- SD and SPI flash are for loading/caching, not live per-hit reads.

2. Avoid dynamic allocation in real-time paths
- Use static buffers and pools.

3. Minimize buffer sizes carefully
- Smaller audio buffers reduce latency but increase CPU pressure.
- Tune for glitch-free playback under peak load.

4. Separate priorities
- Audio and hit detection at highest priority.
- UI and storage tasks at lower priority.

5. Use fixed-point where practical
- Can reduce CPU overhead on small MCUs.

## Suggested Measurements

- Timestamp at hit detection
- Timestamp at sample trigger scheduling
- Timestamp at first non-zero audio frame in output buffer
- Record min/avg/max over stress scenarios

## Risk Areas

- False triggers from piezo ringing
- SD card read jitter causing load stalls
- UI drawing impacting timing when not properly isolated

## Mitigations

- Robust hit detector with ring suppression window
- Preload and cache strategy before entering live play
- Time-budgeted UI refresh (or decimated frame updates)
