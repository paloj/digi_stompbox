#pragma once
#include <stdint.h>
#include "volume.h"

// Up to eight independent voices, no allocation. Main-thread stop() needs an
// IRQ mask. Fixed base-kit gain and saturation handle overlapping voices at full
// scale; adding a voice never changes the level of already playing voices.
class VoiceMixer {
public:
    constexpr VoiceMixer(const int16_t *kick, const int16_t *snare, uint32_t frames)
        : clips_{kick, snare}, lengths_{frames, frames}, positions_{frames, frames}, count_(2) {}

    constexpr VoiceMixer(const int16_t *const *clips, const uint32_t *lengths, uint32_t count)
        : count_(count > 8 ? 8 : count) {
        for (uint32_t i = 0; i < count_; ++i) {
            clips_[i] = clips[i];
            lengths_[i] = positions_[i] = lengths[i];
        }
    }

    constexpr bool has(uint32_t i) const {return i<count_ && lengths_[i];}
    constexpr void start(uint32_t voice) {
        if (voice < count_) positions_[voice] = 0;
        if (voice == 2) countHihat_ = false;
    }
    constexpr void startCount() { start(2); countHihat_ = true; }
    constexpr void setVolumes(const VolumeSettings &settings, bool immediate = false) {
        for (uint32_t i = 0; i < 7; ++i) gains_[i].set(settings.percent[i], immediate);
    }
    constexpr void setRouting(const RoutingSettings &settings, bool immediate = false) {
        for (uint32_t i = 0; i < 6; ++i) {
            int32_t pan = settings.mode == OutputMode::Stereo ? settings.pan[i] : 0;
            if (pan < -100) pan = -100;
            if (pan > 100) pan = 100;
            left_[i].set(pan > 0 ? 100 - pan : 100, immediate);
            right_[i].set(pan < 0 ? 100 + pan : 100, immediate);
        }
    }
    constexpr void startMask(uint32_t mask) {
        for (uint32_t i = 0; i < count_; ++i) if (mask & (1UL << i)) start(i);
    }
    constexpr void stop() {
        for (uint32_t i = 0; i < count_; ++i) positions_[i] = lengths_[i];
    }

    constexpr uint32_t activeMask() const {
        uint32_t mask = 0;
        for (uint32_t i = 0; i < count_; ++i)
            if (positions_[i] < lengths_[i]) mask |= 1UL << i;
        return mask;
    }

    constexpr StereoFrame nextStereo(int32_t extra=0) {
        int32_t gain[7] = {};
        for (uint32_t i = 0; i < 7; ++i) gain[i] = gains_[i].next();
        int32_t left[6] = {}, right[6] = {};
        for (uint32_t i = 0; i < 6; ++i) { left[i] = left_[i].next(); right[i] = right_[i].next(); }
        int32_t sumLeft = 0, sumRight = 0;
        for (uint32_t voice = 0; voice < count_; ++voice) {
            if (positions_[voice] < lengths_[voice]) {
                const uint32_t channel = voice>=5 ? 1 : voice == 2 && countHihat_ ? 5 : voice;
                const int32_t value = clips_[voice][positions_[voice]++] * gain[channel] / 32768;
                sumLeft += value * left[channel] / 32768;
                sumRight += value * right[channel] / 32768;
            }
        }
        // Auxiliary tom/custom voice follows the snare strip and master.
        if(extra) {
            int32_t v=int64_t(extra)*gain[1]/32768;
            sumLeft+=int64_t(v)*left[1]/32768; sumRight+=int64_t(v)*right[1]/32768;
        }
        const int32_t divisor = static_cast<int32_t>(count_>5 ? 5 : count_ ? count_ : 1);
        return {output(sumLeft,divisor,gain[6]),output(sumRight,divisor,gain[6])};
    }
    static constexpr int16_t output(int32_t sum,int32_t divisor,int32_t master) {
        int32_t v=(sum/divisor)*master/32768;
        return static_cast<int16_t>(v>32767?32767:v< -32768?-32768:v);
    }
    constexpr int16_t next() { return nextStereo().left; } // Compatibility for existing mono tests.

private:
    const int16_t *clips_[8] = {};
    uint32_t lengths_[8] = {};
    uint32_t positions_[8] = {};
    uint32_t count_;
    VolumeRamp gains_[7] = {};
    VolumeRamp left_[6] = {}, right_[6] = {};
    bool countHihat_ = false;
};
