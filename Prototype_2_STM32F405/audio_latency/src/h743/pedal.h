#pragma once
#include "settings.h"
#include <string.h>
#include "kit.h"
#include "timing.h"

namespace Pedal {
enum Action : uint8_t {
    Off, Previous, Next, PlayPause, Stop, Fill, SwapMetal, VolumeDown, VolumeUp,
    Tap, Panic, Kick, Snare, Hat, Ride, Crash, Preset1, FillB=Preset1+8, Count
};
constexpr uint8_t SameAsIdle=Count;
constexpr bool isPlaying(bool paused,bool clockRunning,bool voices,bool fill) {
    return !paused && (clockRunning || voices || fill);
}
struct Switch {
    bool playingAtEdge=false;
    bool stable=false, candidate=false;
    uint32_t since=0;
    static constexpr uint32_t doubleMs=280;
    uint32_t first=0;
    uint8_t single=Off, twice=Off;
    void reset(bool down) { stable=candidate=down; twice=Off; }
    uint8_t expire(uint32_t now) {
        if(!twice || now-first<doubleMs) return Off;
        twice=Off;
        return single;
    }
    uint8_t press(uint32_t now,uint8_t one,uint8_t two) {
        if(twice) {
            uint8_t result=twice;
            twice=Off;
            return result;
        }
        if(!two) return one;
        first=now;single=one;twice=two;
        return Off;
    }
    bool edge(bool down,uint32_t now,bool latch,bool playing=false) {
        if(candidate!=down) {candidate=down; since=now; playingAtEdge=playing;}
        if(candidate==stable || now-since<20) return false;
        stable=candidate;
        return latch || down;
    }
};
struct Pattern {
    uint16_t tracks[8]={};
    uint16_t steps=16;
    bool valid() const {return steps==6 || steps==8 || steps==12 || steps==16;}
    uint32_t mask(unsigned phase) const {
        uint32_t bit=1u<<(phase%steps), notes=0;
        for(unsigned j=0;j<8;j++) if(tracks[j]&bit) notes|=1u<<j;
        return notes;
    }
};
struct Bank {
    uint32_t magic=0x31474643, serial=0;
    SettingsRecord presets[8]{};
    uint8_t actions[4]={Previous,Next,Off,Off};
    uint8_t latch=0, selected=0, reserved[2]={};
    // v28 ended here with its CRC. A zero kit keeps the original startup sounds.
    uint8_t kit[8]={};
    char names[8][17]={};
    uint8_t playing[4]={SameAsIdle,SameAsIdle,SameAsIdle,SameAsIdle};
    Timing::Options options[8]{};
    Pattern patterns[8]{};
    Timing::Options second[8]{};
    Timing::FillPattern fills[8][2]{};
    uint8_t doubles[4]={};
    uint32_t checksum=0;
    bool validActions() const {
        for(auto a:doubles) if(a>=Count) return false;
        for(auto a:actions) if(a>=Count) return false;
        for(auto a:playing) if(a>SameAsIdle) return false;
        return true;
    }
    uint8_t binding(unsigned i,bool active) const {
        return active && playing[i]!=SameAsIdle ? playing[i] : actions[i];
    }
    bool migrate(size_t offset=offsetof(Bank,kit)) {
        uint32_t old;
        if(offset!=offsetof(Bank,doubles) && offset!=offsetof(Bank,kit) && offset!=offsetof(Bank,playing) && offset!=offsetof(Bank,options) && offset!=offsetof(Bank,second)) return false;
        memcpy(&old,reinterpret_cast<const uint8_t*>(this)+offset,sizeof old);
        if(old!=~Kit::update(~0u,reinterpret_cast<const uint8_t*>(this),offset)) return false;
        memset(doubles,0,sizeof doubles);
        if(offset==offsetof(Bank,doubles)) {
            checksum=crc();
            return valid();
        }
        if(offset==offsetof(Bank,kit)) {
            memset(kit,0,sizeof kit);
            memset(names,0,sizeof names);
        }
        if(offset<offsetof(Bank,options)) memset(playing,SameAsIdle,sizeof playing);
        else for(auto &a:playing) {
            if(a>24) return false;
            if(a==24) a=SameAsIdle; // v30/31 used 24 for inheritance
        }
        if(offset<offsetof(Bank,second)) {
            for(auto &o:options) o=Timing::Options{};
            for(auto &pattern:patterns) pattern=Pattern{};
        }
        for(auto &o:second) {o=Timing::Options{};o.type=1;}
        for(auto &pair:fills) for(auto &f:pair) f=Timing::FillPattern{};
        checksum=crc();
        return valid();
    }
    uint32_t crc() const {
        return ~Kit::update(~0u,reinterpret_cast<const uint8_t*>(this),offsetof(Bank,checksum));
    }
    bool valid() const {
        if(magic!=0x31474643 || !serial || selected>=8 || latch>15 || checksum!=crc()) return false;
        for(auto &pattern:patterns) if(!pattern.valid()) return false;
        for(auto o:options) if(!o.valid()) return false;
        if(!validActions()) return false;
        for(auto o:second) if(!o.valid()) return false;
        for(auto id:kit) if(id>8) return false;
        for(auto &name:names) {
            if(name[16]) return false;
            for(char c:name) if(c && (c<32 || c>126 || c=='|')) return false;
        }
        DeviceSettings s;
        for(const auto &p:presets) if(!SettingsCodec::decode(p,s)) return false;
        return true;
    }
    void defaults() {
        for(int i=0;i<8;i++) {
            options[i].type=second[i].type=4;
            for(unsigned step=0;step<16;step++){
                fills[i][0].notes[step]=2; // Snare
                fills[i][1].notes[step]=1u<<(5+step%3); // High, mid, low tom
            }
            DeviceSettings s;
            presets[i]=SettingsCodec::encode(s,1);
        }
    }
};
}
