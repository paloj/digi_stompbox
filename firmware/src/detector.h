#ifndef DETECTOR_H
#define DETECTOR_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t timestamp_us;
    uint8_t channel;
    uint16_t level;
    bool is_valid;
} hit_event_t;

typedef struct {
    uint16_t threshold;
    uint16_t debounce_ms;
    uint32_t last_hit_time_us[3];
} detector_config_t;

void detector_init(detector_config_t *config);
bool detector_process_adc_sample(uint8_t channel, uint16_t adc_value, hit_event_t *event);

#endif // DETECTOR_H
