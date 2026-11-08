#include "voice_mixer.h"

// Compile-time execution tests the exact mixer used by the firmware, without
// a native host compiler, emulator, hardware or a duplicate Python model.
constexpr int16_t kick[] = {1000, 2000, 3000, 4000};
constexpr int16_t snare[] = {100, 200, 300, 400};

constexpr bool overlapAndIndependentEnds() {
    VoiceMixer m(kick, snare, 4);
    if (m.activeMask() || m.next() != 0) return false;
    m.start(0);
    if (m.next() != 500) return false;
    m.start(1);
    if (m.next() != 1050 || m.next() != 1600) return false;
    if (m.activeMask() != 3 || m.next() != 2150) return false;
    if (m.activeMask() != 2 || m.next() != 200) return false;
    return m.activeMask() == 0 && m.next() == 0;
}

constexpr bool retriggerOnlySelectedVoice() {
    VoiceMixer m(kick, snare, 4);
    m.start(0); m.start(1);
    if (m.next() != 550) return false;
    m.start(0);
    if (m.next() != 600 || m.next() != 1150) return false;
    m.start(1);
    // Kick has advanced to 3000; only the snare returns to 100.
    return m.next() == 1550;
}

constexpr bool signedHeadroomAndStop() {
    constexpr int16_t a[] = {32767, -32768, 32767};
    constexpr int16_t b[] = {32767, -32768, -32768};
    VoiceMixer m(a, b, 3);
    m.start(0); m.start(1);
    if (m.next() != 32767 || m.next() != -32768 || m.next() != 0) return false;
    m.start(0); m.start(1); m.stop();
    if (m.activeMask() || m.next() != 0) return false;
    m.start(2); // Invalid voice must not affect valid ones.
    return m.activeMask() == 0;
}

static_assert(overlapAndIndependentEnds(), "Snare must not stop kick, or vice versa");
static_assert(retriggerOnlySelectedVoice(), "Retrigger must reset only the selected voice");
static_assert(signedHeadroomAndStop(), "Mixer must not overflow or play past the end");

constexpr bool fiveVoicesAndShortHihat() {
    constexpr int16_t longClip[] = {1000, 2000, 3000};
    constexpr int16_t shortClip[] = {500};
    const int16_t *clips[] = {longClip, longClip, shortClip, longClip, longClip};
    constexpr uint32_t lengths[] = {3, 3, 1, 3, 3};
    VoiceMixer m(clips, lengths, 5);
    m.startMask(31);
    if (m.next() != 900 || m.activeMask() != 27) return false; // HH ends independently.
    m.start(2);
    if (m.next() != 1700 || m.activeMask() != 27) return false;
    if (m.next() != 2400 || m.activeMask() != 0) return false;
    return m.next() == 0;
}
constexpr bool fiveVoiceFullScale() {
    constexpr int16_t samples[] = {32767, -32768};
    const int16_t *clips[] = {samples, samples, samples, samples, samples};
    constexpr uint32_t lengths[] = {2,2,2,2,2};
    VoiceMixer m(clips, lengths, 5);
    m.startMask(31);
    return m.next() == 32767 && m.next() == -32768 && m.next() == 0;
}
static_assert(fiveVoicesAndShortHihat(), "All five voices need independent length/retrigger handling");
static_assert(fiveVoiceFullScale(), "Five full-scale voices must fit PCM16 without clipping");

constexpr bool independentVolumesAndCountIn() {
    constexpr int16_t pcm[] = {10000,10000,10000};
    const int16_t *clips[] = {pcm,pcm,pcm,pcm,pcm};
    constexpr uint32_t lengths[] = {3,3,3,3,3};
    VoiceMixer m(clips,lengths,5);
    VolumeSettings v;
    v.percent[0] = 50;
    v.percent[1] = 0;
    v.percent[2] = 0;
    m.setVolumes(v,true);
    m.startMask(7);
    if (m.next() != 1000) return false; // Kick 50%, snare and groove hihat muted.
    m.stop();
    m.startCount();
    if (m.next() != 2000) return false; // Count-in ignores the groove hihat volume.
    v.percent[5] = 25; v.percent[6] = 50;
    m.setVolumes(v,true);
    m.startCount();
    if (m.next() != 250) return false;
    m.start(2); // A normal HH retrigger restores the groove volume.
    return m.next() == 0;
}
constexpr bool rampDurationAndReversal() {
    VolumeRamp r;
    r.set(0);
    int32_t previous = 32768;
    for (uint32_t i = 0; i < 480; ++i) {
        const int32_t value = r.next();
        if (value > previous || value < 0 || (i < 479 && value == 0)) return false;
        previous = value;
    }
    if (previous != 0 || r.next() != 0) return false;
    r.set(100);
    for (uint32_t i = 0; i < 240; ++i) r.next();
    r.set(0); // Changing direction midway must remain bounded and finish.
    for (uint32_t i = 0; i < 480; ++i) if (r.next() < 0) return false;
    if (r.next() != 0) return false;
    r.set(255,true); // Clamp malformed input, never amplify.
    return r.next() == 32768;
}
constexpr bool smoothFullScaleAndMasterMute() {
    int16_t pcm[600] = {};
    for (uint32_t i = 0; i < 600; ++i) pcm[i] = -32768;
    const int16_t *clips[] = {pcm,pcm,pcm,pcm,pcm};
    constexpr uint32_t lengths[] = {600,600,600,600,600};
    VoiceMixer m(clips,lengths,5);
    m.startMask(31);
    if (m.next() != -32768) return false;
    VolumeSettings v;
    v.percent[6] = 0;
    m.setVolumes(v);
    int32_t previous = -32768;
    for (uint32_t i = 0; i < 480; ++i) {
        const int32_t value = m.next();
        if (value < previous || value > 0) return false;
        previous = value;
    }
    return previous == 0 && m.next() == 0;
}
static_assert(independentVolumesAndCountIn(), "Sample, count-in and master levels must be independent without changing other tails");
static_assert(rampDurationAndReversal(), "Volume changes must ramp within 480 audio frames and never amplify");
static_assert(smoothFullScaleAndMasterMute(), "Full-scale five-voice output must mute smoothly and stay in PCM16 range");

