#pragma once
#include <stdint.h>
enum class VolumeChannel : uint8_t { Kick, Snare, Hihat, Ride, Crash, CountIn, Master, Count };
struct VolumeSettings { uint8_t percent[7] = {100,100,100,100,100,100,100}; };
enum class OutputMode : uint8_t { Mono, Stereo, Count };
struct RoutingSettings {
    OutputMode mode = OutputMode::Mono;
    int8_t pan[6] = {}; // -100=left, 0=center, +100=right; count-in has its own pan.
};
struct StereoFrame { int16_t left, right; };
constexpr const char *volumeName(uint32_t channel) {
    return channel == 0 ? "Kick" : channel == 1 ? "Snare" : channel == 2 ? "Hihat" :
           channel == 3 ? "Ride" : channel == 4 ? "Crash" : channel == 5 ? "Count-in" : "Master";
}
class VolumeRamp {
public:
    constexpr void set(uint8_t percent, bool immediate = false) {
        const int32_t value = (percent > 100 ? 100 : percent) * 32768 / 100;
        if (immediate) { current_ = target_ = value; remaining_ = 0; }
        else if (value != target_) { target_ = value; remaining_ = 480; }
    }
    constexpr int32_t next() {
        if (remaining_) { current_ += (target_ - current_) / static_cast<int32_t>(remaining_); --remaining_; }
        return current_;
    }
private:
    int32_t current_ = 32768, target_ = 32768;
    uint32_t remaining_ = 0;
};
