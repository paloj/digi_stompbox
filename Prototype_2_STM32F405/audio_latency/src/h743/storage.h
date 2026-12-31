#pragma once
#include <stdint.h>
struct Storage {
    bool sd=false, settings=false, cached=false;
    uint32_t spiId=0, qspiId=0;
    const char *source="ROM", *message="No card";
};
Storage loadStorage(const int16_t **voices, uint32_t *frames);
bool settingsAvailable();
bool selectKit(unsigned,Storage &,const int16_t **,uint32_t *,bool startup=false);

struct StagedKit {
    const int16_t *clips[8];
    uint32_t lengths[8];
    int slot=-1;
    unsigned offset=0,bytes=0;
};
bool prepareKit(unsigned id,StagedKit &next);
void activateKit(const StagedKit &next,Storage &s);
extern int16_t customSample[48000];
extern uint32_t customFrames;
bool loadFillSample();
