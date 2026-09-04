#include "detector.h"
#include <stdio.h>

// Simple peak detection stub for tap event
static detector_config_t *g_config = NULL;
static uint16_t g_prev_sample[3] = {0, 0, 0};

void detector_init(detector_config_t *config)
{
    if (config) {
        g_config = config;
        for (int i = 0; i < 3; i++) {
            g_config->last_hit_time_us[i] = 0;
        }
    }
}

bool detector_process_adc_sample(uint8_t channel, uint16_t adc_value, hit_event_t *event)
{
    if (!g_config || !event || channel > 2) {
        return false;
    }

    event->is_valid = false;

    // Simple peak detection: look for rising edge crossing threshold
    uint16_t prev = g_prev_sample[channel];
    g_prev_sample[channel] = adc_value;

    // Detect rising edge above threshold
    if (prev < g_config->threshold && adc_value >= g_config->threshold) {
        // Check debounce
        uint32_t now_us = time_us_32();  // Requires pico/time.h
        uint32_t last_hit = g_config->last_hit_time_us[channel];
        uint32_t debounce_us = (uint32_t)g_config->debounce_ms * 1000;

        if ((now_us - last_hit) >= debounce_us) {
            // Valid hit
            event->timestamp_us = now_us;
            event->channel = channel;
            event->level = adc_value;
            event->is_valid = true;

            g_config->last_hit_time_us[channel] = now_us;

#ifdef ENABLE_LATENCY_MEASUREMENT
            printf("[%u] DETECTOR Hit detected: ch=%u level=%u\n", now_us, channel, adc_value);
#endif

            return true;
        }
    }

    return false;
}
