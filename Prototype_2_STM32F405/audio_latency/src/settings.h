#pragma once
#include "panel_ui.h"
struct DeviceSettings {
    PlayPattern pattern = PlayPattern::Groove;
    GrooveSettings groove;
    ClockSettings clock{FootMode::Continue, FootRate::Quarter, 120, true, 4, true, 4};
    PanelPreferences panel;
    VolumeSettings volumes;
    bool live = true;
    RoutingSettings routing;
};
struct SettingsRecord { uint32_t words[16] = {}; };
static_assert(sizeof(SettingsRecord) == 64, "Flash records must be word aligned and exactly 64 bytes");
namespace SettingsCodec {
constexpr uint32_t magic = 0x44534D58, version = 2, commit = 0x434D4954;
constexpr uint8_t byte(const SettingsRecord &r, uint32_t offset) { return (r.words[offset / 4] >> ((offset % 4) * 8)) & 255; }
constexpr void put(SettingsRecord &r, uint32_t offset, uint8_t value) {
    const uint32_t shift = (offset % 4) * 8;
    r.words[offset / 4] = (r.words[offset / 4] & ~(255U << shift)) | (uint32_t(value) << shift);
}
constexpr uint32_t crc(const SettingsRecord &r) {
    uint32_t value = 0xFFFFFFFF;
    for (uint32_t i = 0; i < 56; ++i) {
        value ^= byte(r, i);
        for (uint32_t bit = 0; bit < 8; ++bit) value = (value >> 1) ^ (value & 1 ? 0xEDB88320U : 0U);
    }
    return ~value;
}
constexpr SettingsRecord encode(const DeviceSettings &s, uint32_t sequence) {
    SettingsRecord r;
    r.words[0] = magic; r.words[1] = version; r.words[2] = sequence; r.words[3] = 32;
    put(r,16,uint8_t(s.pattern)); put(r,17,uint8_t(s.groove.groove));
    put(r,18,uint8_t(s.groove.cymbal)); put(r,19,s.groove.crashEvery);
    put(r,20,uint8_t(s.clock.mode)); put(r,21,uint8_t(s.clock.rate));
    put(r,22,s.clock.bpm & 255); put(r,23,s.clock.bpm >> 8);
    put(r,24,s.clock.crashOnStop); put(r,25,s.clock.stopDelaySeconds);
    put(r,26,s.clock.startCounter); put(r,27,s.clock.countBeats);
    put(r,28,uint8_t(s.panel.indicator)); put(r,29,uint8_t(s.panel.back)); put(r,30,s.live);
    for (uint32_t i = 0; i < 7; ++i) put(r,31+i,s.volumes.percent[i]);
    put(r,38,uint8_t(s.routing.mode));
    for (uint32_t i = 0; i < 6; ++i) put(r,39+i,uint8_t(int32_t(s.routing.pan[i]) + 100));
    r.words[14] = crc(r); r.words[15] = commit;
    return r;
}
constexpr bool decode(const SettingsRecord &r, DeviceSettings &s) {
    if (r.words[0] != magic || (r.words[1] != 1 && r.words[1] != version) || r.words[3] != 32 || r.words[15] != commit || r.words[14] != crc(r)) return false;
    const uint32_t bpm = byte(r,22) | (uint32_t(byte(r,23)) << 8);
    if (byte(r,16) >= uint8_t(PlayPattern::Count) || byte(r,17) >= uint8_t(Groove::Count) || byte(r,18) > 1 || byte(r,19) > 64 ||
        byte(r,20) >= uint8_t(FootMode::Count) || byte(r,21) >= uint8_t(FootRate::Count) || bpm < 20 || bpm > 300 ||
        byte(r,24) > 1 || byte(r,25) < 1 || byte(r,25) > 10 || byte(r,26) > 1 || byte(r,27) < 1 || byte(r,27) > 16 ||
        byte(r,28) >= uint8_t(TempoIndicator::Count) || byte(r,29) >= uint8_t(HomeBackAction::Count) || byte(r,30) > 1) return false;
    for (uint32_t i = 0; i < 7; ++i) if (byte(r,31+i) > 100) return false;
    if (r.words[1] == version) {
        if (byte(r,38) >= uint8_t(OutputMode::Count)) return false;
        for (uint32_t i = 0; i < 6; ++i) if (byte(r,39+i) > 200) return false;
    }
    if (!byte(r,30) && byte(r,16) == uint8_t(PlayPattern::Groove)) return false;
    DeviceSettings valid;
    valid.pattern = PlayPattern(byte(r,16)); valid.groove = {Groove(byte(r,17)), Cymbal(byte(r,18)), byte(r,19)};
    valid.clock = {FootMode(byte(r,20)), FootRate(byte(r,21)), uint16_t(bpm), bool(byte(r,24)), byte(r,25), bool(byte(r,26)), byte(r,27)};
    valid.panel = {TempoIndicator(byte(r,28)), HomeBackAction(byte(r,29))};
    valid.live = bool(byte(r,30));
    for (uint32_t i = 0; i < 7; ++i) valid.volumes.percent[i] = byte(r,31+i);
    if (r.words[1] == version) {
        valid.routing.mode = OutputMode(byte(r,38));
        for (uint32_t i = 0; i < 6; ++i) valid.routing.pan[i] = int8_t(int32_t(byte(r,39+i)) - 100);
    } // v1 migrates to Mono with all pans centered, retaining all old settings.
    s = valid;
    return true;
}
constexpr bool equal(const DeviceSettings &a, const DeviceSettings &b) {
    const auto x = encode(a,0), y = encode(b,0);
    for (uint32_t i = 0; i < 16; ++i) if (x.words[i] != y.words[i]) return false;
    return true;
}
}
// Backend exposes record reads, 32-bit programming, sector erase and cache
// invalidation. The same journal is exercised with a fault-injecting backend.
template<class Flash> class SettingsJournal {
public:
    constexpr explicit SettingsJournal(Flash &flash) : flash_(flash) {}
    constexpr bool load(DeviceSettings &settings) {
        bool found = false;
        nextSlot_ = sequence_ = 0;
        for (uint32_t slot = 0; slot < Flash::slots; ++slot) {
            const auto record = flash_.read(slot);
            bool erased = true;
            for (auto word : record.words) if (word != 0xFFFFFFFF) erased = false;
            if (!erased) nextSlot_ = slot + 1;
            DeviceSettings decoded;
            if (SettingsCodec::decode(record, decoded)) {
                settings = decoded; sequence_ = record.words[2]; found = true;
            }
        }
        return found;
    }
    constexpr bool save(const DeviceSettings &settings) {
        const auto record = SettingsCodec::encode(settings, sequence_ + 1);
        DeviceSettings checked;
        if (!SettingsCodec::decode(record, checked)) return false;
        if (nextSlot_ >= Flash::slots) {
            if (!flash_.erase()) return false;
            nextSlot_ = 0;
        }
        const uint32_t slot = nextSlot_++;
        bool ok = true;
        for (uint32_t word = 0; word < 16 && ok; ++word) ok = flash_.write(slot, word, record.words[word]);
        // Commit word is programmed last. Power loss during append leaves
        // previous records intact; the torn slot is skipped on the next boot.
        flash_.flush();
        if (!ok || !SettingsCodec::decode(flash_.read(slot), checked) || !SettingsCodec::equal(settings, checked)) return false;
        ++sequence_;
        return true;
    }
private:
    Flash &flash_;
    uint32_t nextSlot_ = 0, sequence_ = 0;
};
bool settingsLoad(DeviceSettings &settings);
// Caller must provide silence, disable musical triggers and mask IRQs.
bool settingsSave(const DeviceSettings &settings);
