#include "settings.h"

static system_settings_t g_settings;
static system_settings_t g_presets[SETTINGS_PRESET_SLOT_COUNT];
static bool g_preset_saved[SETTINGS_PRESET_SLOT_COUNT];

static const char *const g_crossfade_preset_names[CROSSFADE_PRESET_COUNT] = {
    "Instant",
    "Tight",
    "Natural",
    "Long"
};

void settings_init(void)
{
    g_settings = (system_settings_t){
        .mode = MODE_KICK,
        .tempo_bpm = 120,
        .output_gain_percent = 80,
        .main_piezo_threshold = 100,
        .piezo_2_threshold = 100,
        .force_press_threshold = 300,
        .force_long_press_ms = 800,
        .display_brightness_percent = 75,
        .sample_1_name = "kick.wav",
        .sample_2_name = "snare.wav"
    };

    for (uint8_t slot = 0; slot < SETTINGS_PRESET_SLOT_COUNT; ++slot) {
        g_preset_saved[slot] = false;
    }

    settings_apply_crossfade_preset(CROSSFADE_PRESET_NATURAL);
}

const system_settings_t *settings_get(void)
{
    return &g_settings;
}

bool settings_save_preset(uint8_t slot)
{
    if (slot >= SETTINGS_PRESET_SLOT_COUNT) {
        return false;
    }

    g_presets[slot] = g_settings;
    g_preset_saved[slot] = true;
    return true;
}

bool settings_load_preset(uint8_t slot)
{
    if (slot >= SETTINGS_PRESET_SLOT_COUNT || !g_preset_saved[slot]) {
        return false;
    }

    g_settings = g_presets[slot];
    return true;
}

bool settings_preset_is_saved(uint8_t slot)
{
    return slot < SETTINGS_PRESET_SLOT_COUNT && g_preset_saved[slot];
}

void settings_apply_crossfade_preset(crossfade_preset_t preset)
{
    uint16_t duration_ms = 50;

    switch (preset) {
    case CROSSFADE_PRESET_INSTANT:
        duration_ms = 0;
        break;
    case CROSSFADE_PRESET_TIGHT:
        duration_ms = 15;
        break;
    case CROSSFADE_PRESET_NATURAL:
        duration_ms = 50;
        break;
    case CROSSFADE_PRESET_LONG:
        duration_ms = 120;
        break;
    default:
        return;
    }

    for (uint8_t transition = 0; transition < CROSSFADE_TRANSITION_COUNT; ++transition) {
        g_settings.crossfade.duration_ms[transition] = duration_ms;
    }
}

void settings_set_crossfade_duration(crossfade_transition_t transition, uint16_t duration_ms)
{
    if (transition < CROSSFADE_TRANSITION_COUNT) {
        g_settings.crossfade.duration_ms[transition] = duration_ms;
    }
}

uint16_t settings_get_crossfade_duration(crossfade_transition_t transition)
{
    if (transition >= CROSSFADE_TRANSITION_COUNT) {
        return 0;
    }

    return g_settings.crossfade.duration_ms[transition];
}

const char *settings_get_crossfade_preset_name(crossfade_preset_t preset)
{
    if (preset >= CROSSFADE_PRESET_COUNT) {
        return "Unknown";
    }

    return g_crossfade_preset_names[preset];
}