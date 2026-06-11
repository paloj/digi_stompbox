#ifndef TEMPO_H
#define TEMPO_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t last_tap_ms;
    uint32_t bpm;
    bool locked;
} tempo_state_t;

void tempo_reset(tempo_state_t *state);
void tempo_register_tap(tempo_state_t *state, uint32_t tap_time_ms);

#endif // TEMPO_H
