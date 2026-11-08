#pragma once
#include <stdint.h>

// The MCU can reach setup before the OLED rail/controller is ready. Use the
// same bounded cold-start sequence with hardware and a delayed-ACK test bus.
template<class Bus> constexpr uint8_t startColdOled(Bus &bus) {
    bus.wait(250);
    for (uint32_t attempt = 0; attempt < 5; ++attempt) {
        bus.begin();
        for (uint8_t address = 0x3C; address <= 0x3D; ++address) {
            if (bus.probe(address)) { bus.initialize(address); return address; }
        }
        if (attempt < 4) bus.wait(100);
    }
    return 0;
}
