# Mode Definitions

## 1) kick
- Every valid stomp triggers kick sample.

## 2) snare
- Every valid stomp triggers snare sample.

## 3) kick+snare_alternating
- Valid stomps alternate between kick and snare.
- Initial hit defaults to kick.

## 4) kick+autoloop
- User taps set tempo from recent intervals.
- Kick repeats automatically at detected tempo.
- Additional taps can re-lock tempo.

## 5) snare+autoloop
- Same as kick+autoloop, but snare sample is looped.

## 6) kick+snare_alternating_autoloop
- Initial taps establish tempo.
- Auto scheduler runs alternating kick/snare at locked tempo.
- Manual taps can re-phase or reset alternation depending on settings.

## Mode Selector Integration

Physical selector states:
- `Off`: digital subsystem off
- `Analog`: signal follows existing analog circuit path
- `Digital`: Pico and digital audio path active

Firmware should only run mode logic in `Digital` state.

## Suggested Future Settings per Mode

- Sensitivity threshold
- Retrigger guard time
- Velocity curve
- Loop quantization strictness
- Swing percentage (optional)
