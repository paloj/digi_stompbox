#include "audio_playback.h"
#include <stdio.h>

static audio_state_t g_audio_state = {0};
static audio_state_t g_fading_state = {0};
static audio_sample_slot_t g_current_slot = AUDIO_SAMPLE_SLOT_1;
static uint32_t g_crossfade_position = 0;
static uint32_t g_crossfade_samples = 0;

static uint16_t audio_playback_read_sample(audio_state_t *state)
{
    const audio_sample_t *sample;

    if (!state->is_playing || !state->current_sample) {
        return 0x8000;
    }

    sample = state->current_sample;
    if (state->playback_position >= sample->sample_len) {
        state->is_playing = false;
        return 0x8000;
    }

    if (sample->bit_depth == 8) {
        uint8_t byte = sample->sample_data[state->playback_position++];
        return ((uint16_t)byte << 8) | byte;
    }

    if (sample->bit_depth == 16 && state->playback_position + 1 < sample->sample_len) {
        uint16_t word = (uint16_t)sample->sample_data[state->playback_position]
                      | ((uint16_t)sample->sample_data[state->playback_position + 1] << 8);
        state->playback_position += 2;
        return word;
    }

    state->is_playing = false;
    return 0x8000;
}

static crossfade_transition_t audio_playback_get_transition(audio_sample_slot_t next_slot)
{
    if (next_slot == g_current_slot) {
        return CROSSFADE_TRANSITION_SAME_SAMPLE;
    }

    return next_slot == AUDIO_SAMPLE_SLOT_2
        ? CROSSFADE_TRANSITION_SAMPLE_1_TO_2
        : CROSSFADE_TRANSITION_SAMPLE_2_TO_1;
}

void audio_playback_init(void)
{
    g_audio_state.playback_position = 0;
    g_audio_state.current_sample = NULL;
    g_audio_state.is_playing = false;
    g_fading_state = (audio_state_t){0};
    g_current_slot = AUDIO_SAMPLE_SLOT_1;
    g_crossfade_position = 0;
    g_crossfade_samples = 0;
}

void audio_playback_trigger_sample(const audio_sample_t *sample)
{
    audio_playback_trigger_sample_in_slot(sample, AUDIO_SAMPLE_SLOT_1);
}

void audio_playback_trigger_sample_in_slot(const audio_sample_t *sample, audio_sample_slot_t slot)
{
    crossfade_transition_t transition;
    uint16_t duration_ms;

    if (!sample) {
        return;
    }

    transition = audio_playback_get_transition(slot);
    duration_ms = settings_get_crossfade_duration(transition);

    if (g_audio_state.is_playing && duration_ms > 0) {
        g_fading_state = g_audio_state;
        g_crossfade_samples = ((uint32_t)sample->sample_rate * duration_ms) / 1000U;
        g_crossfade_position = 0;
    } else {
        g_fading_state = (audio_state_t){0};
        g_crossfade_samples = 0;
    }

    g_audio_state.current_sample = sample;
    g_audio_state.playback_position = 0;
    g_audio_state.is_playing = true;
    g_current_slot = slot;

#ifdef ENABLE_LATENCY_MEASUREMENT
    uint32_t trigger_time_us = time_us_32();
    printf("[%u] AUDIO Triggered sample playback\n", trigger_time_us);
#endif
}

uint16_t audio_playback_get_next_sample(void)
{
    uint16_t incoming = audio_playback_read_sample(&g_audio_state);

    if (g_fading_state.is_playing && g_crossfade_samples > 0) {
        uint16_t outgoing = audio_playback_read_sample(&g_fading_state);
        int32_t outgoing_centered = (int32_t)outgoing - 0x8000;
        int32_t incoming_centered = (int32_t)incoming - 0x8000;
        int32_t mixed = ((outgoing_centered * (int32_t)(g_crossfade_samples - g_crossfade_position))
                       + (incoming_centered * (int32_t)g_crossfade_position))
                       / (int32_t)g_crossfade_samples;

        if (++g_crossfade_position >= g_crossfade_samples) {
            g_fading_state.is_playing = false;
        }

        if (mixed > 32767) {
            mixed = 32767;
        } else if (mixed < -32768) {
            mixed = -32768;
        }
        return (uint16_t)(mixed + 0x8000);
    }

#ifdef ENABLE_LATENCY_MEASUREMENT
    if (g_audio_state.playback_position == 2) {  // Log on first actual output
        uint32_t first_output_time_us = time_us_32();
        printf("[%u] AUDIO First sample output\n", first_output_time_us);
    }
#endif

    return incoming;
}

bool audio_playback_is_playing(void)
{
    return g_audio_state.is_playing;
}
