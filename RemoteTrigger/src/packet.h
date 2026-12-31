#pragma once
#include <stdint.h>
#include <stddef.h>
struct TapPacket {
    uint32_t type, group, session, seq;
};
static_assert(sizeof(TapPacket)==16,"tap format");
constexpr uint32_t tapType=0x31504154; // TAP1
class TapFilter {
    uint32_t session_=0, last_=0, previous_=0;
public:
    bool accept(const TapPacket &p,uint32_t group) {
        if(p.type!=tapType || p.group!=group || !p.session) return false;
        if(p.session!=session_) {
            if(p.session==previous_) return false;
            previous_=session_;
            session_=p.session;
        } else if (uint32_t(p.seq-last_)>=0x80000000u || p.seq==last_) return false;
        last_=p.seq;
        return true;
    }
};
