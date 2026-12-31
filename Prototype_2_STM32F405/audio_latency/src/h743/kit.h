#pragma once
#include <stdint.h>
#include <stddef.h>

namespace Kit {
constexpr uint32_t magic=0x31425344; // DSB1
constexpr uint32_t slotSize=2*1024*1024;
constexpr uint32_t payloadOffset=256;
struct Header {
    uint32_t tag,rate,frames[5],checksum;
    uint32_t bytes() const {
        if(tag!=magic || rate!=48000) return 0;
        uint32_t total=0;
        for(auto n:frames) {
            if(!n || n>(slotSize-payloadOffset-total)/2) return 0;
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
