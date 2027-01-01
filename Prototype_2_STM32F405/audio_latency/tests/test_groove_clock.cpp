#include "groove_clock.h"

constexpr bool manualAndLoop() {
    GrooveClock c;
    c.configure({}, 8, 4);
    if (c.tick(0)) return false;
    c.foot(0);
    if (!c.tick(0) || c.phase() != 1 || c.tick(12000)) return false;
    c.foot(12000);
    if (!c.tick(12000) || c.phase() != 2) return false;
    c.configure({FootMode::Loop, FootRate::Quarter, 120}, 8, 4);
    c.foot(0);
    if (!c.tick(0) || !c.running() || c.phase() != 1) return false;
    c.foot(2000); // Ringing must not stop the transport.
    if (!c.running() || c.tick(11999) || !c.tick(12000)) return false;
    c.foot(24000);
    if (c.running() || c.phase() != 0 || c.tick(36000)) return false;
    c.foot(48000);
    return c.tick(48000) && c.phase() == 1;
}
constexpr bool followSubdivisionsAndTimeout() {
    GrooveClock c;
    c.configure({FootMode::Follow, FootRate::Quarter, 120}, 8, 4);
    c.foot(0);
    if (!c.tick(0) || !c.tick(12000)) return false;
    c.foot(24000);
    if (!c.tick(24000) || c.bpm() != 120 || !c.tick(36000)) return false;
    if (!c.tick(48000)) return false;
    if (!c.tick(60000) || !c.tick(72000)) return false;
    if (c.tick(84000) || c.running() || c.phase() != 0) return false;
    c.foot(96000);
    return c.tick(96000) && c.phase() == 1;
}
constexpr bool continueStopAndRestart() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 120}, 8, 4);
    c.foot(0);
    for (uint32_t t = 0; t <= 108000; t += 12000) {
        if (t == 24000) c.foot(t);
        if (!c.tick(t)) return false;
    }
    if (!c.running() || c.stopArmed(215999) || !c.stopArmed(216000)) return false;
    c.foot(216000);
    if (c.running() || c.tick(216000) || c.phase() != 0) return false;
    c.foot(217000); // Do not restart on stop-switch ringing.
    if (c.running()) return false;
    c.foot(240000);
    return c.tick(240000) && c.phase() == 1;
}
constexpr bool ratesAndMeters() {
    for (uint32_t r = 0; r < 4; ++r) {
        GrooveClock c;
        c.configure({FootMode::Continue, static_cast<FootRate>(r), 120}, 8, 4);
        const uint32_t gap = c.footPeriod();
        c.foot(0);
        if (!c.tick(0)) return false;
        for (uint32_t t = 12000; t < gap; t += 12000) if (!c.tick(t)) return false;
        c.foot(gap);
        if (c.bpm() != 120) return false;
    }
    GrooveClock c;
    c.configure({FootMode::Loop, FootRate::Quarter, 120}, 12, 4);
    if (c.stepPeriod() != 8000) return false; // Shuffle triplets
    c.configure({FootMode::Loop, FootRate::Quarter, 120}, 6, 3);
    if (c.stepPeriod() != 12000) return false; // 6/8 and 3/4
    c.configure({FootMode::Continue, FootRate::Whole, 20}, 8, 4);
    return c.stopArmPeriod() == 1440000; // Slow foot rate must not stop a legitimate next beat.
}
constexpr bool tapTempoAndOutliers() {
    GrooveClock c;
    c.configure({FootMode::Loop, FootRate::Whole, 120}, 8, 4);
    c.beginTap();
    for (uint32_t i = 0; i < 5; ++i) {
        c.foot(i * 32000); // Quarter-note taps = 90 BPM, independent of foot rate.
        if (c.tick(i * 32000)) return false;
    }
    if (!c.learning() || c.running() || c.bpm() != 90 || c.intervals() != 4) return false;
    c.foot(128000 + 96000); // One long accidental gap, median rejects it.
    if (c.bpm() != 90) return false;
    c.finishTap();
    c.foot(250000);
    return !c.learning() && c.running() && c.tick(250000) && c.phase() == 1;
}
constexpr bool wrapAndTempoLearning() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 120}, 8, 4);
    const uint32_t start = 0xFFFFF000U;
    c.foot(start);
    if (!c.tick(start) || !c.tick(start + 12000)) return false;
    c.foot(start + 24000);
    if (!c.tick(start + 24000) || c.bpm() != 120) return false;
    c.foot(start + 56000); // Learn a slower foot tempo, no phase reset.
    return c.bpm() < 120 && c.bpm() > 90 && c.phase() == 3;
}
static_assert(manualAndLoop(), "Manual steps and loop start/stop must restart at step one");
static_assert(followSubdivisionsAndTimeout(), "Follow must fill subdivisions and stop after missing foot pulses");
static_assert(continueStopAndRestart(), "Continue must coast, arm stop after two seconds and restart at step one");
static_assert(ratesAndMeters(), "All foot rates and groove meters must retain quarter-note BPM");
static_assert(tapTempoAndOutliers(), "Tap tempo must be silent, quarter based and filter isolated outliers");
static_assert(wrapAndTempoLearning(), "Audio clock wrap and tempo changes must preserve phase");

