#include <stdio.h>
#include <stdint.h>

// Forward declarations (to be linked once SDK is integrated)
// #include "pico/stdlib.h"
// #include "hardware/adc.h"

#include "detector.h"
#include "audio_playback.h"
#include "modes.h"
#include "settings.h"
#include "ui.h"

// Placeholder test sample (8-bit mono kick drum, 22050 Hz, ~100 ms)
// In real build, this would be loaded from flash or embedded as binary
static const uint8_t test_kick_sample[] = {
    0x80, 0x85, 0x8A, 0x8F, 0x94, 0x99, 0x9E, 0xA3,  // 8 samples
    0x88, 0x7D, 0x72, 0x67, 0x5C, 0x51, 0x46, 0x3B
};

static const audio_sample_t kick_sample = {
    .sample_data = test_kick_sample,
    .sample_len = sizeof(test_kick_sample),
    .sample_rate = 22050,
    .bit_depth = 8
};

int main(void)
{
    char oled_mirror_frame[UI_MIRROR_FRAME_MAX];

    // Initialize subsystems
    settings_init();
    audio_playback_init();
    ui_init();

    detector_config_t detector_cfg = {
        .threshold = 100,        // ADC threshold for piezo hit
        .debounce_ms = 50,       // Minimum time between hits
    };
    detector_init(&detector_cfg);

    ui_format_mirror_frame(oled_mirror_frame, sizeof(oled_mirror_frame));
    printf("%s\n", oled_mirror_frame);

    printf("=== Digital Stompbox Tap-to-Audio Test ===\n");
    printf("Listening for tap events...\n\n");

    // Main loop (placeholder; in real firmware this would integrate with:
    // - ADC sampling callback
    // - Audio PWM callback
    // - UI/menu handling
    // - Mode state machine
    // - Tempo estimation
    // )

    while (1) {
        // TODO: In real build, ADC samples arrive asynchronously from interrupt handler.
        // For now, this is a stub demonstrating the data flow:
        //
        // 1. ADC interrupt captures piezo sample
        // 2. Detector processes sample, generates hit event
        // 3. Mode engine maps event to sample
        // 4. Audio playback triggers sample
        // 5. Audio callback fills PWM buffer

        // Simulated ADC sample (would come from actual ADC interrupt in real build)
        uint16_t adc_sample = 150;  // Above threshold, simulating a tap
        uint8_t adc_channel = 0;    // Piezo 1

        hit_event_t hit;
        if (detector_process_adc_sample(adc_channel, adc_sample, &hit) && hit.is_valid) {
            printf("Tap detected on channel %u, triggering kick...\n", hit.channel);

            // Mode engine would select which sample to play based on current mode
            // For now, always play kick
            audio_playback_trigger_sample(&kick_sample);

            // In real firmware, audio callback would start filling PWM buffer
            printf("Audio playback initiated.\n\n");
        }

        // Small delay (in real build, this loop would be driven by interrupts)
        // for (volatile int i = 0; i < 1000000; i++);
    }

    return 0;
}
