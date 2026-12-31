// Shared by the F405 and H743 players inside their private namespaces.
void applyPlayPattern(PlayPattern selected) {
    if (selected >= PlayPattern::Count) return;
    noInterrupts();
    modeChanging = true;
    playbackPattern = selected;
    interrupts();
    selectMode(selected == PlayPattern::Groove || liveMode); // Groove playback is externally clocked LIVE only.
}
void applyGrooveAction(const PanelAction &action) {
    noInterrupts();
    modeChanging = true;
    if (action.type == PanelActionType::ApplyGroove && action.groove.groove < Groove::Count) {
        selectedGroove = action.groove.groove;
        playbackPattern = PlayPattern::Groove;
    }
    if (action.type == PanelActionType::ApplyCymbal) selectedCymbal = action.groove.cymbal;
    if (action.type == PanelActionType::ApplyCrash && validCrashInterval(action.groove.crashEvery))
        crashEvery = action.groove.crashEvery;
    interrupts();
    selectMode(playbackPattern == PlayPattern::Groove || liveMode);
}
void applyClockAction(const PanelAction &action) {
    if (action.type == PanelActionType::HomeTempoReset) {
        noInterrupts();
        const bool toggled = grooveClock.toggleNextCount();
        const bool enabled = grooveClock.nextCountEnabled();
        if (toggled) {
            liveRead = liveWrite = 0;
            hitGate.reset();
            mixer.stop();
            activeVoices = patternPhase = 0;
        }
        interrupts();
        if (toggled) {
            Serial.print("NEXT START COUNT-IN "); Serial.println(enabled ? "ON" : "OFF");
            return;
        }
    }
    if (action.type == PanelActionType::ResetTempo || action.type == PanelActionType::HomeTempoReset) {
        selectMode(liveMode);
        noInterrupts();
        grooveClock.resetTempo();
        liveRead = liveWrite = 0;
        hitGate.reset();
        interrupts();
        Serial.println("TEMPO RESET: count physical taps; final two taps set tempo, then bar one");
        return;
    }
    if (action.type == PanelActionType::FinishTap) {
        noInterrupts();
        clockSettings.bpm = grooveClock.bpm();
        grooveClock.finishTap();
        liveRead = liveWrite = 0;
        hitGate.reset();
        interrupts();
        Serial.print("TAP TEMPO saved BPM="); Serial.println(clockSettings.bpm);
        return;
    }
    if (action.type == PanelActionType::ApplyFootMode && action.clock.mode < FootMode::Count)
        clockSettings.mode = action.clock.mode;
    if (action.type == PanelActionType::ApplyFootRate && action.clock.rate < FootRate::Count)
        clockSettings.rate = action.clock.rate;
    if (action.type == PanelActionType::ApplyBpm && action.clock.bpm >= 20 && action.clock.bpm <= 300)
        clockSettings.bpm = action.clock.bpm;
    if (action.type == PanelActionType::ApplyStopCrash) clockSettings.crashOnStop = action.clock.crashOnStop;
    if (action.type == PanelActionType::ApplyStopDelay && action.clock.stopDelaySeconds >= 1 && action.clock.stopDelaySeconds <= 10)
        clockSettings.stopDelaySeconds = action.clock.stopDelaySeconds;
    if (action.type == PanelActionType::ApplyStartCounter) clockSettings.startCounter = action.clock.startCounter;
    if (action.type == PanelActionType::ApplyCountBeats && action.clock.countBeats >= 1 && action.clock.countBeats <= 16)
        clockSettings.countBeats = action.clock.countBeats;
    applyPlayPattern(PlayPattern::Groove);
    if (action.type == PanelActionType::BeginTap) {
        noInterrupts();
        grooveClock.beginTap();
        interrupts();
        Serial.println("TAP TEMPO: tap quarter notes on piezo (or t); confirm on panel / T to finish");
    }
}

void servicePanel() {
    // Do not start a display transfer while an onset measurement waits.
    // Encoder edge capture remains interrupt driven, including during I2C.
    if (!waiting) {
        noInterrupts();
        clockSettings.bpm = grooveClock.bpm();
        const bool clockRunning = grooveClock.running(), clockArmed = grooveClock.stopArmed(audioFrameClock);
        const bool clockLearning = grooveClock.learning();
        const bool awaitingTempo = grooveClock.awaitingTempo();
        const bool counting = grooveClock.counting();
        const uint8_t countPosition = grooveClock.countPosition();
        const bool nextCountEnabled = grooveClock.nextCountEnabled();
        const uint32_t tapIntervals = grooveClock.intervals();
        const bool beatOn = liveMode && playbackPattern == PlayPattern::Groove && grooveClock.beatOn(audioFrameClock);
        const uint32_t phase = patternPhase;
        interrupts();
        const PanelStatus status{playbackPattern, liveMode, ready, activeVoices,
                                 liveMode ? liveAccepted : successes, liveOverflow,
                                 currentHitMask(patternPhase), lastLatencyUs, currentGrooveSettings(), phase,
                                 clockSettings, clockRunning, clockArmed, clockLearning, tapIntervals, beatOn, awaitingTempo, counting, countPosition, nextCountEnabled,
                                 volumeSettings, settingsPending, settingsError, routingSettings};
        const PanelAction action = panelPoll(status, true);
        if (action.type == PanelActionType::ApplyVolume && action.volumeChannel < 7 && action.volumePercent <= 100) {
            volumeSettings.percent[action.volumeChannel] = action.volumePercent;
            noInterrupts();
            mixer.setVolumes(volumeSettings);
            interrupts();
        }
        if (action.type == PanelActionType::ApplyPan && action.volumeChannel < 6 && action.pan >= -100 && action.pan <= 100) {
            routingSettings.pan[action.volumeChannel] = action.pan;
            noInterrupts();
            mixer.setRouting(routingSettings);
            interrupts();
        }
        if (action.type == PanelActionType::ApplyOutputMode && action.outputMode < OutputMode::Count) {
            routingSettings.mode = action.outputMode;
            noInterrupts();
            mixer.setRouting(routingSettings);
            interrupts();
        }
        if (action.type == PanelActionType::SaveSettings) {
            selectMode(liveMode);
            serviceSettings(true);
        }
        if (action.type == PanelActionType::ApplyPattern) applyPlayPattern(action.pattern);
        if (action.type == PanelActionType::ToggleRunMode) selectMode(!liveMode);
        if (action.type == PanelActionType::ApplyGroove || action.type == PanelActionType::ApplyCymbal ||
            action.type == PanelActionType::ApplyCrash) applyGrooveAction(action);
        if (action.type == PanelActionType::ApplyFootMode || action.type == PanelActionType::ApplyFootRate ||
            action.type == PanelActionType::ApplyBpm || action.type == PanelActionType::BeginTap ||
            action.type == PanelActionType::FinishTap || action.type == PanelActionType::ApplyStopCrash ||
            action.type == PanelActionType::ResetTempo || action.type == PanelActionType::ApplyStopDelay ||
            action.type == PanelActionType::ApplyStartCounter || action.type == PanelActionType::ApplyCountBeats || action.type == PanelActionType::HomeTempoReset) applyClockAction(action);
    }
}