constexpr bool tempoChange(FootMode mode, FootRate rate, uint16_t from, uint16_t to) {
    GrooveClock c;
    c.configure({mode, rate, from}, 8, 4);
    uint32_t now = 0;
    c.foot(now);
    c.tick(now);
    // Establish the old tempo, then change the actual foot pulses. Advance
    // audio throughout each gap, so Follow's real dropout path is exercised.
    for (uint32_t beat = 0; beat < 6; ++beat) {
        const uint32_t gap = (2880000U / (beat < 4 ? from : to)) * 4 / footDenominator(rate);
        const uint32_t end = now + gap;
        for (uint32_t t = now + 96; t < end; t += 96) {
            c.tick(t);
            if (!c.running()) return false;
        }
        const uint32_t phase = c.phase();
        c.foot(end);
        if (!c.running() || c.phase() != phase) return false; // No restart or phase reset.
        c.tick(end);
        now = end;
    }
    return c.bpm() >= to - 1 && c.bpm() <= to + 1;
}
constexpr bool allRatesChangeBothWays() {
    for (uint32_t mode = 1; mode <= 2; ++mode)
        for (uint32_t rate = 0; rate < 4; ++rate) {
            if (!tempoChange(static_cast<FootMode>(mode), static_cast<FootRate>(rate), 200, 120)) return false;
            if (!tempoChange(static_cast<FootMode>(mode), static_cast<FootRate>(rate), 120, 200)) return false;
        }
    return true;
}
constexpr bool isolatedMissedAndExtraTap() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 120}, 8, 4);
    for (uint32_t i = 0; i < 5; ++i) c.foot(i * 24000);
    c.foot(144000); // One missed pulse: do not halve tempo.
    if (c.bpm() != 120) return false;
    c.foot(168000);
    c.foot(180000); // One extra pulse: do not double tempo.
    if (c.bpm() != 120) return false;
    c.foot(204000);
    return c.bpm() == 120;
}
static_assert(allRatesChangeBothWays(), "200/120 BPM changes must settle in two intervals in both follow modes at all foot rates");
static_assert(isolatedMissedAndExtraTap(), "A single missed or extra pulse must not trigger fast tempo acquisition");

