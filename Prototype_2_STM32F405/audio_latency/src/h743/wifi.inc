#include "link.h"
Uart bridge(Board::wifiRX,Board::wifiTX);
Link::Reader reader;
char password[17]={};
uint32_t lastRequest=0;
void enqueue(HitGate &,bool);
static uint16_t webBpm=0;
static uint8_t webCymbal=0,webMaster=0;
static bool uploading=false;

// All decoding, file access and checks happen before the audio critical section.
bool publishEdit(Pedal::Bank &next,DeviceSettings s,bool persist,bool explicitTempo) {
    unsigned id=next.kit[next.selected];
    const unsigned previous=currentKit;
    bool swap=id!=currentKit || refreshKit;
    StagedKit staged{};
    if(swap) {
        for(int j=0;j<5;j++){staged.clips[j]=audioPcm[j];staged.lengths[j]=audioLengths[j];}
        if(!storage.sd || !prepareKit(id,staged)) {
            // Installing a new QSPI cache unmaps playing samples. Only do it at rest.
            noInterrupts();
            bool quiet=!grooveClock.running() && !roll.active && !roll.pending && !activeVoices
                       && liveRead==liveWrite && !grooveClock.awaitingTempo() && !paused;
            if(quiet) modeChanging=true;
            interrupts();
            if(!quiet) return false;
            bool ok=storage.sd && switchKit(id);
            modeChanging=false;
            if(!ok) return false;
            swap=false;
        }
    }
    const bool changed=s.pattern!=playbackPattern;
    const bool continuous=!changed && s.pattern==PlayPattern::Groove;
    if(!explicitTempo && continuous && !grooveClock.awaitingTempo()) s.clock.bpm=grooveClock.bpm();
    next.presets[next.selected]=SettingsCodec::encode(s,1);
    if(persist && !writeBank(next)) {
        if(previous!=currentKit) switchKit(previous);
        return false;
    }
    noInterrupts();
    const uint32_t oldSteps=barSteps(),oldPeriod=grooveClock.stepPeriod();
    if(swap){
        activateKit(staged,storage);
        mixer=VoiceMixer(staged.clips,staged.lengths,8);
        currentKit=id; refreshKit=false;
    }
    bank=next;
    playbackPattern=s.pattern;selectedGroove=s.groove.groove;
    selectedCymbal=s.groove.cymbal;crashEvery=s.groove.crashEvery;
    clockSettings=s.clock;volumeSettings=s.volumes;routingSettings=s.routing;
    mixer.setVolumes(volumeSettings,swap);mixer.setRouting(routingSettings,swap);
    if(continuous) editClock(oldSteps,oldPeriod,explicitTempo);
    else if(changed){
        clearSequence();paused=false;patternPhase=0;
        grooveClock.configure(clockSettings,barSteps(),barQuarters());
    }
    interrupts();
    showKit();
    return true;
}


