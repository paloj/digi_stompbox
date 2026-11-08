#include "panel_startup.h"

struct FakeOledBus {
    uint32_t now = 0, readyAt = 0, begins = 0, probes = 0, initialized = 0;
    uint8_t address = 0x3C, initializedAddress = 0;
    constexpr void wait(uint32_t ms) { now += ms; }
    constexpr void begin() { ++begins; }
    constexpr bool probe(uint8_t candidate) { ++probes; return now >= readyAt && candidate == address; }
    constexpr void initialize(uint8_t candidate) { ++initialized; initializedAddress = candidate; }
};
constexpr bool oledColdStartAndDelayedAck() {
    FakeOledBus early;
    if (startColdOled(early) != 0x3C || early.now != 250 || early.begins != 1 || early.initialized != 1) return false;
    FakeOledBus slow;
    slow.address = 0x3D; slow.readyAt = 430;
    if (startColdOled(slow) != 0x3D || slow.now != 450 || slow.begins != 3 || slow.initializedAddress != 0x3D) return false;
    FakeOledBus last;
    last.readyAt = 650;
    return startColdOled(last) == 0x3C && last.begins == 5 && last.initialized == 1;
}
constexpr bool oledMissingIsBounded() {
    FakeOledBus missing;
    missing.readyAt = 10000;
    return startColdOled(missing) == 0 && missing.now == 650 && missing.begins == 5 &&
           missing.probes == 10 && missing.initialized == 0;
}
static_assert(oledColdStartAndDelayedAck(), "OLED boot must wait for power and retry both addresses when the first ACK is delayed");
static_assert(oledMissingIsBounded(), "A missing OLED must not hang boot or initialize a nonexistent display");
