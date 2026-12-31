#pragma once
#include <stdint.h>
struct Storage {
    bool sd=false, settings=false, cached=false;
    uint32_t spiId=0, qspiId=0;
    const char *source="ROM", *message="No card";
};
Storage loadStorage(const int16_t **voices, uint32_t *frames);
bool settingsAvailable();
