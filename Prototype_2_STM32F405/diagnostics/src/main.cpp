#include <Arduino.h>

namespace {
// Owned scratch space only: never overwrite the running stack or heap.
volatile uint32_t scratch[16384]; // 64 KiB of ordinary SRAM
uint32_t failures = 0, rounds = 0, flashBaseline = 0;
bool haveBaseline = false;

void result(const char *name, bool ok) {
    Serial.print(ok ? "PASS " : "FAIL ");
    Serial.println(name);
    if (!ok) ++failures;
}

bool memoryTest(volatile uint32_t *p, size_t words) {
    // Walking data bits, then address-derived patterns and complements.
    for (unsigned bit = 0; bit < 32; ++bit) {
        const uint32_t value = 1UL << bit;
        for (size_t i = 0; i < words; ++i) p[i] = value;
        for (size_t i = 0; i < words; ++i) if (p[i] != value) return false;
        for (size_t i = 0; i < words; ++i) p[i] = ~value;
        for (size_t i = 0; i < words; ++i) if (p[i] != ~value) return false;
    }
    for (unsigned invert = 0; invert < 2; ++invert) {
        for (size_t i = 0; i < words; ++i)
            p[i] = (static_cast<uint32_t>(i) * 2654435761UL) ^ (invert ? ~0UL : 0UL);
        for (size_t i = words; i-- > 0;)
            if (p[i] != ((static_cast<uint32_t>(i) * 2654435761UL) ^ (invert ? ~0UL : 0UL))) return false;
    }
    return true;
}

uint32_t flashCrc() {
    // IEEE CRC32, volatile reads across the complete 1 MiB internal flash.
    const volatile uint8_t *p = reinterpret_cast<const volatile uint8_t *>(FLASH_BASE);
    uint32_t crc = ~0UL;
    for (size_t i = 0; i < 1024 * 1024; ++i) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320UL : 0UL);
    }
    return ~crc;
}

void runTests() {
    ++rounds;
    Serial.println("\n=== WeAct F405 diagnostics ===");
    Serial.print("Round: "); Serial.println(rounds);
    Serial.print("DBGMCU IDCODE: 0x"); Serial.println(DBGMCU->IDCODE, HEX);
    Serial.print("CPUID: 0x"); Serial.println(SCB->CPUID, HEX);
    Serial.print("UID: ");
    for (unsigned i = 0; i < 3; ++i) {
        Serial.print(reinterpret_cast<const volatile uint32_t *>(UID_BASE)[i], HEX);
        Serial.print(' ');
    }
    Serial.println();
    const uint16_t flashKiB = *reinterpret_cast<const volatile uint16_t *>(FLASHSIZE_BASE);
    result("Cortex-M4 part number", ((SCB->CPUID >> 4) & 0xFFF) == 0xC24);
    result("F405/F407 family ID", (DBGMCU->IDCODE & 0xFFF) == 0x413);
    result("Factory flash size = 1024 KiB", flashKiB == 1024);
    result("HSE and PLL ready", (RCC->CR & (RCC_CR_HSERDY | RCC_CR_PLLRDY)) == (RCC_CR_HSERDY | RCC_CR_PLLRDY));
    result("CPU clock configuration = 168 MHz", HAL_RCC_GetSysClockFreq() == 168000000UL);
    const uint32_t pll = RCC->PLLCFGR;
    result("PLL uses HSE, M=8 N=336 P=2 Q=7",
           (pll & RCC_PLLCFGR_PLLSRC) && (pll & 63) == 8 &&
           ((pll >> 6) & 511) == 336 && ((pll >> 16) & 3) == 0 && ((pll >> 24) & 15) == 7);

    volatile uint32_t a = 0x12345678, b = 0x00FF00FF;
    result("CPU integer operations", (a + b) == 0x13335777 && (a ^ b) == 0x12CB5687 && a / 3 == 0x06117228);
    volatile float x = 1.5f, y = 2.25f;
    result("FPU arithmetic smoke test", x * y + x == 4.875f);
    result("64 KiB SRAM scratch patterns", memoryTest(scratch, 16384));

    // This standalone project's default linker places no objects in CCM.
    // Do not combine this raw CCM test with firmware that uses CCM itself.
    RCC->AHB1ENR |= RCC_AHB1ENR_CCMDATARAMEN;
    __DSB();
    result("64 KiB CCM patterns", memoryTest(reinterpret_cast<volatile uint32_t *>(CCMDATARAM_BASE), 16384));

    if (flashKiB == 1024) {
        const uint32_t crc = flashCrc();
        Serial.print("Internal flash CRC32: 0x"); Serial.println(crc, HEX);
        if (!haveBaseline) {
            flashBaseline = crc; haveBaseline = true;
            Serial.println("INFO First read is baseline, not a known-good image checksum.");
        }
        result("Flash reads match this boot's baseline", flashCrc() == flashBaseline && crc == flashBaseline);
    } else Serial.println("SKIP full flash read: unexpected capacity");

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    const uint32_t startCycles = DWT->CYCCNT, startMs = millis();
    delay(100);
    const uint32_t cycles = DWT->CYCCNT - startCycles;
    result("SysTick and CPU cycle counter progress", millis() - startMs >= 100 && cycles > 15000000 && cycles < 19000000);
    Serial.print("Cumulative failures: "); Serial.println(failures);
    Serial.println("Send r to repeat. Auto-repeat every 10 seconds. USB output confirms CDC activity.");
}
}

void setup() { Serial.begin(115200); }

void loop() {
    static uint32_t lastRun = 0;
    static bool wasConnected = false;
    const bool connected = static_cast<bool>(Serial);
    bool requested = false;
    while (Serial.available()) if (Serial.read() == 'r') requested = true;
    if (connected && (!wasConnected || requested || millis() - lastRun >= 10000)) {
        runTests(); lastRun = millis();
    }
    wasConnected = connected;
}