constexpr bool hardPanMonoAndCountRouting() {
    constexpr int16_t pcm[] = {10000,10000,10000};
    const int16_t *clips[] = {pcm,pcm,pcm,pcm,pcm};
    constexpr uint32_t lengths[] = {3,3,3,3,3};
    VoiceMixer m(clips,lengths,5);
    RoutingSettings routing;
    routing.mode = OutputMode::Stereo;
    routing.pan[0] = -100; routing.pan[2] = -100; routing.pan[5] = 100;
    m.setRouting(routing,true);
    m.start(0);
    auto frame = m.nextStereo();
    if (frame.left != 2000 || frame.right) return false;
    routing.pan[0] = 100;
    m.setRouting(routing,true);
    frame = m.nextStereo();
    if (frame.left || frame.right != 2000) return false;
    routing.mode = OutputMode::Mono;
    m.setRouting(routing,true);
    frame = m.nextStereo();
    if (frame.left != 2000 || frame.right != 2000) return false; // Mono ignores stored pan.
    routing.mode = OutputMode::Stereo;
    m.setRouting(routing,true);
    m.start(2);
    frame = m.nextStereo();
    if (frame.left != 2000 || frame.right) return false;
    m.startCount();
    frame = m.nextStereo();
    return frame.left == 0 && frame.right == 2000;
}
constexpr bool stereoOverlapAndLimits() {
    constexpr int16_t pcm[] = {32767,-32768};
    const int16_t *clips[] = {pcm,pcm,pcm,pcm,pcm};
    constexpr uint32_t lengths[] = {2,2,2,2,2};
    VoiceMixer m(clips,lengths,5);
    RoutingSettings routing;
    routing.mode = OutputMode::Stereo;
    routing.pan[0] = -100; routing.pan[1] = 100;
    m.setRouting(routing,true);
    m.startMask(31);
    auto a = m.nextStereo(), b = m.nextStereo();
    if (a.left != 26213 || a.right != 26213 || b.left != -26214 || b.right != -26214) return false;
    auto end = m.nextStereo();
    return end.left == 0 && end.right == 0 && m.activeMask() == 0;
}
constexpr bool panAndModeChangesRamp() {
    int16_t pcm[1000] = {};
    for (uint32_t i = 0; i < 1000; ++i) pcm[i] = 10000;
    const int16_t *clips[] = {pcm,pcm,pcm,pcm,pcm};
    constexpr uint32_t lengths[] = {1000,1000,1000,1000,1000};
    VoiceMixer m(clips,lengths,5);
    m.start(0);
    RoutingSettings routing;
    routing.mode = OutputMode::Stereo; routing.pan[0] = 100;
    m.setRouting(routing);
    int32_t previous = 2000;
    for (uint32_t i = 0; i < 480; ++i) {
        auto frame = m.nextStereo();
        if (frame.left > previous || frame.left < 0 || frame.right != 2000) return false;
        previous = frame.left;
    }
    if (previous != 0) return false;
    routing.mode = OutputMode::Mono;
    m.setRouting(routing);
    for (uint32_t i = 0; i < 480; ++i) {
        auto frame = m.nextStereo();
        if (frame.left < previous || frame.left > 2000 || frame.right != 2000) return false;
        previous = frame.left;
    }
    return previous == 2000;
}
static_assert(hardPanMonoAndCountRouting(), "Stereo pan must route independent L/R, Mono must ignore pan, and count-in must use its own pan");
static_assert(stereoOverlapAndLimits(), "Stereo mix must retain independent endings and PCM16 headroom");
static_assert(panAndModeChangesRamp(), "Live pan and Mono/Stereo changes must ramp smoothly without retriggering samples");
