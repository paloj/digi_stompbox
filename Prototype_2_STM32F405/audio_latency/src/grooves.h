#pragma once
#include <stdint.h>

enum class Groove : uint8_t { Rock, Pop, Disco, HalfTime, Punk, Funk, Reggae, Shuffle, Ballad68, Waltz34,
#ifdef MAINBOARD_H743
    TomDrive, Custom,
#endif
    Count };
enum class Cymbal : uint8_t { Hihat, Ride };
struct GrooveSettings {
    Groove groove = Groove::Rock;
    Cymbal cymbal = Cymbal::Hihat;
    uint8_t crashEvery = 0;
};
struct GrooveDefinition {
    const char *name;
    const char *grid;
    uint8_t steps;
    uint16_t kick, snare, cymbal;
};

// Original simplified teaching-style patterns, not a popularity ranking or
// transcriptions of songs. Bit 0 is the first externally clocked grid step.
constexpr GrooveDefinition grooveDefinition(Groove groove) {
    switch (groove) {
        case Groove::Rock: return {"Rock", "4/4 1/8", 8, 0x11, 0x44, 0xFF};
        case Groove::Pop: return {"Pop", "4/4 1/8", 8, 0x19, 0x44, 0xFF};
        case Groove::Disco: return {"Disco", "4/4 1/8", 8, 0x55, 0x44, 0xAA};
        case Groove::HalfTime: return {"Half time", "4/4 1/8", 8, 0x49, 0x10, 0xFF};
        case Groove::Punk: return {"Punk", "4/4 1/8", 8, 0x33, 0x44, 0xFF};
        case Groove::Funk: return {"Funk", "4/4 1/16", 16, 0x0449, 0x1010, 0x5555};
        case Groove::Reggae: return {"Reggae", "4/4 1/8", 8, 0x10, 0x10, 0x55};
        case Groove::Shuffle: return {"Shuffle", "4/4 triplet", 12, 0x041, 0x208, 0xB6D};
        case Groove::Ballad68: return {"6/8 Ballad", "6/8 1/8", 6, 0x01, 0x08, 0x3F};
        case Groove::Waltz34: return {"3/4 Waltz", "3/4 1/8", 6, 0x01, 0x14, 0x3F};
#ifdef MAINBOARD_H743
        case Groove::Custom: return {"Custom","Editor",16,0,0,0};
        case Groove::TomDrive: return {"Tom drive", "4/4 1/16", 16, 0x0141, 0x1010, 0x0505};
#endif
        default: return {"Rock", "4/4 1/8", 8, 0x11, 0x44, 0xFF};
    }
}
constexpr uint8_t maxCrashInterval = 64;
constexpr bool validCrashInterval(uint8_t interval) {
    return interval <= maxCrashInterval; // 0=off, every integer 1..64 is selectable.
}
constexpr uint32_t grooveMask(const GrooveSettings &settings, uint32_t hit) {
    const auto def = grooveDefinition(settings.groove);
    const uint32_t bit = 1UL << (hit % def.steps);
    uint32_t mask = (def.kick & bit ? 1U : 0U) | (def.snare & bit ? 2U : 0U);
    if (def.cymbal & bit) mask |= settings.cymbal == Cymbal::Hihat ? 4U : 8U;
    // Crash on the Nth, 2Nth... accepted pulse, including grid rests.
    if (settings.crashEvery && (hit % settings.crashEvery) == settings.crashEvery - 1U) mask |= 16;
#ifdef MAINBOARD_H743
    if(settings.groove==Groove::TomDrive) {
        if(bit&0x0400) mask|=32;
        if(bit&0x2000) mask|=64;
        if(bit&0x8080) mask|=128;
    }
#endif
    return mask;
}
