#pragma once
#include <stdint.h>

// Leading-edge refractory gate: first hit passes immediately. Rejected edges
// never extend the window. Commit only after the audio queue accepts the hit.
class HitGate {
public:
    constexpr explicit HitGate(uint32_t minimumUs) : minimumUs_(minimumUs) {}
    constexpr bool allows(uint32_t now) const {
        return !haveHit_ || uint32_t(now - lastHit_) >= minimumUs_;
    }
    constexpr void accepted(uint32_t now) { lastHit_ = now; haveHit_ = true; }
    constexpr void reset() { haveHit_ = false; lastHit_ = 0; }
private:
    const uint32_t minimumUs_;
    uint32_t lastHit_ = 0;
    bool haveHit_ = false;
};
