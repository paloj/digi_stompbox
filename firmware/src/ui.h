#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    UI_SCREEN_PERFORM,
    UI_SCREEN_MAIN_MENU,
    UI_SCREEN_PLAYBACK,
    UI_SCREEN_SAMPLE_SLOTS,
    UI_SCREEN_SD_BROWSER,
    UI_SCREEN_CROSSFADE,
    UI_SCREEN_PRESETS,
    UI_SCREEN_INPUTS,
    UI_SCREEN_OUTPUT,
    UI_SCREEN_DIAGNOSTICS,
    UI_SCREEN_SAMPLE_TEST,
    UI_SCREEN_SAMPLE_EDITOR,
    UI_SCREEN_SYSTEM
} ui_screen_t;

typedef enum {
    UI_INPUT_ENCODER_CLOCKWISE,
    UI_INPUT_ENCODER_COUNTERCLOCKWISE,
    UI_INPUT_ENCODER_PUSH,
    UI_INPUT_CONFIRM,
    UI_INPUT_BACK
} ui_input_t;

typedef enum {
    UI_ACTION_NONE,
    UI_ACTION_SAVE_PRESET,
    UI_ACTION_LOAD_PRESET,
    UI_ACTION_SCAN_SD_CARD,
    UI_ACTION_LOAD_SAMPLE_SLOT_1,
    UI_ACTION_LOAD_SAMPLE_SLOT_2,
    UI_ACTION_RUN_SAMPLE_TEST,
    UI_ACTION_SAMPLE_EDITOR_UNAVAILABLE
} ui_action_t;

typedef struct {
    ui_screen_t screen;
    uint8_t selected_item;
    bool editing_value;
    ui_action_t pending_action;
} ui_state_t;

void ui_init(void);
void ui_handle_input(ui_input_t input);
const ui_state_t *ui_get_state(void);
const char *ui_get_screen_title(void);
const char *ui_get_selected_item_label(void);
ui_action_t ui_take_pending_action(void);

#endif // UI_H