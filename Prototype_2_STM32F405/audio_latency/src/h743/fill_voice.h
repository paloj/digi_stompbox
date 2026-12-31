#pragma once
#include "timing.h"
#include "storage.h"
// Independent of the five kit voices. The drum head is a damped oscillator
// with an initial downward pitch sweep and a short noise transient.
struct DrumVoice {
    uint32_t age=0,phase=0,noise=17;
    float level=0,increment=0;
    bool sample=false;
    void stop(){level=0;sample=false;}
    bool busy() const {return sample || level>0;}
    void strike(Timing::Note note) {
        age=phase=0;
        sample=note==Timing::Custom && customFrames;
        level=sample?0:1;
        increment=(note==Timing::High?180.f:note==Timing::Mid?133.f:96.f)*65536.f/48000;
    }
    int16_t next() {
        if(sample) {
            int16_t value=customSample[age++];
            if(age>=customFrames) sample=false;
            return value;
        }
        if(!level) return 0;
        phase=(phase+uint32_t(increment*(1.f+.42f*level*level)))&65535;
        float x=float(phase)/32768.f-1.f;
        float tone=4*x*(1-(x<0?-x:x));
        noise=1664525u*noise+1013904223u;
        float attack=age<240?(1-age/240.f)*float(int32_t(noise))/2147483648.f:0;
        int16_t result=int16_t((tone*23000+attack*6500)*level);
        level*=.99972f;
        if(++age>=24000) level=0;
        return result;
    }
};

struct FillVoice {
    DrumVoice voices[4];
    void stop(){for(auto &v:voices)v.stop();}
    bool busy() const {
        for(auto &v:voices) if(v.busy()) return true;
        return false;
    }
    void strike(Timing::Note note){voices[note-Timing::High].strike(note);}
    void stopCustom(){voices[3].stop();}
    int32_t next(){
        int32_t sample=0;
        for(auto &v:voices) sample+=v.next();
        return sample;
    }
};
