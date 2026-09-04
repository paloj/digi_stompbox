# OLED Settings Menu

The DIYSER 1.3-inch OLED uses a three-line list: a title line, two selectable rows, and a small scroll indicator. The selected row is inverted. `encoder_tra` / `encoder_trb` move the selection, `encoder_push` or `confirm` activates it, and `back` returns without changing an unconfirmed value.

## Performance Screen

The default screen is intentionally sparse for live use:

```
KICK              120 BPM
kick.wav
FSR: ready       SD: ready
```

It displays the active playback mode, current or detected tempo, sample name, and compact input/storage status. A short confirmation message temporarily replaces the status row after loading, saving, or calibrating.

## Main Menu

```
Playback          >
Samples           >
Crossfade         >
Presets           >
Inputs            >
Output            >
Diagnostics       >
System            >
```

## Playback

- `Mode`: Kick, Snare, Alternating, Kick Autoloop, Snare Autoloop, or Alternating Autoloop.
- `Tempo`: 40-240 BPM manual tempo; autoloop can replace it after enough taps.
- `Autoloop`: enable/disable the tempo scheduler.
- `Quantize`: start loop changes at the next beat when enabled.

## Samples

- `Sample 1`: active main sample, normally kick.
- `Sample 2`: active alternating sample, normally snare.
- `Browse SD`: asynchronously scans `/samples` on the SD card and assigns a compatible WAV to the selected sample slot.
- `Test Sample`: play Sample 1 or Sample 2 without a stomp input; stop returns the DAC to silence.
- `Editor (future)`: placeholder only. Editing, trimming, normalizing, and conversion belong in the Windows tool until there is sufficient RAM and UI capacity.

Only preloaded RAM samples are allowed in active performance playback. SD browsing and loading show `Loading...` and must not run in the audio callback.

## Crossfade

- `Preset`: Instant (0 ms), Tight (15 ms), Natural (50 ms), Long (120 ms).
- `Same Sample`: retrigger fade for Sample 1 -> Sample 1 or Sample 2 -> Sample 2.
- `Sample 1 to 2`: directional fade for kick -> snare.
- `Sample 2 to 1`: directional fade for snare -> kick.

Selecting a preset sets all three durations. Editing any individual duration makes it a custom crossfade configuration. The menu displays duration in milliseconds; valid values are 0-500 ms in 5 ms steps. Crossfades mix the old and new voices, rather than stopping the old long sample when tempo changes.

## Presets

There are eight named user slots. Each preset stores mode, tempo/autoloop behavior, selected sample names, all crossfade durations, input thresholds, output configuration, and display brightness.

- `Load`: select an occupied slot and confirm.
- `Save`: select a slot, confirm overwrite when occupied.
- `Rename`: placeholder until persistent SD preset storage is implemented.

The current firmware API preserves presets in RAM. The future storage service must serialize them to `/presets/preset_01.cfg` through `/presets/preset_08.cfg` and restore them at boot.

## Inputs

- `Main Piezo`: ADC0 threshold and debounce calibration.
- `Piezo 2`: ADC1 enable/threshold; disabled input is ignored by the mode engine.
- `Force Sensor`: ADC2 pressure threshold and long-press duration.
- `Calibrate`: records idle ADC values, then guides the user through a stomp and a held foot press; confirmation writes proposed thresholds into the current settings.

## Output

- `Output Gain`: digital gain, 0-100%.
- `Mono Mix`: duplicate/mix the active mono sample appropriately for the CS4344 stereo DAC output.
- `DAC Status`: CS4344/I2S clock and buffer health, read-only.

## Diagnostics

- `Input Monitor`: live ADC0, ADC1, and ADC2 values with trigger indications.
- `Audio Monitor`: active/fading voice, buffer fill, underrun count, and DAC clock status.
- `Latency Test`: runs a selected preloaded sample profile and logs hit-to-first-frame timing to USB serial.
- `SD Status`: card mounted state, free space, sample count, and last load error.
- `Firmware Info`: firmware version and build identity.

## System

- `Display`: brightness and idle timeout.
- `Factory Reset`: require a deliberate hold-to-confirm action; restores defaults but does not erase sample files.
- `Firmware Info`: read-only version/build data.

## Implementation Boundaries

`ui.c` owns cursor movement, screen selection, and menu actions. `settings.c` owns the active configuration and RAM preset slots. The future `sample_store.c`, `dac_i2s.c`, `sensors.c`, and persistent preset store execute deferred work requested by menu actions. OLED rendering, SD scans, file reads, preset writes, and calibration must run outside the audio buffer callback.