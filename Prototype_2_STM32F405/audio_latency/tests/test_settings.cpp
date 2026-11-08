#include "settings.h"

constexpr bool roundTripAndValidation() {
    DeviceSettings source;
    source.pattern = PlayPattern::Groove;
    source.groove = {Groove::Shuffle, Cymbal::Ride, 13};
    source.clock = {FootMode::Continue, FootRate::Half, 137, true, 7, true, 9};
    source.panel = {TempoIndicator::Line, HomeBackAction::GrooveMenu};
    source.routing.mode = OutputMode::Stereo;
    for (uint8_t i = 0; i < 6; ++i) source.routing.pan[i] = -100 + i * 40;
    for (uint8_t i = 0; i < 7; ++i) source.volumes.percent[i] = i * 15;
    const auto record = SettingsCodec::encode(source,123);
    DeviceSettings restored;
    if (!SettingsCodec::decode(record,restored) || !SettingsCodec::equal(source,restored)) return false;
    for (uint32_t word = 0; word < 16; ++word) {
        auto damaged = record;
        damaged.words[word] ^= 1;
        if (SettingsCodec::decode(damaged,restored)) return false;
    }
    source.volumes.percent[0] = 101;
    if (SettingsCodec::decode(SettingsCodec::encode(source,0),restored)) return false;
    source.volumes.percent[0] = 0;
    source.clock.stopDelaySeconds = 11;
    if (SettingsCodec::decode(SettingsCodec::encode(source,0),restored)) return false;
    source.clock.stopDelaySeconds = 1;
    source.live = false; // Groove cannot run in latency mode.
    return !SettingsCodec::decode(SettingsCodec::encode(source,0),restored);
}
struct FakeFlash {
    static constexpr uint32_t slots = 4;
    SettingsRecord records[slots] = {};
    uint32_t writesLeft = 0xFFFFFFFF, erases = 0;
    bool failErase = false;
    constexpr FakeFlash() { clear(); }
    constexpr void clear() { for (auto &r : records) for (auto &word : r.words) word = 0xFFFFFFFF; }
    constexpr SettingsRecord read(uint32_t slot) const { return records[slot]; }
    constexpr bool write(uint32_t slot, uint32_t word, uint32_t value) {
        if (!writesLeft || (records[slot].words[word] & value) != value) return false;
        --writesLeft;
        records[slot].words[word] = value;
        return true;
    }
    constexpr bool erase() { if (failErase) return false; ++erases; clear(); return true; }
    constexpr void flush() {}
};
constexpr bool tornAppendsKeepPreviousRecord() {
    for (uint32_t cut = 0; cut < 16; ++cut) {
        FakeFlash flash;
        SettingsJournal<FakeFlash> journal(flash);
        DeviceSettings old, next, restored;
        if (journal.load(restored) || !journal.save(old)) return false;
        next.clock.bpm = 90;
        next.volumes.percent[0] = 35;
        flash.writesLeft = cut;
        if (journal.save(next)) return false;
        SettingsJournal<FakeFlash> reboot(flash);
        if (!reboot.load(restored) || !SettingsCodec::equal(restored,old)) return false;
        flash.writesLeft = 0xFFFFFFFF;
        if (!reboot.save(next)) return false;
        SettingsJournal<FakeFlash> rebootAgain(flash);
        if (!rebootAgain.load(restored) || !SettingsCodec::equal(restored,next)) return false;
    }
    return true;
}
constexpr bool journalRolloverAndEraseFailure() {
    FakeFlash flash;
    SettingsJournal<FakeFlash> journal(flash);
    DeviceSettings value, restored;
    for (uint32_t i = 0; i < FakeFlash::slots; ++i) {
        value.clock.bpm = 120 + i;
        if (!journal.save(value)) return false;
    }
    flash.failErase = true;
    if (journal.save(DeviceSettings{})) return false;
    SettingsJournal<FakeFlash> reboot(flash);
    if (!reboot.load(restored) || !SettingsCodec::equal(restored,value)) return false;
    flash.failErase = false;
    value.clock.bpm = 77;
    if (!reboot.save(value) || flash.erases != 1) return false;
    SettingsJournal<FakeFlash> afterRollover(flash);
    return afterRollover.load(restored) && SettingsCodec::equal(restored,value);
}
static_assert(roundTripAndValidation(), "All settings must round-trip with CRC/version/range validation");
static_assert(tornAppendsKeepPreviousRecord(), "Interrupted append at every word boundary must retain the previous committed settings");
static_assert(journalRolloverAndEraseFailure(), "Full journals must roll over only after successful erase and restore the newest record");

constexpr bool legacyMonoMigrationAndPanValidation() {
    DeviceSettings old;
    old.volumes.percent[0] = 37;
    old.clock.bpm = 93;
    auto legacy = SettingsCodec::encode(old,7);
    legacy.words[1] = 1;
    for (uint32_t i = 38; i < 56; ++i) SettingsCodec::put(legacy,i,0); // Exact v24 reserved bytes.
    legacy.words[14] = SettingsCodec::crc(legacy);
    DeviceSettings restored;
    if (!SettingsCodec::decode(legacy,restored) || !SettingsCodec::equal(old,restored)) return false;
    const auto upgraded = SettingsCodec::encode(restored,8);
    if (upgraded.words[1] != 2 || !SettingsCodec::decode(upgraded,restored)) return false;
    restored.routing.pan[0] = 101;
    if (SettingsCodec::decode(SettingsCodec::encode(restored,9),old)) return false;
    restored.routing.pan[0] = -101;
    if (SettingsCodec::decode(SettingsCodec::encode(restored,9),old)) return false;
    restored.routing.pan[0] = 0;
    restored.routing.mode = OutputMode::Count;
    return !SettingsCodec::decode(SettingsCodec::encode(restored,9),old);
}
static_assert(legacyMonoMigrationAndPanValidation(), "v24 settings must migrate to centered Mono without growing the record; invalid pan/mode must be rejected");
