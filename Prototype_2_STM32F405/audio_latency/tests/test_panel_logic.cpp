#include "play_pattern.h"
#include "panel_input.h"

constexpr bool playPatterns() {
    constexpr uint32_t alternating[] = {1,2,1,2,1,2};
    constexpr uint32_t layered[] = {1,3,1,3,1,3};
    for (uint32_t i = 0; i < 6; ++i) {
        if (patternMask(PlayPattern::Kick, i) != 1 || patternMask(PlayPattern::Snare, i) != 2) return false;
        if (patternMask(PlayPattern::Alternating, i) != alternating[i]) return false;
        if (patternMask(PlayPattern::SnareEveryOtherKick, i) != layered[i]) return false;
        if (patternMask(PlayPattern::Together, i) != 3) return false;
    }
    // Phase zero after a selection starts kick; wrapping the hit counter is safe.
    return patternMask(PlayPattern::SnareEveryOtherKick, 0) == 1 &&
           patternMask(PlayPattern::Alternating, 0xFFFFFFFFU) == 2 &&
           patternMask(PlayPattern::Count, 0) == 0;
}

constexpr bool encoderBounceAndDirections() {
    EncoderDecoder e;
    if (e.update(1) || e.update(3)) return false; // Contact bounce cancels.
    if (e.update(1) || e.update(0) || e.update(2) || e.update(3) != 1) return false;
    if (e.update(2) || e.update(0) || e.update(1) || e.update(3) != -1) return false;
    if (e.update(0)) return false; // Invalid diagonal transition is not a detent.
    EncoderDecoder half(3, 2);
    return half.update(1) == 0 && half.update(0) == 1;
}

constexpr bool buttonsBounceHoldAndWrap() {
    ButtonFilter b;
    if (b.update(true, 0) || b.update(false, 5) || b.update(true, 10)) return false;
    if (b.update(true, 29) || !b.update(true, 30) || b.update(true, 500)) return false;
    if (b.update(false, 501) || b.update(false, 521) || b.update(true, 530)) return false;
    if (!b.update(true, 550)) return false;
    ButtonFilter wrapped;
    return !wrapped.update(true, 0xFFFFFFF0U) && wrapped.update(true, 4);
}

static_assert(playPatterns(), "Play modes must select the requested voices on each hit");
static_assert(encoderBounceAndDirections(), "Encoder must reject bounce/invalid transitions and count both directions");
static_assert(buttonsBounceHoldAndWrap(), "One button event per stable press, including timer wrap");