constexpr bool stopCrashOnce(FootMode mode, bool enabled) {
    GrooveClock c;
    c.configure({mode, FootRate::Quarter, 120, enabled, 2}, 8, 4);
    c.foot(0);
    if (!c.tick(0) || c.takeStopCrash()) return false;
    if (mode == FootMode::Follow) c.tick(60000);
    else c.foot(mode == FootMode::Continue ? 96000 : 24000);
    if (c.running() || c.takeStopCrash() != enabled || c.takeStopCrash()) return false;
    c.tick(100000);
    if (c.takeStopCrash()) return false;
    c.foot(120000);
    return c.tick(120000) && c.phase() == 1 && !c.takeStopCrash();
}
constexpr bool stopCrashModesAndConfig() {
    for (uint32_t mode = 1; mode <= 3; ++mode)
        for (uint32_t enabled = 0; enabled < 2; ++enabled)
            if (!stopCrashOnce(static_cast<FootMode>(mode), enabled != 0)) return false;
    GrooveClock c;
    c.configure({FootMode::Loop, FootRate::Quarter, 120, true}, 8, 4);
    c.foot(0);
    c.tick(0);
    c.beginTap(); // Setup operations are not musical stops.
    if (c.takeStopCrash()) return false;
    c.finishTap();
    return !c.takeStopCrash();
}
constexpr bool visualBeatFollowsQuarterNotes() {
    constexpr uint8_t divisions[] = {8, 12, 16};
    for (uint8_t steps : divisions) {
        GrooveClock c;
        c.configure({FootMode::Loop, FootRate::Whole, 120}, steps, 4);
        if (c.beatOn(0)) return false;
        c.foot(0);
        for (uint32_t t = 0; t < 48000; t += 16) {
            c.tick(t);
            if (c.beatOn(t) != (t % 24000 < 12000)) return false;
        }
        c.foot(48000);
        if (c.beatOn(48000)) return false;
    }
    GrooveClock c;
    c.configure({}, 8, 4);
    c.foot(0);
    c.tick(0);
    if (!c.beatOn(0) || c.beatOn(12000)) return false;
    c.beginTap();
    c.foot(24000);
    return c.beatOn(24000) && !c.beatOn(36000);
}
static_assert(stopCrashModesAndConfig(), "Stop crash must fire exactly once only when enabled on musical stops");
static_assert(visualBeatFollowsQuarterNotes(), "Visual beat must follow quarter notes across groove subdivisions, manual and tap modes");

constexpr bool resetLearnsFreshTempo(FootMode mode, FootRate rate) {
    GrooveClock c;
    c.configure({mode, rate, 200, true, 2}, 8, 4);
    c.foot(0);
    c.tick(0);
    c.resetTempo();
    if (c.running() || c.phase() || !c.awaitingTempo() || c.takeStopCrash()) return false;
    if (c.tick(2400000)) return false; // A long song break cannot restart the old tempo.
    c.foot(2400000);
    if (c.running() || c.tick(2400000) || !c.awaitingTempo()) return false;
    const uint32_t gap = 24000 * 4 / footDenominator(rate); // Fresh 120 BPM.
    if (c.tick(2400000 + gap - 1)) return false;
    c.foot(2400000 + gap);
    if (c.awaitingTempo() || !c.running() || c.bpm() != 120 || c.intervals() != 1) return false;
    return c.tick(2400000 + gap) && c.phase() == 1 && !c.takeStopCrash();
}
constexpr bool resetsAndStopDelays() {
    for (uint32_t mode = 1; mode <= 3; ++mode)
        for (uint32_t rate = 0; rate < 4; ++rate)
            if (!resetLearnsFreshTempo(static_cast<FootMode>(mode), static_cast<FootRate>(rate))) return false;
    for (uint8_t delay = 1; delay <= 10; ++delay) {
        GrooveClock c;
        c.configure({FootMode::Continue, FootRate::Quarter, 200, false, delay}, 8, 4);
        c.foot(0);
        c.tick(0);
        if (c.stopArmPeriod() != delay * 48000U || c.stopArmed(delay * 48000U - 1) || !c.stopArmed(delay * 48000U)) return false;
    }
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Whole, 20, false, 1}, 8, 4);
    if (c.stopArmPeriod() != 1440000) return false; // Slow foot protection still applies.
    c.configure({}, 8, 4);
    c.resetTempo();
    if (c.awaitingTempo()) return false; // Manual stepping needs no tempo acquisition.
    c.foot(0);
    return c.tick(0) && c.phase() == 1;
}
constexpr bool resetRejectsBadInterval() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 200}, 8, 4);
    c.resetTempo();
    c.foot(0);
    c.foot(5000); // Outside 20..300 BPM: remain silent, use a fresh anchor.
    if (!c.awaitingTempo() || c.running() || c.tick(5000)) return false;
    c.foot(29000);
    return !c.awaitingTempo() && c.bpm() == 120 && c.tick(29000);
}
static_assert(resetsAndStopDelays(), "Tempo reset must wait silently for a fresh interval at every foot rate; stop delay must support 1..10 seconds");
static_assert(resetRejectsBadInterval(), "Invalid reset-learning intervals must never start playback at stale BPM");

