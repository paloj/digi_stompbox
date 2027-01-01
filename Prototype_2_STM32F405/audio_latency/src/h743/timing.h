#pragma once
#include <stdint.h>
namespace Timing {
// All supported groove grids (6, 8, 12, 16 steps) divide a 48-pulse bar.
enum When : uint8_t { Now, Beat, Half, End, Bar };
struct Options {
    uint8_t start=Bar, length=2, type=0, crash=0, overlay=0, hold=0, change=Bar, spare=0;
    bool valid() const {
        return start<=Bar && length<4 && type<=4 && crash<2 && overlay<2 && hold<3 &&
               change<=Bar && change!=End && !spare;
    }
    unsigned duration() const {return 12u<<length;}
};
inline bool boundary(unsigned when,unsigned pulse,unsigned quarters,unsigned duration=0) {
    if(when==Beat) return pulse%(48/quarters)==0;
    if(when==Half) return pulse%24==0;
    if(when==End) return (pulse+duration)%48==0;
    return when==Now || pulse==0;
}
struct Grid {
    unsigned pulse=0,sub=0,division=0;
    uint32_t origin=0,period=0;
    bool advance(bool step,unsigned phase,unsigned steps,uint32_t now,uint32_t stepPeriod) {
        if(step) {
            division=48/steps;
            pulse=((phase-1)%steps)*division;
            origin=now; period=stepPeriod; sub=1;
            return true;
        }
        if(!division || sub>=division || (now-origin)*division<sub*period) return false;
        ++pulse; ++sub;
        return true;
    }
};
struct FillPattern {
    // One byte per sixteenth, bit 0 kick through bit 7 low tom.
    uint8_t notes[32]={};
};
enum Note : uint8_t { Silent, Snare, High, Mid, Low, Custom, Crash };
struct Roll {
    Options option;
    unsigned slot=0;
    uint8_t mask=0;
    FillPattern pattern;
    bool pending=false,active=false,held=false,freeRun=false;
    unsigned owner=4,elapsed=0,quarters=4;
    uint32_t origin=0,barFrames=0;
    void cancel(){pending=active=held=false;owner=4;mask=0;}
    void request(Options o,unsigned key,bool down,bool running,unsigned q,uint32_t frames,unsigned which=0,const FillPattern *source=nullptr) {
        slot=which;mask=0;pattern=source?*source:FillPattern{};
        option=o;owner=key;held=o.hold && down;
        pending=true;active=false;elapsed=remainder=0;quarters=q;barFrames=frames;
        freeRun=!running || option.start==Now;
    }
    Note advance(uint32_t now,bool pulse,unsigned position) {
        mask=0;
        if(!pending && !active) return Silent;
        if(pending) {
            if(!freeRun && (!pulse || !boundary(option.start,position,quarters,option.duration()))) return Silent;
            pending=false;active=true;origin=now;
        } else if(freeRun) {
            if(uint32_t(now-origin)*48u<barFrames+remainder) return Silent;
            // Keep the fractional frame remainder across long holds.
            origin+=barFrames/48;
            remainder+=barFrames%48;
            if(remainder>=48){++origin;remainder-=48;}
        } else if(!pulse) return Silent;
        // Always play the first fill. Once repeating, finish on the groove
        // downbeat, or complete the repeat for an unsynchronised one-shot.
        const bool finish=freeRun ? elapsed%option.duration()==0 : position==0;
        if(elapsed>=option.duration() && !held &&
           (option.hold!=1 || elapsed==option.duration() || finish)) {
            cancel();return option.crash?Crash:Silent;
        }
        unsigned index=elapsed++%option.duration();
        unsigned stride=12/quarters;
        if(option.type==3) return index==0?Custom:Silent;
        if(index%stride) return Silent;
        unsigned hit=index/stride;
        if(option.type==4) {mask=pattern.notes[hit];return Silent;}
        if(option.type==0 || (option.type==2 && !(hit%2))) return Snare;
        return Note(High+(hit%3));
    }
    unsigned remainder=0;
};
}
