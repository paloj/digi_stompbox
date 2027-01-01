
uint8_t currentKit=0;
char kitStatus[26]="Default";
bool refreshKit=false;
void showKit() {
    if(currentKit==0) strcpy(kitStatus,"Default");
    else if(currentKit<=8) snprintf(kitStatus,sizeof kitStatus,"%u. %s",currentKit,bank.names[currentKit-1]);
}
bool switchKit(unsigned id) {
    if(id==currentKit && !refreshKit) {showKit();return true;}
    if(!storage.sd || id>8) return false;
    noInterrupts();
    modeChanging=true;
    mixer.stop(); activeVoices=0; liveRead=liveWrite=0; clearSequence();
    interrupts();
    const int16_t *clips[8]={}; uint32_t lengths[8]={};
    for(unsigned i=0;i<5;i++){clips[i]=audioPcm[i];lengths[i]=audioLengths[i];}
    if(!setupMode) {
        char label[22];
        snprintf(label,sizeof label,"Loading kit %u",id);
        row(55,1,label,ST77XX_YELLOW);
        displayFlush(false);
    }
    storage.message="Loading";
    bool ok=selectKit(id,storage,clips,lengths);
    bool unsafe=!strcmp(storage.message,"Map failed") || !strcmp(storage.message,"RAM reload failed");
    if(ok || unsafe) {
        mixer=VoiceMixer(clips,lengths,8);
        mixer.setVolumes(volumeSettings,true);mixer.setRouting(routingSettings,true);
        currentKit=ok?id:255;
        if(unsafe) {storage.source="ROM"; storage.cached=false;}
    }
    if(ok) {refreshKit=false;showKit();}
    else snprintf(kitStatus,sizeof kitStatus,"Kit %u failed / %s",id,storage.source);
    selectMode(true);
    return ok;
}
Pedal::Switch buttons[4];
constexpr uint32_t inputs[]={Board::fs1,Board::fs2,Board::fs3,Board::fs4};
DeviceSettings snapshot() {
    return {playbackPattern,currentGrooveSettings(),clockSettings,panelPreferences(),
            volumeSettings,true,routingSettings};
}
void restore(const DeviceSettings &s) {
    noInterrupts();
    modeChanging=true;
    playbackPattern=s.pattern;
    selectedGroove=s.groove.groove;
    selectedCymbal=s.groove.cymbal;
    crashEvery=s.groove.crashEvery;
    clockSettings=s.clock;
    volumeSettings=s.volumes;
    routingSettings=s.routing;
    mixer.setVolumes(volumeSettings);
    mixer.setRouting(routingSettings);
    interrupts();
    selectMode(true);
}
bool loadPreset(unsigned i) {
    DeviceSettings s;
    if(i>=8 || !SettingsCodec::decode(bank.presets[i],s) || !switchKit(bank.kit[i])) return false;
    bank.selected=i;
    restore(s);
    return true;
}
#include "transition.inc"
// Called with audio interrupts masked. Align subsequent sub-step pulses
// without emitting hits a second time when the grid or tempo changes.
void editClock(unsigned oldSteps,uint32_t oldPeriod,bool explicitTempo) {
    grooveClock.edit(clockSettings,barSteps(),barQuarters(),audioFrameClock,explicitTempo);
    if(!grooveClock.running()) grid={};
    else if(grooveClock.phase() && (oldSteps!=barSteps() || oldPeriod!=grooveClock.stepPeriod())){
        grid.advance(true,grooveClock.phase(),barSteps(),grooveClock.lastStep(),grooveClock.stepPeriod());
        while(grid.advance(false,0,barSteps(),audioFrameClock,grooveClock.stepPeriod())){}
    }
    if(roll.pending||roll.active){
        auto &o=roll.slot?bank.second[bank.selected]:bank.options[bank.selected];
        roll.option=o;
        roll.pattern=bank.fills[bank.selected][roll.slot];
        roll.quarters=barQuarters();
        roll.barFrames=grooveClock.stepPeriod()*barSteps();
        if(roll.pending)roll.freeRun=!grooveClock.running()||o.start==Timing::Now;
        if(!o.hold)roll.held=false;
    }
}
void action(unsigned a,unsigned key=4) {
    using namespace Pedal;
    if(!a || a>=Count) return;
    if(a==Previous || a==Next || (a>=Preset1 && a<FillB)) {
        int queued=pendingPreset;
        unsigned from=queued>=0?unsigned(queued):bank.selected;
        unsigned i=a>=Preset1?a-Preset1:(from+(a==Next?1:7))%8;
        requestPreset(i);
        return;
    }
    if(a==Stop || a==Panic) {
        if(a==Stop && clockSettings.mode==FootMode::Tempo && grooveClock.running() && !paused){
            noInterrupts();
            clearSequence();liveRead=liveWrite;
            grooveClock.stopFromSwitch();
            interrupts();
            return;
        }
        bool mute=a==Panic && !paused;
        selectMode(true);
        if(mute) {noInterrupts(); paused=true; interrupts();}
        return;
    }
    if(a==PlayPause && playbackPattern!=PlayPattern::Groove) {
        clockSettings.mode=FootMode::Loop;
        applyPlayPattern(PlayPattern::Groove);
    }
    if(a==Tap) {
        static uint32_t last=0;
        uint32_t now=millis(), gap=now-last;
        if(last && gap>=200 && gap<=3000) {
            noInterrupts();
            clockSettings.bpm=(60000+gap/2)/gap;
            editClock(barSteps(),grooveClock.stepPeriod(),true);
            interrupts();
        }
        last=now;
        return;
    }
    noInterrupts();
    if(a==PlayPause) {
        if(paused) paused=false;
        else if(grooveClock.running()) {paused=true; mixer.stop(); clearSequence(); liveRead=liveWrite;}
        else {
            if(clockSettings.mode!=FootMode::Tempo) clockSettings.mode=FootMode::Loop;
            grooveClock.configure(clockSettings,barSteps(),barQuarters());
            grooveClock.foot(audioFrameClock);
        }
    } else if(a==Fill || a==FillB) {
        const unsigned which=a==FillB;
        auto o=which?bank.second[bank.selected]:bank.options[bank.selected];
        if(o.type==3 && !customFrames) strcpy(kitStatus,"Load FILL.DSB");
        else roll.request(o,key,key<4 && !(bank.latch&(1<<key)),!paused && grooveClock.running(),
                          barQuarters(),grooveClock.stepPeriod()*barSteps(),which,&bank.fills[bank.selected][which]);
    } else if(a==SwapMetal) selectedCymbal=selectedCymbal==Cymbal::Hihat?Cymbal::Ride:Cymbal::Hihat;
    else if(a==VolumeDown || a==VolumeUp) {
        int v=volumeSettings.percent[6]+(a==VolumeDown?-5:5);
        volumeSettings.percent[6]=constrain(v,0,100);
        mixer.setVolumes(volumeSettings);
    } else if(a>=Kick && a<=Crash) mixer.start(a-Kick);
    interrupts();
}
void scanSwitches(bool reset=false) {
    noInterrupts();
    // A stopped groove may still have long cymbal and drum tails.
    const bool sampleMode=playbackPattern!=PlayPattern::Groove || clockSettings.mode==FootMode::Manual;
    const bool playing=Pedal::isPlaying(paused,grooveClock.running(),
        sampleMode && (mixer.activeMask()!=0 || fillVoice.busy()),roll.active);
    interrupts();
    const auto now=millis();
    for(unsigned i=0;i<4;i++) {
        if(reset) pinMode(inputs[i],INPUT_PULLUP);
        bool down=digitalRead(inputs[i])==LOW;
        if(reset) buttons[i].reset(down);
        else {
            auto &button=buttons[i];
            action(button.expire(now),i);
            if(button.edge(down,now,bank.latch&(1<<i),playing))
                action(button.press(now,bank.binding(i,button.playingAtEdge),bank.doubles[i]),i);
        }
        if(!buttons[i].stable) {
            noInterrupts();
            if(roll.owner==i) roll.held=false;
            interrupts();
        }
    }
}
