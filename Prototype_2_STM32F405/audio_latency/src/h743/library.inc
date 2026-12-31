// Foreground only. Stop all voices before changing RAM or the QSPI map.
namespace {
Slot cachedSlots[2];
bool mapped=false, cacheReady=false;
int playingSlot=-1;
unsigned activeOffset=0,activeBytes=0;
int newestSlot() {
    int best=-1;
    for(int i=0;i<2;++i)
        if(valid(cachedSlots[i]) && (best<0 || cachedSlots[i].serial>cachedSlots[best].serial)) best=i;
    return best;
}
bool useSlot(int id,Storage &s,const int16_t **voices,uint32_t *frames) {
    if(id<0 || (!mapped && !qspi.map())) return false;
    mapped=true;
    auto data=reinterpret_cast<const int16_t*>(qspi.mappedBase()+bank[id]+Kit::payloadOffset);
    bindKit(cachedSlots[id].head,data,voices,frames);
    playingSlot=id;activeBytes=0;
    s.source="QSPI"; s.cached=true;
    return true;
}
bool loadFile(File &f,Storage &s,const int16_t **voices,uint32_t *frames,bool startup) {
    Kit::Header h{};
    if(f.isDirectory() || f.read(&h,sizeof h)!=sizeof h || !h.bytes() || f.size()!=sizeof h+h.bytes()) return false;
    bool fits=h.bytes()<=sizeof ram;
    int match=-1;
    for(int i=0;i<2;i++) if(valid(cachedSlots[i]) && !memcmp(&h,&cachedSlots[i].head,sizeof h)) match=i;
    // A cached payload has already passed CRC at boot or after programming.
    if(!fits && match>=0) return useSlot(match,s,voices,frames);
    if(!readCard(f,h,startup && fits,false)) return false;
    if(fits && !startup) {
        // Check before replacing the current RAM payload.
        if(!readCard(f,h,true,false)) {s.message="RAM reload failed";return false;}
    }
    if(match<0 && cacheReady && (!fits || startup) && cacheRequested()) {
        int latest=newestSlot();
        int target=playingSlot>=0?1-playingSlot:(latest==0?1:0);
        uint32_t serial=latest<0?1:cachedSlots[latest].serial+1;
        Slot next{h,serial,~serial};
        if(mapped && !qspi.unmap()) {
            s.message="Map failed";
            return false;
        }
        mapped=false;
        if(serial && installBank(f,next,bank[target],cachedSlots[target])) {
            cachedSlots[target]=next;
            match=target;
        } else {
            cachedSlots[target]={};
            if(playingSlot>=0) mapped=qspi.map();
        }
    }
    if(fits) {
        activeOffset=0;activeBytes=h.bytes();
        bindKit(h,ram,voices,frames);
        s.source="SD";s.cached=false;playingSlot=-1;
        return true;
    }
    return useSlot(match,s,voices,frames);
}
}
bool selectKit(unsigned id,Storage &s,const int16_t **voices,uint32_t *frames,bool startup) {
    if(id>8 || !s.sd) return false;
    const char *path=Kit::path(id);
    if(!SD.exists(path)) path=Kit::path(id,true);
    File f=SD.open(path,FA_READ);
    if(!f) {
        if(id || startup) return false;
        activeBytes=0;s.source="ROM";s.cached=false;playingSlot=-1;
        return true;
    }
    bool ok=loadFile(f,s,voices,frames,startup);
    f.close();
    if(ok) s.message="Kit ready";
    else if(playingSlot>=0 && !mapped) s.message="Map failed";
    return ok;
}
Storage loadStorage(const int16_t **voices,uint32_t *frames) {
    Storage state;
    state.spiId=spi.init();
    state.settings=enabled=Nor::supported(state.spiId);
    state.qspiId=qspi.init();
    cacheReady=Nor::supported(state.qspiId);
    mapped=false;playingSlot=-1;activeBytes=0;
    for(int i=0;i<2;i++) {
        Slot &slot=cachedSlots[i];
        slot={};
        if(!cacheReady) continue;
        if(!qspi.read(bank[i],&slot,sizeof slot)) {cacheReady=false;slot={};continue;}
        if(!valid(slot) || !verifyBank(bank[i],slot.head)) slot={};
    }
    SD.setDx(Board::d0,Board::d1,Board::d2,Board::d3);
    SD.setCK(Board::sdCK); SD.setCMD(Board::sdCMD);
    state.sd=SD.begin();
#ifndef STOMP_STORAGE_TEST
    // A saved numbered kit is loaded after reading the preset bank. Avoid
    // evicting either warm cache slot by installing KIT.DSB first.
    if(state.sd && (SD.exists("DSB0.CFG") || SD.exists("DSB1.CFG"))) return state;
#endif
    if(selectKit(0,state,voices,frames,true)) return state;
    if(state.sd) state.message="Check kit / CACHE.OK";
    useSlot(newestSlot(),state,voices,frames);
    return state;
}

// Foreground preload. Never unmap QSPI or touch the playing RAM span.
bool prepareKit(unsigned id,StagedKit &next) {
    if(id>8) return false;
    next.slot=-1;next.offset=next.bytes=0;
    const char *path=Kit::path(id);
    if(!SD.exists(path)) path=Kit::path(id,true);
    File f=SD.open(path,FA_READ);
    if(!f) return id==0 && !SD.exists(path);
    Kit::Header head{};
    bool ok=!f.isDirectory() && f.read(&head,sizeof head)==sizeof head && head.bytes()
            && f.size()==sizeof head+head.bytes();
    if(ok) {
        ok=false;
        for(int i=0;i<2;++i) {
            if(!valid(cachedSlots[i]) || memcmp(&head,&cachedSlots[i].head,sizeof head)) continue;
            if(!mapped && !qspi.map()) break;
            mapped=true;next.slot=i;
            bindKit(head,reinterpret_cast<const int16_t*>(qspi.mappedBase()+bank[i]+Kit::payloadOffset),
                    next.clips,next.lengths);
            ok=true;break;
        }
        if(!ok && head.bytes()<=sizeof ram-activeBytes) {
            next.bytes=head.bytes();
            next.offset=activeBytes && activeOffset==0 ? sizeof ram-next.bytes : 0;
            auto dest=ram+next.offset/2;
            ok=readCard(f,head,true,false,0,dest);
            if(ok) bindKit(head,dest,next.clips,next.lengths);
        }
    }
    f.close();
    return ok;
}
// Audio interrupt: metadata only. Data has already been checked.
void activateKit(const StagedKit &next,Storage &s) {
    activeBytes=next.bytes;activeOffset=next.offset;playingSlot=next.slot;
    s.cached=next.slot>=0;
    s.source=s.cached?"QSPI":activeBytes?"SD":"ROM";
}
alignas(32) int16_t customSample[48000];
uint32_t customFrames=0;
bool loadFillSample() {
    customFrames=0;
    File f=SD.open(SD.exists("FILL.DSB")?"FILL.DSB":"FILL.OLD",FA_READ);
    if(!f) return false;
    Kit::Header head{};
    bool ok=!f.isDirectory() && f.read(&head,sizeof head)==sizeof head && head.bytes()
            && head.count()==5 && head.frames[0]<=48000 && head.bytes()==2*head.frames[0]+8
            && f.size()==sizeof head+head.bytes() && readCard(f,head,false,false)
            && f.seek(sizeof head) && f.read(customSample,head.frames[0]*2)==int(head.frames[0]*2);
    f.close();
    if(ok) customFrames=head.frames[0];
    return ok;
}
