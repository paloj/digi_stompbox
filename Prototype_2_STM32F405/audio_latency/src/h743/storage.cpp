#ifdef STOMP_STORAGE_TEST
#include "fake_io.h"
#else
#include "nor.h"
#include <STM32SD.h>
#endif
#include "storage.h"
#include "kit.h"
#include "settings.h"

namespace {
Nor spi(false), qspi(true);
constexpr uint32_t settingsBase=0x7fe000;
constexpr uint32_t bank[2]={0x400000,0x600000};
alignas(32) uint8_t block[4096];
alignas(32) int16_t ram[160*1024];
bool enabled=false;
int latest=-1;
uint32_t sequence=0;
bool blank(const void *p,uint32_t count) {
    auto b=static_cast<const uint8_t*>(p);
    while(count--) if(*b++!=0xff) return false;
    return true;
}
bool erased(Nor &chip,uint32_t addr,uint32_t size) {
    for(uint32_t n=0;n<size;n+=sizeof block)
        if(!chip.read(addr+n,block,sizeof block)||!blank(block,sizeof block)) return false;
    return true;
}
struct Slot {
    Kit::Header head;
    uint32_t serial, inverse;
};
bool valid(const Slot &s) {
    return s.head.bytes() && s.serial && s.serial==~s.inverse;
}
bool verifyBank(uint32_t base,const Kit::Header &h) {
    uint32_t crc=Kit::start(h);
    for(uint32_t i=0;i<h.bytes();i+=sizeof block) {
        uint32_t count=min(uint32_t(sizeof block),h.bytes()-i);
        if(!qspi.read(base+Kit::payloadOffset+i,block,count)) return false;
        crc=Kit::update(crc,block,count);
    }
    return ~crc==h.checksum;
}
bool readCard(File &f,const Kit::Header &h,bool toRam,bool program,uint32_t base=0,int16_t *dest=ram) {
    if(!f.seek(sizeof h)) return false;
    uint32_t crc=Kit::start(h);
    for(uint32_t i=0;i<h.bytes();i+=sizeof block) {
        uint32_t count=min(uint32_t(sizeof block),h.bytes()-i);
        if(f.read(block,count)!=int(count)) return false;
        crc=Kit::update(crc,block,count);
        if(toRam) memcpy(reinterpret_cast<uint8_t*>(dest)+i,block,count);
        if(program) for(uint32_t j=0;j<count;j+=256) {
            if(!qspi.write(base+Kit::payloadOffset+i+j,block+j,min(256u,count-j))) return false;
        }
    }
    return ~crc==h.checksum;
}
bool installBank(File &f,Slot &next,uint32_t base,const Slot &old) {
    // Never reclaim a slot with an unknown header or unverified contents.
    if(valid(old) && verifyBank(base,old.head)) {
        uint32_t span=max(old.head.bytes(),next.head.bytes())+Kit::payloadOffset;
        for(uint32_t i=0;i<span;i+=4096) if(!qspi.erase(base+i)) return false;
    } else if(!erased(qspi,base,Kit::slotSize)) return false;
    if(!readCard(f,next.head,false,true,base)||!verifyBank(base,next.head)) return false;
    Slot check{};
    return qspi.write(base,&next,sizeof next) && qspi.read(base,&check,sizeof check)
           && memcmp(&next,&check,sizeof next)==0;
}
void bindKit(const Kit::Header &h,const int16_t *p,const int16_t **voices,uint32_t *frames) {
    for(unsigned i=0;i<8;++i){voices[i]=p; frames[i]=h.length(i); p+=frames[i];}
}
}

static bool cacheRequested() {
    constexpr char marker[]="DigiStompBox cache v1";
    char buf[sizeof marker]={};
    File file=SD.open("CACHE.OK",FA_READ);
    if(!file) return false;
    bool ok=!file.isDirectory() && file.size()==sizeof(marker)-1 && file.read(buf,sizeof(marker)-1)==sizeof(marker)-1 &&
            !memcmp(buf,marker,sizeof marker);
    file.close();
    return ok;
}

#include "library.inc"

// U8: 2 x 4 KiB journals. A torn page never replaces the most recent valid one.
bool settingsAvailable() { return enabled; }
bool settingsLoad(DeviceSettings &s) {
    latest=-1; sequence=0;
    if(!enabled) return false;
    for(int sector=0;sector<2;++sector) {
        if(!spi.read(settingsBase+4096*sector,block,sizeof block)) {enabled=false;return false;}
        bool owned=false;
        for(int i=0;i<64;++i) {
            SettingsRecord rec;
            memcpy(&rec,block+64*i,64);
            DeviceSettings value;
            if(!blank(&rec,64) && rec.words[0]!=SettingsCodec::magic) enabled=false;
            if(SettingsCodec::decode(rec,value)) {
                owned=true;
                if(latest<0 || rec.words[2]>sequence) {s=value; latest=sector*64+i; sequence=rec.words[2];}
            }
        }
        if(!owned && !blank(block,sizeof block)) enabled=false;
    }
    return latest>=0;
}
bool settingsSave(const DeviceSettings &s) {
    if(!enabled || sequence==UINT32_MAX) return false;
    int index=latest+1;
    SettingsRecord check;
    while(index<128 && (index%64)!=0) {
        if(!spi.read(settingsBase+64*index,&check,64)) return false;
        if(blank(&check,64)) break;
        ++index;
    }
    index%=128;
    uint32_t addr=settingsBase+64*index;
    if(index%64==0) {
        if(!spi.read(addr,block,4096)) return false;
        if(!blank(block,4096)) {
            if(latest<0 || index/64==latest/64 || !spi.erase(addr)) return false;
        }
    }
    auto rec=SettingsCodec::encode(s,sequence+1);
    DeviceSettings verified;
    if(!spi.write(addr,&rec,60)||!spi.write(addr+60,&rec.words[15],4)||
       !spi.read(addr,&check,64)||memcmp(&rec,&check,64)||
       !SettingsCodec::decode(check,verified)) return false;
    latest=index; ++sequence;
    return true;
}
#ifndef STOMP_STORAGE_TEST
#include "card.inc"
#endif
