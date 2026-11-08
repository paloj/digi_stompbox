#include "grooves.h"
#include "hit_gate.h"

constexpr bool rockAndCymbalReplacement() {
    GrooveSettings s;
    constexpr uint32_t expected[] = {5,4,6,4,5,4,6,4};
    for (uint32_t i = 0; i < 24; ++i) {
        s.cymbal = Cymbal::Hihat;
        if (grooveMask(s, i) != expected[i % 8]) return false;
        s.cymbal = Cymbal::Ride;
        if (grooveMask(s, i) != ((expected[i % 8] & 3) | 8)) return false;
    }
    return true;
}
constexpr bool allGroovesLoopWithValidMasks() {
    for (uint32_t g = 0; g < static_cast<uint32_t>(Groove::Count); ++g) {
        GrooveSettings s;
        s.groove = static_cast<Groove>(g);
        const auto def = grooveDefinition(s.groove);
        if (!def.steps || def.steps > 16) return false;
        for (uint32_t i = 0; i < def.steps; ++i) {
            const uint32_t mask = grooveMask(s, i);
            if (mask & ~7U) return false; // Only K/S/HH, with crash disabled.
            if (mask != grooveMask(s, i + def.steps)) return false;
            s.cymbal = Cymbal::Ride;
            if (grooveMask(s, i) & 4) return false;
            s.cymbal = Cymbal::Hihat;
        }
    }
    return true;
}
constexpr bool crashIntervalsAndSilentGridSteps() {
    GrooveSettings s;
    s.groove = Groove::Reggae;
    if (grooveMask(s, 1) != 0) return false; // Rest still consumes a pulse.
    for (uint8_t interval = 0; interval <= maxCrashInterval; ++interval) {
        s.crashEvery = interval;
        for (uint32_t i = 0; i < 192; ++i) {
            const bool expected = interval != 0 && (i + 1) % interval == 0;
            if (bool(grooveMask(s, i) & 16) != expected) return false;
        }
    }
    s.crashEvery = 2;
    return grooveMask(s, 1) == 16 && validCrashInterval(3) && validCrashInterval(64) && !validCrashInterval(65);
}
constexpr bool rejectedEdgesDoNotAdvanceGrooveOrCrash() {
    HitGate gate(15000);
    GrooveSettings s;
    s.crashEvery = 8;
    uint32_t phase = 0;
    for (uint32_t i = 0; i < 32; ++i) {
        const uint32_t now = i * 100000;
        if (!gate.allows(now)) return false;
        const uint32_t mask = grooveMask(s, phase++);
        gate.accepted(now);
        if (bool(mask & 16) != ((i + 1) % 8 == 0)) return false;
        if (gate.allows(now + 500)) return false;
    }
    return phase == 32;
}
static_assert(rockAndCymbalReplacement(), "Rock pattern and HH/Ride selection must preserve kick/snare");
static_assert(allGroovesLoopWithValidMasks(), "All ten grooves must loop and select only valid voices");
static_assert(crashIntervalsAndSilentGridSteps(), "Crash must land on every Nth accepted step, including rests");
static_assert(rejectedEdgesDoNotAdvanceGrooveOrCrash(), "Piezo chatter must not advance the groove or crash schedule");