void exitSetup() {
    abortKit();uploading=false;
    password[0]=0;
    setupMode=false;
    displayClear();
}
bool command(const char *cmd,char *answer) {
    if(!strncmp(cmd,"OPEN ",5) && strlen(cmd+5)==12) {
        setupMode=true;
        strcpy(password,cmd+5);
        lastRequest=millis();
        return true;
    }
    if(!setupMode) return false;
    lastRequest=millis();
    if(!strcmp(cmd,"LIVE")) {exitSetup();return true;}
    if(!strcmp(cmd,"STATE")){
        noInterrupts();
        const auto id=bank.selected;
        const int run=paused?2:grooveClock.running()?1:0;
        const unsigned bpm=grooveClock.bpm(),phase=grooveClock.phase(),steps=barSteps();
        const unsigned fill=roll.active?roll.slot+1:roll.pending?roll.slot+3:0;
        const unsigned count=grooveClock.awaitingTempo()||grooveClock.counting()?1+grooveClock.countPosition():0;
        const int pending=pendingPreset;
        const bool armed=grooveClock.stopArmed(audioFrameClock);
        interrupts();
        snprintf(answer,128,"%u %d %u %u %u %u %u %d %d",id,run,bpm,phase,steps,fill,count,pending,armed);
        return true;
    }
    if(!strcmp(cmd,"STOMP")){enqueue(hitGate,false);return true;}
    if(!strcmp(cmd,"PAUSE")){
        if(!paused&&!grooveClock.running())return false;
        action(Pedal::PlayPause);return true;
    }
    if(!strcmp(cmd,"COUNT")){
        if(playbackPattern!=PlayPattern::Groove || clockSettings.mode==FootMode::Manual)return false;
        noInterrupts();
        clearSequence();mixer.stop();paused=false;liveRead=liveWrite;
        grooveClock.configure(clockSettings,barSteps(),barQuarters());
        grooveClock.resetTempo();
        interrupts();return true;
    }
    if(!strcmp(cmd,"QUIET")) {selectMode(true);return true;}
    if(pendingPreset>=0 && !uploading && strcmp(cmd,"ABORT")) return false;
    if(!strcmp(cmd,"KITS")) {
        snprintf(answer,256,"%u",bank.kit[bank.selected]);
        for(auto &name:bank.names) {strcat(answer,"|");strcat(answer,name);}
        return true;
    }
    if(!strcmp(cmd,"GET")) {
        webBpm=clockSettings.bpm;webCymbal=int(selectedCymbal);webMaster=volumeSettings.percent[6];
        const auto &o=bank.options[bank.selected];
        snprintf(answer,256,"%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
            bank.selected,bank.latch,bank.actions[0],bank.actions[1],bank.actions[2],bank.actions[3],
            int(playbackPattern),int(selectedGroove),int(clockSettings.mode),clockSettings.bpm,
            int(selectedCymbal),crashEvery,int(routingSettings.mode),
            volumeSettings.percent[0],volumeSettings.percent[1],volumeSettings.percent[2],
            volumeSettings.percent[3],volumeSettings.percent[4],volumeSettings.percent[5],volumeSettings.percent[6],
            storage.sd,storage.settings,int(clockSettings.rate),clockSettings.startCounter,
            bank.playing[0],bank.playing[1],bank.playing[2],bank.playing[3],
            o.start,o.length,o.type,o.crash,o.overlay,o.hold,o.change);
        const auto &pattern=bank.patterns[bank.selected];
        unsigned used=strlen(answer);
        snprintf(answer+used,256-used," %u %u %u %u %u %u %u %u %u",
            pattern.steps,pattern.tracks[0],pattern.tracks[1],pattern.tracks[2],pattern.tracks[3],
            pattern.tracks[4],pattern.tracks[5],pattern.tracks[6],pattern.tracks[7]);
        const auto &b=bank.second[bank.selected];
        used=strlen(answer);
        used+=snprintf(answer+used,512-used," %u %u %u %u %u %u",b.start,b.length,b.type,b.crash,b.overlay,b.hold);
        for(auto &fill:bank.fills[bank.selected]) for(auto mask:fill.notes) {
            if(used+5>512) return false;
            used+=snprintf(answer+used,512-used," %u",unsigned(mask));
        }
        if(used+22>512) return false;
        snprintf(answer+used,512-used," %d %d %d %u %u %u %u",clockSettings.stopDelaySeconds,
                 clockSettings.countBeats,clockSettings.crashOnStop,bank.doubles[0],bank.doubles[1],bank.doubles[2],bank.doubles[3]);
        return true;
    }
    if(!strcmp(cmd,"FILLA") || !strcmp(cmd,"FILLB")) {
        action(cmd[4]=='B'?Pedal::FillB:Pedal::Fill);
        return true;
    }
    if(!strcmp(cmd,"HEARA") || !strcmp(cmd,"HEARB")){
        unsigned slot=cmd[4]=='B';
        auto o=slot?bank.second[bank.selected]:bank.options[bank.selected];
        o.start=Timing::Now;
        noInterrupts();
        roll.request(o,4,false,false,barQuarters(),grooveClock.stepPeriod()*barSteps(),slot,&bank.fills[bank.selected][slot]);
        interrupts();return true;
    }
    if(!strcmp(cmd,"LISTEN")) {
        if(playbackPattern!=PlayPattern::Groove) return false;
        noInterrupts();
        if(paused)paused=false;
        if(!grooveClock.running()){
            auto preview=clockSettings;
            if(preview.mode==FootMode::Manual)preview.mode=FootMode::Loop;
            grooveClock.configure(preview,barSteps(),barQuarters());
            grooveClock.foot(audioFrameClock);
        }
        interrupts();return true;
    }
    if(!strcmp(cmd,"ABORT")) {abortKit();uploading=false;return true;}
    static int target=0;
    char extra;
    if(sscanf(cmd,"BEGIN %d%c",&target,&extra)==1 && target>=0 && target<=9)
        return target<9 && !uploading && storage.sd && (uploading=beginKit(target));
    if(!strcmp(cmd,"END")) {
        if(!uploading)return false;
        uploading=false;
        if(!finishKit(storage.qspiId==0xef4017 || storage.qspiId==0xef7017)) return false;
        if(target==currentKit) refreshKit=true;
        return true;
    }
    if(!strncmp(cmd,"DATA ",5)) {
        char *end;
        auto offset=strtoul(cmd+5,&end,10);
        if(*end!=' ' || end==cmd+5) return false;
        ++end;
        unsigned len=strlen(end);
        if(!len || len>1024 || len%2) return false;
        uint8_t buf[512];
        for(unsigned j=0;j<len;j++) {
            const char *hex="0123456789abcdef";
            auto p=strchr(hex,end[j]);
            if(!p) return false;
            if(j%2) buf[j/2]|=p-hex;
            else buf[j/2]=(p-hex)<<4;
        }
        return appendKit(offset,buf,len/2);
    }
    int i;
    if(sscanf(cmd,"LOAD %d%c",&i,&extra)==1 && i>=0 && i<8) {
        if(grooveClock.running()&&!paused){
            requestPreset(i);
            return pendingPreset==i || bank.selected==i;
        }
        selectMode(true);return loadPreset(i);
    }
    if(sscanf(cmd,"TEST %d%c",&i,&extra)==1 && i>=0 && i<=8) {
        if(i==8 && !customFrames) return false;
        noInterrupts();
        if(i==8) fillVoice.strike(Timing::Custom);
        else strikeMask(1u<<i);
        interrupts();return true;
    }
    if(uploading || pendingPreset>=0)return false;
    const bool edit=!strncmp(cmd,"EDIT ",5);
    const bool persist=!strncmp(cmd,"SAVE ",5);
    if(persist ? !storage.sd : !edit && strncmp(cmd,"TEMP ",5)!=0) return false;
    const char *p=cmd+5;
    constexpr int limits[]={7,15,24,24,24,24,5,11,4,300,1,64,1,100,100,100,100,100,100,100,3,1,25,25,25,25,4,3,4,1,1,2,4,16,65535,65535,65535,65535,65535,65535,65535,65535,4,3,4,1,1,2};
    static_assert(sizeof limits/sizeof limits[0]==48,"control count");
    uint16_t v[48+64+3+4];
    for(int j=0;j<119;j++) {
        char *end;
        long value=strtol(p,&end,10);
        int minimum=j==9?20:(j==112||j==113?1:0);
        int maximum=j<48?limits[j]:j<112?255:j==112?10:j==113?16:j==114?1:24;
        if(end==p || value<minimum || value>maximum || *end!=' ') return false;
        v[j]=value; p=end+1;
    }
    if(edit && v[0]!=bank.selected) return false;
    auto b=bank;
    auto s=snapshot();
    if(p[0]<'0' || p[0]>'8' || p[1]!='|' || strlen(p+2)>16) return false;
    unsigned id=p[0]-'0';
    for(auto c=p+2;*c;c++) if(*c<32 || *c>126 || *c=='|') return false;
    if(id) { memset(b.names[id-1],0,17); strcpy(b.names[id-1],p+2); }
    b.selected=v[0]; b.latch=v[1];
    b.kit[b.selected]=id;
    b.options[b.selected]={uint8_t(v[26]),uint8_t(v[27]),uint8_t(v[28]),uint8_t(v[29]),
                           uint8_t(v[30]),uint8_t(v[31]),uint8_t(v[32]),0};
    b.second[b.selected]={uint8_t(v[42]),uint8_t(v[43]),uint8_t(v[44]),uint8_t(v[45]),
                          uint8_t(v[46]),uint8_t(v[47]),Timing::Bar,0};
    for(unsigned n=0;n<64;n++) b.fills[b.selected][n/32].notes[n%32]=v[48+n];
    auto &pattern=b.patterns[b.selected];
    pattern.steps=v[33];
    if(!pattern.valid()) return false;
    for(unsigned j=0;j<8;j++) pattern.tracks[j]=v[34+j];
    if(!b.options[b.selected].valid() || ((v[28]==3 || v[44]==3) && !customFrames)) return false;
    for(int j=0;j<4;j++) {
        b.doubles[j]=v[115+j];
        b.actions[j]=v[j+2];
        b.playing[j]=v[j+22];
    }
    s.pattern=PlayPattern(v[6]);s.groove.groove=Groove(v[7]);s.clock.mode=FootMode(v[8]);s.clock.bpm=v[9];
    s.groove.cymbal=Cymbal(v[10]);s.groove.crashEvery=v[11];s.routing.mode=OutputMode(v[12]);
    for(int j=0;j<7;j++) s.volumes.percent[j]=v[13+j];
    s.clock.rate=FootRate(v[20]);s.clock.startCounter=v[21];
    s.clock.stopDelaySeconds=v[112];s.clock.countBeats=v[113];s.clock.crashOnStop=v[114];
    // Footswitch changes must survive an unrelated slider or grid edit.
    if(v[10]==webCymbal)s.groove.cymbal=selectedCymbal;
    if(v[19]==webMaster)s.volumes.percent[6]=volumeSettings.percent[6];
    if(!publishEdit(b,s,persist,v[9]!=webBpm)){
        if(id!=currentKit || refreshKit){strcpy(answer,"KIT_BUSY");return true;}
        return false;
    }
    webBpm=v[9];webCymbal=v[10];webMaster=v[19];
    return true;
}
void serviceLink() {
    while(bridge.available()) {
        auto body=reader.read(bridge.read());
        if(!body) continue;
        char result[512]="OK";
        bool ok=command(body,result);
        if(setupMode) lastRequest=millis();
        Link::send(bridge,reader.id,ok?result:"ERR");
    }
    if(setupMode && millis()-lastRequest>20000) exitSetup();
}
