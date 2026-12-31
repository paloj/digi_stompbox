#pragma once
#include <stdint.h>
#include <stddef.h>

namespace Kit {
inline const char *path(unsigned id,bool backup=false) {
    constexpr const char *files[]={"KIT.DSB","K01.DSB","K02.DSB","K03.DSB","K04.DSB","K05.DSB","K06.DSB","K07.DSB","K08.DSB"};
    constexpr const char *old[]={"DSB.OLD","K01.OLD","K02.OLD","K03.OLD","K04.OLD","K05.OLD","K06.OLD","K07.OLD","K08.OLD"};
    if(id==9) return backup?"FILL.OLD":"FILL.DSB";
    return id>8?nullptr:backup?old[id]:files[id];
}
constexpr uint32_t magic=0x31425344; // DSB1
constexpr uint32_t slotSize=2*1024*1024;
constexpr uint32_t payloadOffset=256;
struct Header {
    uint32_t tag,rate,frames[5],checksum;
    // DSB2 fixes the rate at 48 kHz and uses eight little-endian 24-bit
    // lengths in bytes 4..27. The CRC and QSPI slot format stay unchanged.
    uint32_t count() const {return tag==0x32425344?8:5;}
    uint32_t length(unsigned i) const {
        if(count()==5) return i<5?frames[i]:0;
        auto p=reinterpret_cast<const uint8_t*>(this)+4+3*i;
        return p[0]|(p[1]<<8)|(p[2]<<16);
    }
    uint32_t bytes() const {
        if(count()==5 && (tag!=magic || rate!=48000)) return 0;
        uint32_t total=0;
        for(unsigned i=0;i<count();i++) {
            unsigned n=length(i);
            if((i<5 && !n) || n>(slotSize-payloadOffset-total)/2) return 0;
            total+=n*2;
        }
        return total;
    }
};
static_assert(sizeof(Header)==32,"DSB1 header size");
inline uint32_t update(uint32_t state,const uint8_t *p,size_t n) {
    while(n--) {
        state^=*p++;
        for(int i=0;i<8;i++) state=(state>>1)^((state&1)?0xedb88320u:0);
    }
    return state;
}
inline uint32_t start(const Header &h) {
    return update(~0u,reinterpret_cast<const uint8_t*>(&h),offsetof(Header,checksum));
}
}
