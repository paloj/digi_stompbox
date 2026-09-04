#ifndef AUDIO_PLAYBACK_H
#define AUDIO_PLAYBACK_H

#include <stdint.h>
#include <stdbool.h>

#include "settings.h"

typedef struct {
    const uint8_t *sample_data;
    uint32_t sample_len;
    uint16_t sample_rate;
    uint8_t bit_depth;  // 8 or 16
} audio_sample_t;

typedef struct {
    uint32_t playback_position;
    const audio_sample_t *current_sample;
    bool is_playing;
} audio_state_t;

typedef enum {
    AUDIO_SAMPLE_SLOT_1,
    AUDIO_SAMPLE_SLOT_2
} audio_sample_slot_t;

void audio_playback_init(void);
void audio_playback_trigger_sample(const audio_sample_t *sample);
void audio_playback_trigger_sample_in_slot(const audio_sample_t *sample, audio_sample_slot_t slot);
uint16_t audio_playback_get_next_sample(void);
bool audio_playback_is_playing(void);

#endif // AUDIO_PLAYBACK_H
