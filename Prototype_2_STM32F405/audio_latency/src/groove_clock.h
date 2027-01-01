#pragma once
#include <stdint.h>

enum class FootMode : uint8_t { Manual, Follow, Continue, Loop, Tempo, Count };
enum class FootRate : uint8_t { Eighth, Quarter, Half, Whole, Count };
struct ClockSettings {
    FootMode mode = FootMode::Manual;
    FootRate rate = FootRate::Quarter;
    uint16_t bpm = 120;
    bool crashOnStop = false;
    uint8_t stopDelaySeconds = 4;
    bool startCounter = false;
    uint8_t countBeats = 4;
};
constexpr const char *footModeName(FootMode mode) {
    return mode == FootMode::Follow ? "Foot follow" : mode == FootMode::Continue ? "Auto continue" :
           mode == FootMode::Tempo ? "Tempo only" : mode == FootMode::Loop ? "Loop start/stop" : "Manual step";
}
constexpr const char *footRateName(FootRate rate) {
    return rate == FootRate::Eighth ? "1/8" : rate == FootRate::Half ? "1/2" : rate == FootRate::Whole ? "1/1" : "1/4";
}
constexpr uint32_t footDenominator(FootRate rate) {
    return rate == FootRate::Eighth ? 8 : rate == FootRate::Half ? 2 : rate == FootRate::Whole ? 1 : 4;
}