constexpr bool countedStart(FootMode mode, FootRate rate, uint8_t beats) {
    GrooveClock c;
    c.configure({mode, rate, 200, true, 1, true, beats}, 8, 4);
    c.resetTempo();
    uint32_t now = 100000;
    for (uint8_t tap = 1; tap <= beats; ++tap) {
        if (tap > 1) {
            // Earlier taps seek a faster tempo; only the final pair gives 90 BPM.
            const uint32_t gap = (tap == beats ? 32000U : 14400U) * 4 / footDenominator(rate);
            if (c.tick(now + gap - 1) || c.takeCountHit()) return false;
            now += gap;
        }
        c.foot(now);
        if (!c.takeCountHit() || c.takeCountHit() || c.countPosition() != tap || c.phase()) return false;
        if (tap < beats || beats == 1) {
            if (!c.awaitingTempo() || c.running() || c.tick(now) || c.intervals()) return false;
        }
    }
    if (beats == 1) {
        // One audible count still requires a second (silent) tempo tap.
        now += 32000 * 4 / footDenominator(rate);
        c.foot(now);
        return c.bpm() == 90 && c.tick(now) && c.phase() == 1 && !c.takeCountHit() && !c.counting();
    }
    if (c.awaitingTempo() || !c.counting() || c.bpm() != 90 || c.intervals() != 1 || c.tick(now)) return false;
    c.foot(now + 4000); // No transport toggle in the wait for bar one.
    if (c.tick(now + 31999) || c.takeCountHit() || c.stopArmed(now + 31999)) return false;
    if (!c.tick(now + 32000) || c.takeCountHit() || c.phase() != 1 || c.counting() || c.takeStopCrash()) return false;
    return c.running() && !c.stopArmed(now + 32000);
}
constexpr bool countInSettingsAndCancellation() {
    for (uint32_t mode = 1; mode <= 3; ++mode)
        for (uint32_t rate = 0; rate < 4; ++rate)
            for (uint8_t beats = 1; beats <= 16; ++beats)
                if (!countedStart(static_cast<FootMode>(mode), static_cast<FootRate>(rate), beats)) return false;
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 120, false, 2, true, 4}, 8, 4);
    c.foot(0); // A normal start must not use the reset-only count-in.
    if (!c.tick(0) || c.counting() || c.takeCountHit()) return false;
    c.resetTempo();
    c.foot(48000);
    c.takeCountHit();
    c.foot(72000);
    c.tick(72000);
    c.takeCountHit();
    c.resetTempo(); // Cancel the active count without ghost notes/crash.
    if (c.counting() || c.tick(96000) || c.takeCountHit() || c.takeStopCrash()) return false;
    c.foot(120000);
    return c.takeCountHit() && !c.running() && c.awaitingTempo();
}
static_assert(countInSettingsAndCancellation(), "Physical count-in must sound on every tap, learn only the final interval and start bar one after the final count");

constexpr bool badFinalCountInterval() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 200, false, 2, true, 4}, 8, 4);
    c.resetTempo();
    for (uint32_t t = 0; t <= 28800; t += 14400) {
        c.foot(t);
        if (!c.takeCountHit() || c.tick(t)) return false;
    }
    c.foot(33800); // Fourth tap gives an invalid >300 BPM interval.
    if (!c.takeCountHit() || !c.awaitingTempo() || c.running() || c.tick(33800)) return false;
    c.foot(65800); // Retry uses just this new 90 BPM interval, no prior averaging.
    return c.takeCountHit() && c.bpm() == 90 && c.counting() && !c.tick(65800) && c.tick(97800);
}
static_assert(badFinalCountInterval(), "Invalid final interval must keep learning until a valid final pair arrives");

