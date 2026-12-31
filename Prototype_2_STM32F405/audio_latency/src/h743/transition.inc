// Only the foreground performs SD I/O and decoding. The DMA callback consumes
// a fully prepared transition at a musical grid point.
struct Transition {
    DeviceSettings settings;
    StagedKit kit;
    bool different=false;
    uint8_t when=Timing::Bar;
};
Transition transition;
void requestPreset(unsigned i) {
    if(i>=8) return;
    noInterrupts();
    pendingPreset=-1;
    bool running=!paused && playbackPattern==PlayPattern::Groove && grooveClock.running();
    unsigned when=bank.options[bank.selected].change;
    interrupts();
    if(!running) {loadPreset(i);return;}
    if(!SettingsCodec::decode(bank.presets[i],transition.settings)) return;
    unsigned id=bank.kit[i];
    transition.different=id!=currentKit || refreshKit;
    if(transition.different) {
        transition.kit={};
        for(int j=0;j<5;j++) {
            transition.kit.clips[j]=audioPcm[j];transition.kit.lengths[j]=audioLengths[j];
        }
        if(!storage.sd || !prepareKit(id,transition.kit)) {
            strcpy(kitStatus,"Stop to load kit");
            return;
        }
    }
    transition.when=when;
    noInterrupts();
    if(grooveClock.running() && !paused) {
        __DMB();
        pendingPreset=i;
    }
    interrupts();
}
void commitPreset() {
    unsigned i=pendingPreset;
    pendingPreset=-1;
    const auto &s=transition.settings;
    if(transition.different) {
        activateKit(transition.kit,storage);
        mixer=VoiceMixer(transition.kit.clips,transition.kit.lengths,8);
        currentKit=bank.kit[i];refreshKit=false;
    } else mixer.stop();
    bank.selected=i;
    playbackPattern=s.pattern;selectedGroove=s.groove.groove;
    selectedCymbal=s.groove.cymbal;crashEvery=s.groove.crashEvery;
    clockSettings=s.clock;volumeSettings=s.volumes;routingSettings=s.routing;
    mixer.setVolumes(volumeSettings,true);mixer.setRouting(routingSettings,true);
    patternPhase=0;liveRead=liveWrite;
    grooveClock.configure(clockSettings,barSteps(),barQuarters());
    if(playbackPattern==PlayPattern::Groove) grooveClock.foot(audioFrameClock);
    grid={};roll.cancel();fillVoice.stop();
    titlePending=true;
}
void strikeMask(uint32_t mask) {
    mixer.startMask(mask);
    for(unsigned i=5;i<8;i++) if((mask&(1u<<i)) && !mixer.has(i))
        fillVoice.strike(Timing::Note(Timing::High+i-5));
}
void musicalFrame() {
    bool groove=!paused && playbackPattern==PlayPattern::Groove;
    bool step=groove && grooveClock.tick(audioFrameClock);
    bool run=groove && grooveClock.running();
    if(!run) {
        pendingPreset=-1;
        if(!roll.freeRun) roll.cancel();
        grid={};
    }
    bool pulse=run && grid.advance(step,grooveClock.phase(),barSteps(),
                                   audioFrameClock,grooveClock.stepPeriod());
    auto note=roll.advance(fillClock,pulse,grid.pulse);
    if(pendingPreset>=0 && (transition.when==Timing::Now ||
        (pulse && Timing::boundary(transition.when,grid.pulse,barQuarters())))) {
        commitPreset();
        groove=playbackPattern==PlayPattern::Groove;
        step=groove && grooveClock.tick(audioFrameClock);
        if(step) grid.advance(true,grooveClock.phase(),barSteps(),
                             audioFrameClock,grooveClock.stepPeriod());
        if(note!=Timing::Crash) note=Timing::Silent;
    }
    if(groove) {
        if(step && (!roll.active || roll.option.overlay))
            strikeMask(currentHitMask(grooveClock.phase()-1));
        if(grooveClock.takeCountHit()) mixer.startCount();
        if(grooveClock.takeStopCrash()) mixer.start(4);
        patternPhase=grooveClock.phase();
    }
    if(roll.mask) strikeMask(roll.mask);
    if(note==Timing::Snare) mixer.start(1);
    else if(note==Timing::Crash) mixer.start(4);
    else if(note==Timing::Custom) fillVoice.strike(note);
    else if(note!=Timing::Silent) strikeMask(1u<<(5+note-Timing::High));
    if(!roll.active && !setupMode) fillVoice.stopCustom();
}
