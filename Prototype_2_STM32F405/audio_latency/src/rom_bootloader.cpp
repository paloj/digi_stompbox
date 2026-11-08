#include <Arduino.h>
#include "rom_bootloader.h"

#if !defined(STM32F405xx)
#error "ROM boot entry is verified for this project's STM32F405 only"
#endif

namespace {
constexpr uint32_t magic = 0x44465531; // DFU1; reserves RTC BKP0R/BKP1R.
constexpr uint32_t rom = 0x1FFF0000;
}

// No compiler-generated stack access after changing MSP. Enter from thread
// mode on the reset path, never from an ISR or the running audio application.
extern "C" __attribute__((naked, noreturn)) void enterRomVectors(uint32_t, uint32_t) {
    __asm volatile(
        "movs r2, #0\n"
        "msr control, r2\n"
        "msr basepri, r2\n"
        "msr faultmask, r2\n"
        "msr msp, r0\n"
        "dsb\n"
        "isb\n"
        "cpsie i\n"
        "bx r1\n");
}

void checkRomBootloaderRequest() {
    // SystemClock_Config runs after HAL_Init but before USB and application
    // peripherals. A system reset has already cleared DMA/I2S/ADC/USB state.
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    if (RTC->BKP0R != magic || RTC->BKP1R != ~magic) return;
    RTC->BKP0R = 0;
    RTC->BKP1R = 0; // Consume once; a normal reboot must return to the app.
    __DSB();
    if (!(RCC->CSR & RCC_CSR_SFTRSTF)) return;

    const uint32_t stack = *reinterpret_cast<const uint32_t *>(rom);
    const uint32_t entry = *reinterpret_cast<const uint32_t *>(rom + 4);
    if (stack < 0x20000000 || stack > 0x20020000 || (stack & 7) ||
        !(entry & 1) || entry < rom || entry >= rom + 0x8000) return;

    HAL_RCC_DeInit(); // Tick still available if HAL needs a timeout.
    __disable_irq();
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL = 0;
    for (unsigned i = 0; i < 8; ++i) {
        NVIC->ICER[i] = 0xFFFFFFFF;
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_SYSCFG_REMAPMEMORY_SYSTEMFLASH();
    SCB->VTOR = rom;
    __DSB();
    __ISB();
    enterRomVectors(stack, entry);
}

[[noreturn]] void requestRomBootloader() {
    Serial.println("BOOTLOADER: reset into STM32 ROM DFU");
    delay(100); // Let the host receive the message; no unbounded flush wait.
    Serial.end(); // Disconnect the application USB CDC device.
    delay(200);
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    RTC->BKP0R = magic;
    RTC->BKP1R = ~magic;
    __DSB();
    NVIC_SystemReset();
    while (true) {}
}
