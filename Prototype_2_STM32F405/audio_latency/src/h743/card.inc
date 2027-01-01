// Included by storage.cpp. FatFs runs only from the foreground setup service.
#include "pedal.h"
namespace {
const char *const paths[]={"DSB0.CFG","DSB1.CFG"};
int activeConfig=-1;
bool loadConfig(int id,Pedal::Bank &out) {
    File f=SD.open(paths[id],FA_READ);
    if(!f) return false;
    constexpr unsigned legacy=offsetof(Pedal::Bank,kit)+4;
    constexpr unsigned v29=offsetof(Pedal::Bank,playing)+4;
    constexpr unsigned v30=offsetof(Pedal::Bank,options)+4;
    constexpr unsigned v31=offsetof(Pedal::Bank,second)+4;
    unsigned n=f.size();
    bool ok=!f.isDirectory() && (n==sizeof out || n==legacy || n==v29 || n==v30 || n==v31 || n==offsetof(Pedal::Bank,doubles)+4) && f.read(&out,n)==int(n)
            && (n==sizeof out?out.valid():out.migrate(n-4));
    f.close();
    return ok;
}
FIL transfer;
bool writing=false;
uint32_t position=0;
bool validKit(const char *path,bool installing=false,bool fill=false) {
    File f=SD.open(path,FA_READ);
    if(!f) return false;
    Kit::Header h{};
    bool ok=!f.isDirectory() && f.read(&h,sizeof h)==sizeof h && h.bytes() &&
        (!fill || (h.count()==5 && h.frames[0]<=48000 && h.bytes()==2*h.frames[0]+8)) &&
        f.size()==sizeof h+h.bytes() && readCard(f,h,false,false);
    f.close();
    return ok && (!installing || h.bytes()<=sizeof ram || cacheRequested());
}
}
void readBank(Pedal::Bank &b) {
    for(int id=0;id<2;id++) {
        Pedal::Bank tmp;
        if(loadConfig(id,tmp) && tmp.serial>b.serial) {b=tmp;activeConfig=id;}
    }
}
bool writeBank(Pedal::Bank &b) {
    int id=activeConfig==0?1:0;
    Pedal::Bank check;
    if(writing || b.serial==UINT32_MAX) return false;
    if(SD.exists(paths[id]) && !loadConfig(id,check)) return false;
    ++b.serial;
    b.checksum=b.crc();
    if(!b.valid()) return false;
    File f=SD.open(paths[id],FA_CREATE_ALWAYS|FA_WRITE);
    if(!f) return false;
    bool ok=!f.isDirectory() && f.write((const uint8_t*)&b,sizeof b)==sizeof b;
    f.close();
    if(!ok || !loadConfig(id,check) || check.serial!=b.serial) return false;
    activeConfig=id;
    return true;
}
void abortKit() {
    if(!writing) return;
    f_close(&transfer);
    writing=false;
    SD.remove("DSB.NEW");
}
static unsigned destination=0;
bool beginKit(unsigned id=0) {
    if(id>9) return false;
    destination=id;
    abortKit();
    position=0;
    writing=f_open(&transfer,"DSB.NEW",FA_CREATE_NEW|FA_WRITE)==FR_OK;
    return writing;
}
bool appendKit(uint32_t offset,const uint8_t *bytes,unsigned n) {
    UINT done=0;
    return writing && offset==position && n && n<=512 && position+n<=Kit::slotSize-224 &&
           f_write(&transfer,bytes,n,&done)==FR_OK && done==n && (position+=n);
}
bool finishKit(bool cacheAvailable) {
    if(!writing) return false;
    writing=false;
    bool ok=f_close(&transfer)==FR_OK && (destination!=9 || position<=96040) && (position<=sizeof ram+32 || cacheAvailable)
            && validKit("DSB.NEW",true,destination==9);
    const char *path=Kit::path(destination), *backup=Kit::path(destination,true);
    bool old=SD.exists(path);
    if(ok && old) {
        ok=validKit(path);
        if(ok && SD.exists(backup)) ok=validKit(backup) && SD.remove(backup);
        if(ok) ok=f_rename(path,backup)==FR_OK;
    }
    if(ok && f_rename("DSB.NEW",path)==FR_OK) return true;
    if(old && !SD.exists(path)) f_rename(backup,path);
    SD.remove("DSB.NEW");
    return false;
}
