#include "tempo.h"

void tempo_reset(tempo_state_t *state)
{
    if (!state) {
        return;
    }

    state->last_tap_ms = 0;
    state->bpm = 0;
    state->locked = false;
}

void tempo_register_tap(tempo_state_t *state, uint32_t tap_time_ms)
{
    if (!state) {
        return;
    }

    if (state->last_tap_ms > 0 && tap_time_ms > state->last_tap_ms) {
        uint32_t interval = tap_time_ms - state->last_tap_ms;
        if (interval > 0) {
            state->bpm = 60000U / interval;
            state->locked = true;
        }
    }

    state->last_tap_ms = tap_time_ms;
}