constexpr bool backCountToggleIsOneShot() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 120, true, 2, false, 2}, 8, 4);
    if (c.toggleNextCount()) return false; // First BACK must be a reset.
    c.resetTempo();
    if (c.nextCountEnabled() || !c.toggleNextCount() || !c.nextCountEnabled()) return false;
    c.foot(0);
    if (!c.takeCountHit()) return false;
    c.foot(24000);
    if (!c.takeCountHit() || !c.counting() || c.tick(24000)) return false;
    // BACK can also cancel the wait after the final count and switch off.
    if (!c.toggleNextCount() || c.nextCountEnabled() || c.countPosition() || c.running() || !c.awaitingTempo()) return false;
    if (c.takeCountHit() || c.takeStopCrash() || c.tick(48000)) return false;
    c.foot(72000);
    if (c.takeCountHit() || c.tick(72000)) return false;
    c.foot(96000);
    if (!c.tick(96000) || c.phase() != 1 || c.toggleNextCount()) return false;
    c.resetTempo();
    return !c.nextCountEnabled(); // Menu default was never changed.
}
constexpr bool backToggleRestartsPartialCountAndRestoresDefault() {
    GrooveClock c;
    c.configure({FootMode::Continue, FootRate::Quarter, 120, false, 2, true, 4}, 8, 4);
    c.resetTempo();
    c.foot(0);
    c.takeCountHit();
    if (c.countPosition() != 1 || !c.toggleNextCount() || c.nextCountEnabled()) return false;
    if (!c.toggleNextCount() || !c.nextCountEnabled() || c.countPosition() || c.intervals()) return false;
    for (uint32_t i = 0; i < 4; ++i) {
        c.foot(24000 + i * 24000);
        if (!c.takeCountHit() || c.countPosition() != i + 1) return false;
    }
    if (!c.tick(120000) || c.phase() != 1 || c.toggleNextCount()) return false;
    c.resetTempo();
    if (!c.nextCountEnabled() || !c.toggleNextCount() || c.nextCountEnabled()) return false;
    c.foot(144000);
    c.foot(168000);
    if (!c.tick(168000) || !c.nextCountEnabled()) return false; // Override consumed, display returns to default.
    c.resetTempo();
    return c.nextCountEnabled();
}
static_assert(backCountToggleIsOneShot(), "Repeated reset BACK must toggle only the next count-in without changing the menu default");
static_assert(backToggleRestartsPartialCountAndRestoresDefault(), "Count toggle must clear partial progress and restore the configured default after the start");

constexpr bool editInFlight() {
    GrooveClock c;
    ClockSettings s{FootMode::Continue,FootRate::Quarter,120,true,4,true,4};
    c.configure(s,8,4);
    c.foot(0);
    if(!c.tick(0)||!c.tick(12000))return false;
    c.edit(s,16,4,15000,false);
    if(!c.running()||c.phase()!=3||c.tick(17999)||!c.tick(18000))return false;
    s.bpm=60;
    c.edit(s,16,4,21000,true);
    if(c.phase()!=4||c.tick(26999)||!c.tick(27000))return false;
    c.edit(s,8,4,27000,false);
    if(c.phase()!=3||c.tick(50999)||!c.tick(51000))return false;
    c.resetTempo();
    for(unsigned t=0;t<64000;t+=16000){c.foot(t);if(!c.takeCountHit())return false;}
    c.edit(s,8,4,50000,false);
    if(!c.counting()||c.tick(63999)||!c.tick(64000)||c.bpm()!=180)return false;
    s.crashOnStop=false;
    c.edit(s,8,4,65000,false);
    if(c.bpm()!=180||c.tick(71999)||!c.tick(72000))return false;
    c.foot(256000);
    return !c.running()&&!c.takeStopCrash();
}
static_assert(editInFlight(), "Edits must preserve count, learned tempo and fractional bar phase");
