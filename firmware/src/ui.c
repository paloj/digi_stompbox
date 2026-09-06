#include "ui.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *const *labels;
    uint8_t item_count;
} ui_screen_definition_t;

static const char *const g_main_menu_labels[] = {
    "Playback", "Samples", "Crossfade", "Presets", "Inputs", "Output", "Diagnostics", "System"
};
static const char *const g_playback_labels[] = {"Mode", "Tempo", "Autoloop", "Quantize", "Return"};
static const char *const g_sample_slots_labels[] = {"Sample 1", "Sample 2", "Browse SD", "Test Sample", "Editor (future)", "Return"};
static const char *const g_sd_browser_labels[] = {"Refresh Card", "Select File", "Return"};
static const char *const g_crossfade_labels[] = {"Preset", "Same Sample", "Sample 1 to 2", "Sample 2 to 1", "Return"};
static const char *const g_preset_labels[] = {"Load", "Save", "Rename", "Return"};
static const char *const g_inputs_labels[] = {"Main Piezo", "Piezo 2", "Force Sensor", "Calibrate", "Return"};
static const char *const g_output_labels[] = {"Output Gain", "Mono Mix", "DAC Status", "Return"};
static const char *const g_diagnostics_labels[] = {"Input Monitor", "Audio Monitor", "Latency Test", "SD Status", "Firmware Info", "Return"};
static const char *const g_sample_test_labels[] = {"Play Sample 1", "Play Sample 2", "Stop", "Return"};
static const char *const g_sample_editor_labels[] = {"Not Available", "Return"};
static const char *const g_system_labels[] = {"Display", "Factory Reset", "Firmware Info", "Return"};

static const ui_screen_definition_t g_screen_definitions[] = {
    [UI_SCREEN_PERFORM] = {NULL, 0},
    [UI_SCREEN_MAIN_MENU] = {g_main_menu_labels, 8},
    [UI_SCREEN_PLAYBACK] = {g_playback_labels, 5},
    [UI_SCREEN_SAMPLE_SLOTS] = {g_sample_slots_labels, 6},
    [UI_SCREEN_SD_BROWSER] = {g_sd_browser_labels, 3},
    [UI_SCREEN_CROSSFADE] = {g_crossfade_labels, 5},
    [UI_SCREEN_PRESETS] = {g_preset_labels, 4},
    [UI_SCREEN_INPUTS] = {g_inputs_labels, 5},
    [UI_SCREEN_OUTPUT] = {g_output_labels, 4},
    [UI_SCREEN_DIAGNOSTICS] = {g_diagnostics_labels, 6},
    [UI_SCREEN_SAMPLE_TEST] = {g_sample_test_labels, 4},
    [UI_SCREEN_SAMPLE_EDITOR] = {g_sample_editor_labels, 2},
    [UI_SCREEN_SYSTEM] = {g_system_labels, 4}
};

static ui_state_t g_ui_state;

static void ui_copy_text(char *destination, size_t destination_size, const char *source)
{
    snprintf(destination, destination_size, "%s", source);
}

static void ui_open_screen(ui_screen_t screen)
{
    g_ui_state.screen = screen;
    g_ui_state.selected_item = 0;
    g_ui_state.editing_value = false;
}

static ui_screen_t ui_parent_screen(ui_screen_t screen)
{
    return screen == UI_SCREEN_MAIN_MENU ? UI_SCREEN_PERFORM : UI_SCREEN_MAIN_MENU;
}

static void ui_activate_selected_item(void)
{
    if (g_ui_state.screen == UI_SCREEN_MAIN_MENU) {
        ui_open_screen((ui_screen_t)(UI_SCREEN_PLAYBACK + g_ui_state.selected_item));
        return;
    }

    if (g_ui_state.screen == UI_SCREEN_SAMPLE_SLOTS) {
        if (g_ui_state.selected_item == 0) {
            g_ui_state.pending_action = UI_ACTION_LOAD_SAMPLE_SLOT_1;
        } else if (g_ui_state.selected_item == 1) {
            g_ui_state.pending_action = UI_ACTION_LOAD_SAMPLE_SLOT_2;
        } else if (g_ui_state.selected_item == 2) {
            ui_open_screen(UI_SCREEN_SD_BROWSER);
        } else if (g_ui_state.selected_item == 3) {
            ui_open_screen(UI_SCREEN_SAMPLE_TEST);
        } else if (g_ui_state.selected_item == 4) {
            ui_open_screen(UI_SCREEN_SAMPLE_EDITOR);
            g_ui_state.pending_action = UI_ACTION_SAMPLE_EDITOR_UNAVAILABLE;
        } else {
            ui_open_screen(UI_SCREEN_MAIN_MENU);
        }
        return;
    }

    if (g_ui_state.screen == UI_SCREEN_SD_BROWSER && g_ui_state.selected_item == 0) {
        g_ui_state.pending_action = UI_ACTION_SCAN_SD_CARD;
    } else if (g_ui_state.screen == UI_SCREEN_PRESETS && g_ui_state.selected_item < 2) {
        g_ui_state.pending_action = g_ui_state.selected_item == 0 ? UI_ACTION_LOAD_PRESET : UI_ACTION_SAVE_PRESET;
    } else if (g_ui_state.screen == UI_SCREEN_SAMPLE_TEST && g_ui_state.selected_item < 2) {
        g_ui_state.pending_action = UI_ACTION_RUN_SAMPLE_TEST;
    } else if (g_ui_state.selected_item == g_screen_definitions[g_ui_state.screen].item_count - 1) {
        ui_open_screen(ui_parent_screen(g_ui_state.screen));
    } else {
        g_ui_state.editing_value = !g_ui_state.editing_value;
    }
}

