#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>
#include <stdbool.h>

#include "modes.h"

#define SETTINGS_SAMPLE_NAME_MAX 32
#define SETTINGS_PRESET_SLOT_COUNT 8

typedef enum {
    CROSSFADE_PRESET_INSTANT,
    CROSSFADE_PRESET_TIGHT,
    CROSSFADE_PRESET_NATURAL,
    CROSSFADE_PRESET_LONG,
    CROSSFADE_PRESET_COUNT
} crossfade_preset_t;

typedef enum {
    CROSSFADE_TRANSITION_SAME_SAMPLE,
    CROSSFADE_TRANSITION_SAMPLE_1_TO_2,
    CROSSFADE_TRANSITION_SAMPLE_2_TO_1,
    CROSSFADE_TRANSITION_COUNT
} crossfade_transition_t;

typedef struct {
    uint16_t duration_ms[CROSSFADE_TRANSITION_COUNT];
} crossfade_settings_t;

typedef struct {
    stomp_mode_t mode;
    uint16_t tempo_bpm;
    bool autoloop_enabled;
    bool quantize_enabled;
    uint16_t output_gain_percent;
    bool mono_mix_enabled;
    uint16_t main_piezo_threshold;
    uint16_t piezo_2_threshold;
    uint16_t force_press_threshold;
    uint16_t force_long_press_ms;
    uint8_t display_brightness_percent;
    char sample_1_name[SETTINGS_SAMPLE_NAME_MAX];
    char sample_2_name[SETTINGS_SAMPLE_NAME_MAX];
    crossfade_settings_t crossfade;
} system_settings_t;

void settings_init(void);
const system_settings_t *settings_get(void);
bool settings_save_preset(uint8_t slot);
bool settings_load_preset(uint8_t slot);
bool settings_preset_is_saved(uint8_t slot);
void settings_apply_crossfade_preset(crossfade_preset_t preset);
void settings_set_crossfade_duration(crossfade_transition_t transition, uint16_t duration_ms);
uint16_t settings_get_crossfade_duration(crossfade_transition_t transition);
const char *settings_get_crossfade_preset_name(crossfade_preset_t preset);

#endif // SETTINGS_H