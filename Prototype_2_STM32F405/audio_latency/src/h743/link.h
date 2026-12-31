#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "kit.h"
namespace Link {
inline uint32_t crc(const char *s) {
    return ~Kit::update(~0u,(const uint8_t*)s,strlen(s));
}
template<class Port> void send(Port &port,unsigned id,const char *body) {
    char frame[1110];
    snprintf(frame+9,sizeof frame-9,"%08x %s",id,body);
    snprintf(frame,9,"%08x",unsigned(crc(frame+9)));
    frame[8]=' ';
    port.print(frame);
    port.print('\n');
}
struct Reader {
    char frame[1110];
    unsigned used=0,id=0;
    const char *read(char c) {
        if(c!='\n') {
            if(used<sizeof frame-1) frame[used++]=c;
            return nullptr;
        }
        frame[used]=0;
        unsigned n=used,check;
        used=0;
        if(n<19 || n>=sizeof frame-1 || frame[8]!=' ' || frame[17]!=' ' ||
           sscanf(frame,"%8x %8x",&check,&id)!=2 || check!=crc(frame+9)) return nullptr;
        return frame+18;
    }
};
}
