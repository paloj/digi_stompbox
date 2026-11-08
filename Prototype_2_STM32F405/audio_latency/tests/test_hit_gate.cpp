#include "hit_gate.h"
#include "play_pattern.h"

constexpr bool leadingEdgeAndNoExtension() {
    HitGate gate(15000);
    if (!gate.allows(0)) return false; // First hit is not delayed after boot.
    gate.accepted(0);
    if (gate.allows(1) || gate.allows(14999)) return false;
    // Repeated eligibility checks must not postpone the next real hit.
    if (!gate.allows(15000)) return false;
    gate.accepted(15000);
    if (gate.allows(29999) || !gate.allows(30000)) return false;
    gate.reset();
    return gate.allows(15001);
}

constexpr bool timerWrapAndDisabledGate() {
    HitGate gate(15000);
    gate.accepted(0xFFFFF000U);
    if (gate.allows(0x00000000U)) return false; // Only 4096 us elapsed.
    if (!gate.allows(0x00002A98U)) return false; // Exactly 15000 us elapsed.
    HitGate disabled(0);
    disabled.accepted(123);
    return disabled.allows(123);
}

constexpr bool hundredHitsWithExtraEdges(PlayPattern pattern) {
    HitGate gate(15000);
    uint32_t phase = 0, rejected = 0;
    for (uint32_t hit = 0; hit < 100; ++hit) {
        const uint32_t now = hit * 100000;
        if (!gate.allows(now)) return false;
        const uint32_t mask = patternMask(pattern, phase++);
        const uint32_t expected = pattern == PlayPattern::Alternating ?
            ((hit % 2 == 0) ? 1 : 2) : ((hit % 2 == 0) ? 1 : 3);
        if (mask != expected) return false;
        gate.accepted(now);
        if (hit == 39 || hit == 79) {
            if (gate.allows(now + 400)) return false;
            ++rejected; // No accepted event: do not advance the phase.
        }
    }
    return phase == 100 && rejected == 2;
}

static_assert(leadingEdgeAndNoExtension(), "Do not delay first hits or extend holdoff on rejected edges");
static_assert(timerWrapAndDisabledGate(), "Guard must handle timestamp wrap and zero interval");
static_assert(hundredHitsWithExtraEdges(PlayPattern::Alternating), "Extra edges must not shift kick/snare parity");
static_assert(hundredHitsWithExtraEdges(PlayPattern::SnareEveryOtherKick), "Extra edges must not shift layered pattern parity");
