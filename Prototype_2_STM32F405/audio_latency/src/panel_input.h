#pragma once
#include <stdint.h>

// Accumulate valid Gray-code transitions; contact bounce reversals cancel.
class EncoderDecoder {
public:
    constexpr explicit EncoderDecoder(uint8_t initial = 3, int edges = 4)
        : previous_(initial), edges_(edges), partial_(0) {}
    constexpr int update(uint8_t state) {
        constexpr int8_t transitions[] = {0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
        state &= 3;
        if ((previous_ ^ state) == 3) partial_ = 0; // Invalid skipped phase.
        else partial_ += transitions[(previous_ << 2) | state];
        previous_ = state;
        if (partial_ >= edges_) { partial_ = 0; return 1; }
        if (partial_ <= -edges_) { partial_ = 0; return -1; }
        return 0;
    }
private:
    uint8_t previous_;
    int edges_, partial_;
};

class ButtonFilter {
public:
    constexpr bool update(bool pressed, uint32_t now) {
        if (pressed != raw_) { raw_ = pressed; changed_ = now; }
        if (raw_ != stable_ && uint32_t(now - changed_) >= 20) {
            stable_ = raw_;
            return stable_; // One event per debounced press, no hold repeat.
        }
        return false;
    }
private:
    bool raw_ = false, stable_ = false;
    uint32_t changed_ = 0;
};
