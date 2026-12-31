#include "link.h"
Uart bridge(Board::wifiRX,Board::wifiTX);
Link::Reader reader;
char password[17]={};
uint32_t lastRequest=0;


void exitSetup() {
    selectMode(true);
    abortKit();
    password[0]=0;
    setupMode=false;
    displayClear();
}
bool command(const char *cmd,char *answer) {
    if(!strncmp(cmd,"OPEN ",5) && strlen(cmd+5)==12) {
        if(!setupMode) {setupMode=true;selectMode(true);}
        strcpy(password,cmd+5);
        lastRequest=millis();
        return true;
    }
    if(!setupMode) return false;
    lastRequest=millis();
    if(!strcmp(cmd,"LIVE")) {exitSetup();return true;}
    if(!strcmp(cmd,"KITS")) {
        snprintf(answer,256,"%u",bank.kit[bank.selected]);
        for(auto &name:bank.names) {strcat(answer,"|");strcat(answer,name);}
        return true;
    }
    if(!strcmp(cmd,"GET")) {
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
        if(used+9>512) return false;
        snprintf(answer+used,512-used," %d %d %d",clockSettings.stopDelaySeconds,
                 clockSettings.countBeats,clockSettings.crashOnStop);
        return true;
    }
    if(!strcmp(cmd,"FILLA") || !strcmp(cmd,"FILLB")) {
        selectMode(true);
        action(cmd[4]=='B'?Pedal::FillB:Pedal::Fill);
        return true;
    }
    if(!strcmp(cmd,"LISTEN")) {
        if(playbackPattern!=PlayPattern::Groove) return false;
        selectMode(true);
        auto preview=clockSettings;
        preview.mode=FootMode::Loop;
        noInterrupts();
        grooveClock.configure(preview,barSteps(),barQuarters());
        grooveClock.foot(audioFrameClock);
        interrupts();
        return true;
    }
    if(!strcmp(cmd,"QUIET")) {selectMode(true);return true;}
    if(!strcmp(cmd,"ABORT")) {abortKit();return true;}
    static int target=0;
    char extra;
    if(sscanf(cmd,"BEGIN %d%c",&target,&extra)==1 && target>=0 && target<=9)
        return storage.sd && beginKit(target);
    if(!strcmp(cmd,"END")) {
        if(!finishKit(storage.qspiId==0xef4017 || storage.qspiId==0xef7017)) return false;
        if(target==9) {selectMode(true);return loadFillSample();}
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
        selectMode(true);return loadPreset(i);
    }
    if(sscanf(cmd,"TEST %d%c",&i,&extra)==1 && i>=0 && i<=8) {
        if(i==8 && !customFrames) return false;
        noInterrupts();
        if(i==8) fillVoice.strike(Timing::Custom);
        else strikeMask(1u<<i);
        interrupts();return true;
    }
    const bool persist=!strncmp(cmd,"SAVE ",5);
    if(persist ? !storage.sd : strncmp(cmd,"TEMP ",5)!=0) return false;
    const char *p=cmd+5;
    constexpr int limits[]={7,15,24,24,24,24,5,11,3,300,1,64,1,100,100,100,100,100,100,100,3,1,25,25,25,25,4,3,4,1,1,1,4,16,65535,65535,65535,65535,65535,65535,65535,65535,4,3,4,1,1,1};
    static_assert(sizeof limits/sizeof limits[0]==48,"control count");
    uint16_t v[48+64+3];
    for(int j=0;j<115;j++) {
        char *end;
        long value=strtol(p,&end,10);
        int minimum=j==9?20:(j==112||j==113?1:0);
        int maximum=j<48?limits[j]:j<112?255:j==112?10:j==113?16:1;
        if(end==p || value<minimum || value>maximum || *end!=' ') return false;
        v[j]=value; p=end+1;
    }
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
        b.actions[j]=v[j+2];
        b.playing[j]=v[j+22];
    }
    s.pattern=PlayPattern(v[6]);s.groove.groove=Groove(v[7]);s.clock.mode=FootMode(v[8]);s.clock.bpm=v[9];
    s.groove.cymbal=Cymbal(v[10]);s.groove.crashEvery=v[11];s.routing.mode=OutputMode(v[12]);
    for(int j=0;j<7;j++) s.volumes.percent[j]=v[13+j];
    s.clock.rate=FootRate(v[20]);s.clock.startCounter=v[21];
    s.clock.stopDelaySeconds=v[112];s.clock.countBeats=v[113];s.clock.crashOnStop=v[114];
    b.presets[b.selected]=SettingsCodec::encode(s,1);
    selectMode(true);
    unsigned previous=currentKit;
    if(!switchKit(id)) return false;
    if(persist && !writeBank(b)) {
        if(previous!=currentKit) switchKit(previous);
        return false;
    }
    bank=b;showKit();restore(s);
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