void ui_init(void)
{
    g_ui_state = (ui_state_t){.screen = UI_SCREEN_PERFORM};
}

void ui_handle_input(ui_input_t input)
{
    const ui_screen_definition_t *definition = &g_screen_definitions[g_ui_state.screen];

    if (input == UI_INPUT_BACK) {
        ui_open_screen(ui_parent_screen(g_ui_state.screen));
    } else if ((input == UI_INPUT_ENCODER_CLOCKWISE || input == UI_INPUT_ENCODER_COUNTERCLOCKWISE) && definition->item_count > 0) {
        if (input == UI_INPUT_ENCODER_CLOCKWISE) {
            g_ui_state.selected_item = (g_ui_state.selected_item + 1) % definition->item_count;
        } else {
            g_ui_state.selected_item = g_ui_state.selected_item == 0 ? definition->item_count - 1 : g_ui_state.selected_item - 1;
        }
    } else if (input == UI_INPUT_ENCODER_PUSH || input == UI_INPUT_CONFIRM) {
        if (g_ui_state.screen == UI_SCREEN_PERFORM) {
            ui_open_screen(UI_SCREEN_MAIN_MENU);
        } else {
            ui_activate_selected_item();
        }
    }
}

const ui_state_t *ui_get_state(void)
{
    return &g_ui_state;
}

const char *ui_get_screen_title(void)
{
    static const char *const titles[] = {
        "Perform", "Menu", "Playback", "Samples", "SD Card", "Crossfade", "Presets", "Inputs", "Output", "Diagnostics", "Sample Test", "Sample Editor", "System"
    };
    return titles[g_ui_state.screen];
}

const char *ui_get_selected_item_label(void)
{
    const ui_screen_definition_t *definition = &g_screen_definitions[g_ui_state.screen];
    return definition->item_count == 0 ? "" : definition->labels[g_ui_state.selected_item];
}

ui_action_t ui_take_pending_action(void)
{
    ui_action_t action = g_ui_state.pending_action;
    g_ui_state.pending_action = UI_ACTION_NONE;
    return action;
}

void ui_build_display_frame(ui_display_frame_t *frame)
{
    const ui_screen_definition_t *definition;

    if (!frame) {
        return;
    }

    memset(frame, 0, sizeof(*frame));
    ui_copy_text(frame->title, sizeof(frame->title), ui_get_screen_title());

    if (g_ui_state.screen == UI_SCREEN_PERFORM) {
        ui_copy_text(frame->rows[0], sizeof(frame->rows[0]), "KICK       120 BPM");
        ui_copy_text(frame->rows[1], sizeof(frame->rows[1]), "kick.wav");
        ui_copy_text(frame->rows[2], sizeof(frame->rows[2]), "FSR: ready SD: ready");
        return;
    }

    definition = &g_screen_definitions[g_ui_state.screen];
    frame->selected_row = g_ui_state.selected_item % UI_DISPLAY_ROWS;
    for (uint8_t row = 0; row < UI_DISPLAY_ROWS; ++row) {
        uint8_t item = g_ui_state.selected_item + row;
        if (item < definition->item_count) {
            ui_copy_text(frame->rows[row], sizeof(frame->rows[row]), definition->labels[item]);
        }
    }
}

void ui_format_mirror_frame(char *buffer, size_t buffer_size)
{
    ui_display_frame_t frame;

    if (!buffer || buffer_size == 0) {
        return;
    }

    ui_build_display_frame(&frame);
    snprintf(buffer, buffer_size, "OLED|%s|%u|%s|%s|%s",
             frame.title, frame.selected_row, frame.rows[0], frame.rows[1], frame.rows[2]);
}