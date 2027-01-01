# OLED Emulator and Mirror Protocol

## Mainboard V1.1 / H743

[Open the simulator](https://paloj.github.io/digi_stompbox/) or download [the standalone HTML](https://github.com/paloj/digi_stompbox/raw/refs/heads/main/docs/simulator.html).

To regenerate it, run `python RemoteTrigger/preview.py` from the repository root and open `build/DigiStompBox-preview.html`. The offline preview combines the Wi-Fi editor with simulated OLED and TFT views. Try FS2 to move from preset 1 (1. Rock) to preset 2 (5. 80’s Pop), then FS1 to return. Use the loop, pause, stop and hit controls to check the active FS1–4 mappings. A simulated one-shot in sample mode keeps the playing bindings active for 1.2 seconds. A stopped groove uses idle bindings even during the crash tail. Try Tempo only with FS2 set to Stop and FS1 set to Fill A with Double press set to Fill B. The names are examples. The preview embeds the five project WAVs from `audiofiles/` using the SD card kit encoder. Try the five drum buttons under the transport controls. All presets share these samples until you load your own kit for a slot. Missing toms use synthesized hits. FS1 and FS2 trigger fills A and B during loop playback. Use Fills to edit and audition both patterns. The step editor supports a one-bar pattern per preset. Playback and the cursor use the browser clock, so this demo cannot measure device latency. OK opens the 19-entry H743 menu. Use + and − to scroll, OK to confirm and Back to cancel. The analog LIVE / LATENCY option belongs to the F405 prototype only. Input test shows simulated button events. This preview does not run the H743 display driver or mirror live frames.

### Edit while playing

Start the pedal with **Stomp**. The simulator applies grid edits to upcoming hits without resetting the bar. Change the tempo, kit, mixer, footswitch assignments and fill settings during playback. The live bar shows the tempo and beat. **Fill A** and **Fill B** follow their start settings. **Listen A/B** auditions immediately over the same clock, respecting the backing groove setting.

Use **Save preset and switches** to recall changes after switching presets in this session. Switching to manual stepping or a single-hit mode ends automatic playback. For the physical H743 and ESP32-C3 receiver, see [Live edit](../RemoteTrigger/README.md#live-edit).

### Simulate foot strikes

New presets use Rock with hi-hat, Auto continue, quarter-note taps, a four-beat count-in and crash on stop. Tap **Stomp** four times to start. Tap again after the four-second stop delay to stop and play a crash. The next tap restarts the bar without a count-in.

**Fills → Fill presets** saves named patterns and settings in browser storage, separately from pedal presets. Use **Export to file** and **Import from file** between browsers or sites. Kits, tempo, meter and WAV audio stay with the destination. Both fills play the current drum kit and default to **1 bar**, **Next bar** and **Crash at end** off. Editing an older shared-WAV fill converts it to a kit pattern.

**Groove → Load groove** opens a copy of any of the eleven built-in grooves or a saved pattern. **Save groove** stores the grid in browser storage. Factory grooves remain available. **Transfer a groove** exports or imports the grid as JSON. Select **Save preset and switches** to attach an edit to the current pedal preset.

- **Manual step** advances one grid step per strike, including rests.
- **Foot follow** starts at the preset tempo, tracks taps and stops after 2.5 missing tap intervals.
- **Auto continue** keeps playing. The first strike after the longer of the configured delay and 2.5 tap intervals stops playback.
- **Loop** starts and stops on alternate strikes at a fixed tempo.

For a one-time count-in, press **Start count-in** and tap **Stomp** four times at a steady tempo. The shortcut selects Groove and switches a manual clock to Loop for the preview. It leaves the preset's count-in preference unchanged. With **Start counter → On**, the simulator automatically prepares a count on the first **Stomp** after selecting the setting or loading the preset in Groove with Foot follow, Auto continue or Loop. A normal stop keeps the learned tempo. The next **Stomp** plays from the beginning of the bar without another count-in. Use **Start count-in** to count again. **Play now** bypasses the count. These shortcuts are simulator-only.

On the home screen, **Back** resets the tempo for automatic modes. Tap twice to learn a new tempo. With **Start counter** enabled, tap the count on the hi-hat. The last two taps set the tempo and playback begins one quarter note later. A second reset toggles the count for the next start. Use **Auto stop delay** or **Presets → Auto stop delay** to set the delay from 1 to 10 seconds. New presets default to 4 seconds. The delay, count length and stop crash are saved per preset. Pedal settings reset on reload. Named groove and fill presets remain until deleted or browser storage is cleared.

## Legacy Pico

The Windows debug GUI includes an OLED emulator that has two modes.

## Simulator Mode

No Pico is required. Use `Up`, `Down`, `Select`, and `Back` to walk through the same high-level menu hierarchy as the firmware. This is for fast layout and navigation work before hardware is connected.

## Mirror Pico Frames

Enable `Mirror Pico frames`, connect the Pico USB serial port, and the emulator accepts firmware display frames in this format:

```
OLED|<title>|<selected-row>|<row-1>|<row-2>|<row-3>
```

For example:

```
OLED|Crossfade|0|Preset|Same Sample|Sample 1 to 2
```

`ui_build_display_frame()` produces the hardware-neutral frame. A future OLED driver renders it on the DIYSER display; `ui_format_mirror_frame()` serializes the same frame for the emulator. The production UI task should transmit a frame after each input/state change, not from the audio callback.

## Firmware Integration Remaining

The current firmware emits one initial frame at boot. When the Pico SDK and input drivers are integrated, the UI task must:

1. call `ui_handle_input()` for encoder and button events;
2. render `ui_display_frame_t` to the physical OLED;
3. transmit the formatted frame to USB serial when the display changes.

The simulator remains usable without the Pico; mirror mode observes the live Pico UI without changing its state.