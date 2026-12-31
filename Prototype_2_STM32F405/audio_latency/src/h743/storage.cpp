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
bool readCard(File &f,const Kit::Header &h,bool toRam,bool program,uint32_t base=0) {
    if(!f.seek(sizeof h)) return false;
    uint32_t crc=Kit::start(h);
    for(uint32_t i=0;i<h.bytes();i+=sizeof block) {
        uint32_t count=min(uint32_t(sizeof block),h.bytes()-i);
        if(f.read(block,count)!=int(count)) return false;
        crc=Kit::update(crc,block,count);
        if(toRam) memcpy(reinterpret_cast<uint8_t*>(ram)+i,block,count);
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
    for(unsigned i=0;i<5;++i){voices[i]=p; frames[i]=h.frames[i]; p+=frames[i];}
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

Storage loadStorage(const int16_t **voices,uint32_t *frames) {
    Storage state;
    state.spiId=spi.init();
    state.settings=enabled=Nor::supported(state.spiId);
    state.qspiId=qspi.init();
    bool canCache=Nor::supported(state.qspiId);
    Slot slots[2]{};
    int best=-1;
    if(canCache) for(int i=0;i<2;++i) {
        if(!qspi.read(bank[i],&slots[i],sizeof(Slot))) {canCache=false; best=-1;break;}
        if(valid(slots[i]) && verifyBank(bank[i],slots[i].head) &&
           (best<0 || slots[i].serial>slots[best].serial)) best=i;
    }
    SD.setDx(Board::d0,Board::d1,Board::d2,Board::d3);
    SD.setCK(Board::sdCK); SD.setCMD(Board::sdCMD);
    state.sd=SD.begin();
    if(state.sd) {
        state.message="No KIT.DSB";
        File file=SD.open("KIT.DSB",FA_READ);
        if(file) {
            Kit::Header h{};
            bool ok=!file.isDirectory() && file.read(&h,sizeof h)==sizeof h && h.bytes() && file.size()==sizeof h+h.bytes();
            bool fits=ok && h.bytes()<=sizeof ram;
            if(!ok || !readCard(file,h,fits,false)) state.message="Invalid KIT.DSB";
            else {
                const bool match=best>=0 && !memcmp(&h,&slots[best].head,sizeof h);
                if(match) state.message="Cache current";
                else if(canCache && cacheRequested()) {
                    int target=best==0?1:0;
                    uint32_t serial=best<0?1:slots[best].serial+1;
                    Slot next{h,serial,~serial};
                    if(serial && installBank(file,next,bank[target],slots[target])) {
                        slots[target]=next; best=target; state.message="Cache updated";
                    } else state.message="Cache write refused";
                } else state.message=fits?"SD loaded into RAM":"Need QSPI + CACHE.OK";
                if(fits) {
                    bindKit(h,ram,voices,frames);
                    state.source="SD";
                    file.close();
                    return state;
                }
            }
            file.close();
        }
    }
    if(best>=0 && qspi.map()) {
        auto data=reinterpret_cast<const int16_t*>(qspi.mappedBase()+bank[best]+Kit::payloadOffset);
        bindKit(slots[best].head,data,voices,frames);
        state.source="QSPI"; state.cached=true;
    }
    return state;
}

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
