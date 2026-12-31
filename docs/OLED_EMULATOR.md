# OLED Emulator and Mirror Protocol

## Mainboard V1.1 / H743

[Open the simulator](https://paloj.github.io/digi_stompbox/) or download [the standalone HTML](https://github.com/paloj/digi_stompbox/raw/refs/heads/main/docs/simulator.html).

To regenerate it, run `python RemoteTrigger/preview.py` from the repository root and open `build/DigiStompBox-preview.html`. The offline preview combines the Wi-Fi editor with simulated OLED and TFT views. Try FS2 to move from preset 1 (1. Rock) to preset 2 (5. 80’s Pop), then FS1 to return. Use the loop, pause, stop and hit controls to check the active FS1–4 mappings. A simulated one-shot lasts 1.2 seconds. The names are examples. The browser uses synthesized test hits or samples you load locally. FS2 triggers a fill during loop playback. The step editor supports a one-bar pattern per preset. Playback and the cursor use the browser clock, so this demo cannot measure device latency. OK, +, − and Back exercise a subset of the menu. This preview does not run the H743 display driver or mirror live frames.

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