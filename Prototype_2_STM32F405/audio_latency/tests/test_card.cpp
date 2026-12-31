// In-memory FAT stand-in for the actual SETUP transaction code.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "h743/kit.h"
struct Entry { const char *path; uint8_t bytes[Kit::slotSize]; unsigned len; bool present; };
Entry files[]={{"KIT.DSB"},{"DSB.NEW"},{"DSB.OLD"},{"DSB0.CFG"},{"DSB1.CFG"},{"K05.DSB"},{"K05.OLD"}};
Entry &findFile(const char *s) {
    for(auto &e:files) if(!strcmp(e.path,s)) return e;
    assert(false); return files[0];
}
struct File {
    Entry *e;
    unsigned cursor=0;
    operator bool() const{return e;}
    bool isDirectory(){return false;}
    unsigned size(){return e->len;}
    void close(){}
    unsigned read(void *p,unsigned n) {
        if(n>e->len-cursor)return 0;
        memcpy(p,e->bytes+cursor,n);cursor+=n;return n;
    }
    unsigned write(const uint8_t *p,unsigned n) {
        if(n>sizeof e->bytes-e->len)return 0;
        memcpy(e->bytes+e->len,p,n);e->len+=n;return n;
    }
};
using FIL=File;
using UINT=unsigned;
constexpr int FA_READ=1,FA_WRITE=2,FA_CREATE_ALWAYS=4,FA_CREATE_NEW=8,FR_OK=0;
struct Card {
    bool exists(const char *s){return findFile(s).present;}
    bool remove(const char *s){findFile(s).present=false;return true;}
    File open(const char *s,int mode) {
        auto &e=findFile(s);
        if(mode&FA_WRITE){e.present=true;e.len=0;}
        return {e.present?&e:nullptr};
    }
} SD;
int f_open(FIL *f,const char *s,int mode) {
    if(SD.exists(s))return 1;
    *f=SD.open(s,mode);return FR_OK;
}
int f_close(FIL *){return FR_OK;}
int f_write(FIL *f,const uint8_t *p,UINT n,UINT *done){*done=f->write(p,n);return FR_OK;}
bool failRename=false,permission=true;
int f_rename(const char *a,const char *b){
    if(failRename && !strcmp(a,"DSB.NEW"))return 1;
    auto &src=findFile(a);auto &dst=findFile(b);
    if(!src.present || dst.present)return 1;
    memcpy(dst.bytes,src.bytes,src.len);dst.present=true;dst.len=src.len;src.present=false;
    return FR_OK;
}
uint8_t ram[320*1024],payload[Kit::slotSize];
bool cacheRequested(){return permission;}
bool readCard(File &f,const Kit::Header &h,bool,bool) {
    return ~Kit::update(Kit::start(h),f.e->bytes+32,h.bytes())==h.checksum;
}
#include "h743/card.inc"
int main(int argc,char **argv){
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned n=fread(payload,1,sizeof payload,f);fclose(f);
    assert(n>sizeof ram+32);
    auto send=[&](){
        assert(beginKit());
        assert(!appendKit(1,payload,1));
        for(unsigned j=0;j<n;j+=512)assert(appendKit(j,payload+j,n-j>512?512:n-j));
        return finishKit(true);
    };
    permission=false;assert(!send() && !SD.exists("KIT.DSB"));
    permission=true;assert(send());
    payload[40]^=1;assert(!send() && validKit("KIT.DSB"));
    payload[40]^=1;
    failRename=true;assert(!send() && validKit("KIT.DSB"));
    failRename=false;assert(send() && validKit("DSB.OLD"));
    assert(beginKit());abortKit();assert(!SD.exists("DSB.NEW"));
    assert(beginKit(5));
    for(unsigned j=0;j<n;j+=512)assert(appendKit(j,payload+j,n-j>512?512:n-j));
    assert(finishKit(true) && validKit("K05.DSB") && validKit("KIT.DSB"));
    assert(!beginKit(10));
    Pedal::Bank b,c;
    b.defaults();
    b.serial=1;
    uint32_t legacy=~Kit::update(~0u,(uint8_t*)&b,offsetof(Pedal::Bank,kit));
    memcpy(b.kit,&legacy,4);
    assert(b.migrate() && b.kit[0]==0);
    b.serial=0;
    b.kit[1]=5;strcpy(b.names[4],"80's Pop");
    b.serial=1;
    legacy=~Kit::update(~0u,(uint8_t*)&b,offsetof(Pedal::Bank,playing));
    memcpy(b.playing,&legacy,4);
    assert(b.migrate(offsetof(Pedal::Bank,playing)) && b.kit[1]==5);
    assert(b.playing[0]==Pedal::SameAsIdle && b.binding(1,true)==Pedal::Next);
    b.options[1].length=3;b.patterns[1].tracks[2]=0x1234;
    memset(b.playing,24,4);b.playing[1]=Pedal::Fill;
    legacy=~Kit::update(~0u,(uint8_t*)&b,offsetof(Pedal::Bank,second));
    memcpy(b.second,&legacy,4);
    assert(b.migrate(offsetof(Pedal::Bank,second)));
    assert(b.playing[0]==Pedal::SameAsIdle && b.binding(1,true)==Pedal::Fill);
    assert(b.options[1].length==3 && b.patterns[1].tracks[2]==0x1234);
    b.second[1].type=4;b.fills[1][1].notes[31]=255;b.fills[1][0].notes[0]=3;
    b.playing[1]=Pedal::FillB;
    b.serial=0;b.playing[0]=Pedal::Crash;
    assert(writeBank(b));b.actions[2]=Pedal::Fill;
    assert(writeBank(b));readBank(c);assert(c.binding(0,true)==Pedal::Crash && c.actions[2]==Pedal::Fill && c.kit[1]==5 && !strcmp(c.names[4],"80's Pop"));
    assert(c.binding(1,true)==Pedal::FillB && c.binding(1,false)==Pedal::Next);
    assert(c.second[1].type==4 && c.fills[1][1].notes[31]==255 && c.fills[1][0].notes[0]==3);
    assert(c.fills[0][1].notes[31]==0);
    files[4].bytes[100]^=1;
    c=Pedal::Bank{};readBank(c);assert(c.serial==1 && c.actions[2]==Pedal::Off);
    assert(!writeBank(c));
    puts("PASS SD staging, rollback, backup, permissions and preset recovery");
}
