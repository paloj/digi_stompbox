// Host fault injection with the production storage algorithm and NOR page constraints.
#define STOMP_STORAGE_TEST
#include "../src/h743/storage.cpp"
#include "../../../RemoteTrigger/src/packet.h"
#include <stdio.h>
Card SD;
static uint8_t pack[Kit::slotSize];
static const int16_t *clips[5];
static uint32_t frames[5];
static Storage boot(){return loadStorage(clips,frames);}
int main(int argc,char **argv) {
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned len=fread(pack,1,sizeof pack,f); fclose(f);
    assert(len>sizeof ram+32);
    assert(!strcmp(boot().source,"ROM"));
    SD.pack={pack,len};
    assert(!strcmp(boot().source,"ROM") && !qspi.writes);
    char marker[]="DigiStompBox cache v1";
    SD.marker={(uint8_t*)marker,sizeof marker-1};
    pack[100]^=1;
    assert(!strcmp(boot().source,"ROM") && !qspi.writes);
    pack[100]^=1;
    qspi.mem[bank[0]+1024]=1;
    assert(!strcmp(boot().source,"ROM") && !qspi.writes);
    qspi.mem[bank[0]+1024]=255;
    assert(!strcmp(boot().source,"QSPI"));
    unsigned copied=0;
    for(int i=0;i<5;++i){
        assert(!memcmp(clips[i],pack+32+copied,2*frames[i]));
        copied+=2*frames[i];
    }
    assert(copied+32==len);
    int count=qspi.writes;
    SD.pack={};
    assert(!strcmp(boot().source,"QSPI") && qspi.writes==count);
    Kit::Header h{Kit::magic,48000,{1,1,1,1,1},0};
    h.checksum=~Kit::update(Kit::start(h),pack+32,10);
    memcpy(pack,&h,32);
    SD.pack={pack,42};
    qspi.failAt=count+2; // cache payload succeeds, commit fails
    assert(!strcmp(boot().source,"SD") && frames[0]==1);
    SD.pack={};
    assert(!strcmp(boot().source,"QSPI") && frames[0]>1);
    DeviceSettings s;
    assert(!settingsLoad(s));
    for(unsigned i=0;i<140;++i){s.clock.bpm=80+i;assert(settingsSave(s));}
    spi.failAt=spi.writes+2;
    s.clock.bpm=99;
    assert(!settingsSave(s));
    assert(settingsLoad(s) && s.clock.bpm==219);
    spi.mem[settingsBase+2000]=1;
    spi.mem[settingsBase+2048]=0;
    settingsLoad(s);assert(!settingsAvailable() && !settingsSave(s));
    TapFilter filter;
    TapPacket p{tapType,8,7,0xffffffff};
    assert(!filter.accept(p,9) && filter.accept(p,8) && !filter.accept(p,8));
    p.seq=0;assert(filter.accept(p,8));
    p.seq=0xffffffff;assert(!filter.accept(p,8));
    p.session=9;assert(filter.accept(p,8));
    p.session=7;assert(!filter.accept(p,8));
    puts("PASS: pack, CRC, SD/RAM, QSPI install/fallback, foreign flash, journal rollover, radio");
}
