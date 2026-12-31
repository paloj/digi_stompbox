# OLED Emulator and Mirror Protocol

## Mainboard V1.1 / H743

[Open the simulator](https://paloj.github.io/digi_stompbox/) or download [the standalone HTML](https://github.com/paloj/digi_stompbox/raw/refs/heads/main/docs/simulator.html).

To regenerate it, run `python RemoteTrigger/preview.py` from the repository root and open `build/DigiStompBox-preview.html`. The offline preview combines the Wi-Fi editor with simulated OLED and TFT views. Try FS2 to move from preset 1 (1. Rock) to preset 2 (5. 80’s Pop), then FS1 to return. Use the loop, pause, stop and hit controls to check the active FS1–4 mappings. A simulated one-shot lasts 1.2 seconds. The names are examples. The preview embeds the five project WAVs from `audiofiles/` using the SD card kit encoder. Try the five drum buttons under the transport controls. All presets share these samples until you load your own kit for a slot. Missing toms use synthesized hits. FS1 and FS2 trigger fills A and B during loop playback. Use Fillit to edit and audition both patterns. The step editor supports a one-bar pattern per preset. Playback and the cursor use the browser clock, so this demo cannot measure device latency. OK opens the 19-entry H743 menu. Use + and − to scroll, OK to confirm and Back to cancel. The analog LIVE / LATENCY option belongs to the F405 prototype only. Input test shows simulated button events. This preview does not run the H743 display driver or mirror live frames.

### Simulate foot strikes

**Isku** follows the selected play mode. Preset 1 starts in Kick mode. For tempo tracking, choose **Soittotapa → Groove**, **Kello → Seuraa** and **Iskuväli → 1/4**. Tap Isku once per quarter note. Use Isku itself to start the groove, since the separate loop button selects Loop mode.

- **Askel** advances one grid step per strike, including rests.
- **Seuraa** starts at the preset tempo, tracks taps and stops after 2.5 missing tap intervals.
- **Jatka** keeps playing. The first strike after the longer of the configured delay and 2.5 tap intervals stops playback.
- **Loop** starts and stops on alternate strikes at a fixed tempo.

For a one-time count-in, press **Aloita alkulasku** and tap **Isku** four times at a steady tempo. The shortcut selects Groove and switches a manual clock to Loop for the preview. It leaves the preset's count-in preference unchanged. With **Alkulasku → Päällä**, the simulator automatically prepares a count on the first **Isku** after selecting the setting or loading the preset in Groove with Seuraa, Jatka or Loop. A normal stop keeps the learned tempo. The next **Isku** plays from the beginning of the bar without another count-in. Use **Aloita alkulasku** to count again. **Soita heti** bypasses the count. These shortcuts are simulator-only.

On the home screen, **Takaisin** resets the tempo for automatic modes. Tap twice to learn a new tempo. With **Alkulasku** enabled, tap the count on the hi-hat. The last two taps set the tempo and playback begins one quarter note later. A second reset toggles the count for the next start. Use **Auto stop delay** or **Soitto → Jatka · pysäytysviive** to set the delay from 1 to 10 seconds. New presets default to 4 seconds. The delay, count length and stop crash are saved per preset. Simulator changes last for this browser session.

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