// All times are 48 kHz audio frames. Only the audio ISR owns this state during
// playback. Configuration/snapshots in main require an IRQ mask. No wall-clock
// loop(), OLED, USB or dynamic allocation participates in note scheduling.
class GrooveClock {
public:
    constexpr void configure(ClockSettings settings, uint8_t steps, uint8_t quarters) {
        settings_ = settings;
        nextCounter_ = settings_.startCounter;
        if (settings_.bpm < 20) settings_.bpm = 20;
        if (settings_.bpm > 300) settings_.bpm = 300;
        if (settings_.stopDelaySeconds < 1) settings_.stopDelaySeconds = 1;
        if (settings_.stopDelaySeconds > 10) settings_.stopDelaySeconds = 10;
        if (settings_.countBeats < 1) settings_.countBeats = 1;
        if (settings_.countBeats > 16) settings_.countBeats = 16;
        quarter_ = 2880000U / settings_.bpm;
        steps_ = steps;
        quarters_ = quarters;
        running_ = learning_ = haveFoot_ = haveEvent_ = false;
        pending_ = stopCrashPending_ = false;
        relearning_ = false;
        counting_ = countHitPending_ = false;
        countTaps_ = 0;
        phase_ = intervals_ = 0;
    }
    // Called with audio interrupts masked. Keep both the learned tempo and
    // the fractional position in the bar across unrelated editor changes.
    constexpr void edit(ClockSettings settings, uint8_t steps, uint8_t quarters,
                        uint32_t now, bool tempoChanged) {
        if (settings.mode == FootMode::Manual || settings_.mode == FootMode::Manual) {
            const auto previous = phase_;
            const bool manual = settings_.mode == settings.mode;
            configure(settings,steps,quarters);
            if (manual) phase_ = previous;
            return;
        }
        const uint32_t oldPeriod = stepPeriod(), oldQuarter = quarter_;
        const unsigned oldSteps = steps_;
        if (settings.mode != settings_.mode && running_) {
            lastFoot_ = now;
            haveFoot_ = true;
        }
        if (settings.rate != settings_.rate || tempoChanged) intervals_ = 0;
        if (settings.startCounter != settings_.startCounter) nextCounter_ = settings.startCounter;
        settings_ = settings;
        if (tempoChanged) quarter_ = 2880000U / settings.bpm;
        steps_ = steps;
        quarters_ = quarters;
        if (!running_) return;
        const int32_t delta = static_cast<int32_t>(deadline_ - now);
        const uint32_t left = delta > 0 ? uint32_t(delta) : 0;
        if (counting_) {
            if (tempoChanged) deadline_ = now + uint64_t(left) * quarter_ / oldQuarter;
            return;
        }
        if (!phase_ || (oldSteps == steps && oldPeriod == stepPeriod())) return;
        // The next deadline can fall exactly on a bar boundary, including
        // across the 32-bit audio frame counter wrap.
        const uint32_t last = phase_ - 1;
        const uint32_t width = oldSteps * oldPeriod;
        const uint32_t pos = (last % oldSteps) * oldPeriod + (left < oldPeriod ? oldPeriod - left : 0);
        const uint32_t scaled = pos * steps;
        const uint32_t index = (scaled - (left == 0 ? 1u : 0u)) / width;
        const uint32_t elapsed = uint64_t(scaled - index * width) * stepPeriod() / width;
        phase_ = (last / oldSteps) * steps + index + 1;
        lastStep_ = now - elapsed;
        deadline_ = lastStep_ + stepPeriod();
    }
    constexpr uint32_t lastStep() const { return lastStep_; }
    constexpr void beginTap() {
        counting_ = countHitPending_ = false;
        countTaps_ = 0;
        relearning_ = false;
        running_ = pending_ = stopCrashPending_ = false;
        phase_ = intervals_ = 0;
        haveFoot_ = haveEvent_ = false;
        learning_ = true;
    }
    constexpr void finishTap() {
        counting_ = countHitPending_ = false;
        countTaps_ = 0;
        relearning_ = false;
        learning_ = running_ = pending_ = haveFoot_ = haveEvent_ = stopCrashPending_ = false;
        phase_ = 0;
    }
    constexpr uint16_t bpm() const { return static_cast<uint16_t>((2880000U + quarter_ / 2) / quarter_); }
    constexpr bool running() const { return running_; }
    constexpr bool learning() const { return learning_; }
    constexpr bool awaitingTempo() const { return relearning_; }
    constexpr bool counting() const { return counting_; }
    constexpr bool nextCountEnabled() const { return relearning_ || counting_ ? nextCounter_ : settings_.startCounter; }
    constexpr bool toggleNextCount() {
        if (!relearning_ && !counting_) return false;
        const bool enabled = !nextCounter_;
        resetTempo(); // A partial count/learn is restarted under the new choice.
        nextCounter_ = enabled;
        return true;
    }
    constexpr uint8_t countPosition() const { return countTaps_; }
    constexpr bool takeCountHit() {
        const bool result = countHitPending_;
        countHitPending_ = false;
        return result;
    }
    constexpr void resetTempo() {
        nextCounter_ = settings_.startCounter;
        counting_ = countHitPending_ = false;
        countTaps_ = 0;
        running_ = pending_ = learning_ = haveFoot_ = haveEvent_ = stopCrashPending_ = false;
        phase_ = intervals_ = 0;
        quarter_ = 24000; // Never played until a fresh interval is measured.
        relearning_ = settings_.mode != FootMode::Manual;
    }
    constexpr uint32_t phase() const { return phase_; }
    constexpr uint32_t intervals() const { return intervals_; }
    constexpr bool beatOn(uint32_t now) const {
        if (counting_) return now - lastStep_ < quarter_ / 2;
        if (learning_ || relearning_) return haveFoot_ && now - lastFoot_ < quarter_ / 2;
        if (settings_.mode == FootMode::Manual) return phase_ && now - lastStep_ < quarter_ / 2;
        if (!running_ || !phase_) return false;
        const uint64_t musicalTime = static_cast<uint64_t>(phase_ - 1) * quarters_ * quarter_ / steps_;
        return (musicalTime + (now - lastStep_)) % quarter_ < quarter_ / 2;
    }
    constexpr bool takeStopCrash() {
        const bool result = stopCrashPending_;
        stopCrashPending_ = false;
        return result;
    }
    constexpr uint32_t footPeriod() const { return quarter_ * 4U / footDenominator(settings_.rate); }
    constexpr uint32_t stepPeriod() const { return quarter_ * quarters_ / steps_; }
    constexpr uint32_t stopArmPeriod() const {
        // Keep the tempo-change grace at slow foot rates, too.
        const uint32_t slow = footPeriod() * 5 / 2;
        const uint32_t configured = settings_.stopDelaySeconds * 48000U;
        return slow > configured ? slow : configured;
    }
    constexpr bool stopArmed(uint32_t now) const {
        return running_ && !counting_ && settings_.mode == FootMode::Continue && haveFoot_ && now - lastFoot_ >= stopArmPeriod();
    }
    constexpr void foot(uint32_t now) {
        if (counting_) return; // Waiting for the downbeat after the final physical count tap.
        // A transport tap must not toggle twice from comparator ringing.
        const uint32_t guard = settings_.mode == FootMode::Loop && !relearning_ && !learning_ ? 9600U : 3840U;
        if ((learning_ || settings_.mode != FootMode::Manual) && haveEvent_ && now - lastEvent_ < guard) return;
        lastEvent_ = now;
        haveEvent_ = true;
        if (learning_) {
            if (haveFoot_) estimate(now - lastFoot_, true);
            lastFoot_ = now;
            haveFoot_ = true;
            return;
        }
        if (relearning_) {
            if (nextCounter_) {
                // Every count is a physical tap. Do not predict the remaining
                // counts from an early interval while the player finds tempo.
                if (countTaps_ < settings_.countBeats || settings_.countBeats > 1) countHitPending_ = true;
                if (countTaps_ < settings_.countBeats) ++countTaps_;
            }
            const bool enoughCounts = !nextCounter_ || countTaps_ >= settings_.countBeats;
            // No earlier intervals enter the estimator: only the last two
            // physical count taps determine the initial groove tempo.
            if (haveFoot_ && enoughCounts && estimate(now - lastFoot_, false)) {
                relearning_ = false;
                start(now);
                if (nextCounter_ && settings_.countBeats > 1) {
                    counting_ = true;
                    lastStep_ = now;
                    deadline_ = now + quarter_; // Bar one follows the final count by one quarter note.
                }
            }
            lastFoot_ = now;
            haveFoot_ = true;
            return;
        }
        if (settings_.mode == FootMode::Manual) {
            pending_ = true;
            return;
        }
        if (settings_.mode == FootMode::Loop) {
            if (running_) stop();
            else start(now);
            return;
        }
        if (stopArmed(now)) { stop(); return; }
        if (!running_) {
            start(now);
            lastFoot_ = now;
            haveFoot_ = true;
            return;
        }
        const uint32_t oldStep = stepPeriod(), oldFoot = footPeriod();
        const uint32_t gap = now - lastFoot_;
        // First tap after a rest is a reference, never a very slow beat.
        if (settings_.mode == FootMode::Tempo && gap >= stopArmPeriod()) {
            intervals_ = 0;
            lastFoot_ = now;
            return;
        }
        if (estimate(gap, false)) {
            // Preserve remaining fraction when changing tempo, then softly
            // correct phase. Never reset phase or emit the same step twice.
            const int32_t remaining = static_cast<int32_t>(deadline_ - now);
            deadline_ = now + static_cast<int32_t>(static_cast<int64_t>(remaining) * stepPeriod() / oldStep);
            int32_t correction = (static_cast<int32_t>(gap) - static_cast<int32_t>(oldFoot)) / 2;
            const int32_t limit = static_cast<int32_t>(stepPeriod() / 4);
            if (correction > limit) correction = limit;
            if (correction < -limit) correction = -limit;
            deadline_ += correction;
        }
        lastFoot_ = now;
        haveFoot_ = true;
    }
    constexpr bool tick(uint32_t now) {
        if (pending_) { pending_ = false; lastStep_ = now; ++phase_; return true; }
        if (!running_) return false;
        if (counting_) {
            if (static_cast<int32_t>(now - deadline_) < 0) return false;
            counting_ = false;
            lastFoot_ = now; // Begin follow/stop grace at the groove downbeat.
            lastEvent_ = now;
        }
        // Allow a slower beat to arrive before treating it as end of play.
        // 1.5 periods stopped at 450 ms at 200 BPM, before a 120 BPM tap.
        if (settings_.mode == FootMode::Follow && now - lastFoot_ >= footPeriod() * 5 / 2) {
            stop();
            return false;
        }
        if (static_cast<int32_t>(now - deadline_) < 0) return false;
        deadline_ += stepPeriod();
        lastStep_ = now;
        ++phase_;
        return true;
    }
    constexpr void stopFromSwitch() {
        counting_ = countHitPending_ = false;
        stop();
    }
private:
    constexpr void start(uint32_t now) { phase_ = 0; deadline_ = now; running_ = true; pending_ = false; }
    constexpr void stop() {
        stopCrashPending_ = running_ && settings_.crashOnStop;
        running_ = pending_ = haveFoot_ = false;
        phase_ = 0;
    }
    constexpr bool estimate(uint32_t gap, bool quarterTaps) {
        const uint64_t measured = quarterTaps ? gap : static_cast<uint64_t>(gap) * footDenominator(settings_.rate) / 4;
        if (measured < 9600U || measured > 144000U) return false;
        const uint32_t candidate = static_cast<uint32_t>(measured);
        const uint32_t previous = intervals_ ? history_[(intervals_ - 1) % 3] : candidate;
        const uint32_t difference = candidate > previous ? candidate - previous : previous - candidate;
        const uint32_t change = candidate > quarter_ ? candidate - quarter_ : quarter_ - candidate;
        const bool sameDirection = (candidate > quarter_ && previous > quarter_) ||
                                   (candidate < quarter_ && previous < quarter_);
        // Two consecutive intervals within 12.5%, both on the same side of
        // the current tempo, confirm a deliberate change of at least 10%.
        // Keep median + smoothing for ordinary jitter and isolated outliers.
        const bool newTempo = intervals_ && sameDirection && difference <= previous / 8 && change >= quarter_ / 10;
        history_[intervals_ % 3] = candidate;
        ++intervals_;
        uint32_t target = candidate;
        if (intervals_ >= 3) {
            const uint32_t a = history_[0], b = history_[1], c = history_[2];
            target = a > b ? (b > c ? b : (a > c ? c : a)) : (a > c ? a : (b > c ? c : b));
        }
        quarter_ = intervals_ == 1 ? target : newTempo ? (candidate + previous) / 2 : (quarter_ * 3 + target) / 4;
        return true;
    }
    ClockSettings settings_;
    uint32_t quarter_ = 24000, deadline_ = 0, phase_ = 0, lastFoot_ = 0, lastEvent_ = 0, lastStep_ = 0;
    uint32_t history_[3] = {}, intervals_ = 0;
    uint8_t steps_ = 8, quarters_ = 4;
    bool running_ = false, learning_ = false, haveFoot_ = false, haveEvent_ = false, pending_ = false;
    bool stopCrashPending_ = false;
    bool relearning_ = false;
    bool counting_ = false, countHitPending_ = false;
    uint8_t countTaps_ = 0;
    bool nextCounter_ = false;
};
