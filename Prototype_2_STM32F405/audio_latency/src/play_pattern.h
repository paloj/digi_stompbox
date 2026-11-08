#pragma once
#include <stdint.h>

enum class PlayPattern : uint8_t { Kick, Snare, Alternating, SnareEveryOtherKick, Together, Groove, Count };

// Masks are one audio event: both bits start on the very same I2S frame.
constexpr uint32_t patternMask(PlayPattern pattern, uint32_t hit) {
    switch (pattern) {
        case PlayPattern::Kick: return 1;
        case PlayPattern::Snare: return 2;
        case PlayPattern::Alternating: return (hit & 1) ? 2 : 1;
        case PlayPattern::SnareEveryOtherKick: return (hit & 1) ? 3 : 1;
        case PlayPattern::Together: return 3;
        default: return 0;
    }
}
constexpr const char *patternName(PlayPattern pattern) {
    switch (pattern) {
        case PlayPattern::Kick: return "Kick";
        case PlayPattern::Snare: return "Snare";
        case PlayPattern::Alternating: return "Kick / Snare";
        case PlayPattern::SnareEveryOtherKick: return "Kick+Snare /2";
        case PlayPattern::Together: return "Kick+Snare";
        case PlayPattern::Groove: return "Groove";
        default: return "Unknown";
    }
}
constexpr const char *voiceMaskName(uint32_t mask) {
    constexpr const char *names[] = {
        "none", "kick1.wav", "snare1.wav", "kick+snare", "hihat1.wav", "K+HH", "S+HH", "K+S+HH",
        "ride1.wav", "K+R", "S+R", "K+S+R", "HH+R", "K+HH+R", "S+HH+R", "K+S+HH+R",
        "crash1.wav", "K+CR", "S+CR", "K+S+CR", "HH+CR", "K+HH+CR", "S+HH+CR", "K+S+HH+CR",
        "R+CR", "K+R+CR", "S+R+CR", "K+S+R+CR", "HH+R+CR", "K+HH+R+CR", "S+HH+R+CR", "K+S+HH+R+CR"};
    return mask < 32 ? names[mask] : "invalid";
}
