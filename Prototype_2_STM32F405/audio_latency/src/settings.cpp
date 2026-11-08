#include <Arduino.h>
#include "settings.h"
namespace {
struct InternalFlash {
    static constexpr uint32_t base = 0x080E0000, slots = 128 * 1024 / sizeof(SettingsRecord);
    SettingsRecord read(uint32_t slot) const {
        SettingsRecord r;
        const volatile uint32_t *source = reinterpret_cast<const volatile uint32_t *>(base + slot * sizeof(r));
        for (uint32_t i = 0; i < 16; ++i) r.words[i] = source[i];
        return r;
    }
    bool write(uint32_t slot, uint32_t word, uint32_t value) {
        return HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base + slot * sizeof(SettingsRecord) + word * 4, value) == HAL_OK;
    }
    bool erase() {
        FLASH_EraseInitTypeDef request = {};
        request.TypeErase = FLASH_TYPEERASE_SECTORS;
        request.Sector = FLASH_SECTOR_11; request.NbSectors = 1;
        request.VoltageRange = FLASH_VOLTAGE_RANGE_3;
        uint32_t error = 0;
        const bool ok = HAL_FLASHEx_Erase(&request, &error) == HAL_OK;
        flush();
        return ok;
    }
    void flush() {
        const bool enabled = FLASH->ACR & FLASH_ACR_DCEN;
        __HAL_FLASH_DATA_CACHE_DISABLE();
        __HAL_FLASH_DATA_CACHE_RESET();
        if (enabled) __HAL_FLASH_DATA_CACHE_ENABLE();
        __DSB(); __ISB();
    }
};
InternalFlash flash;
SettingsJournal<InternalFlash> journal(flash);
}
bool settingsLoad(DeviceSettings &settings) { return journal.load(settings); }
bool settingsSave(const DeviceSettings &settings) {
    if (HAL_FLASH_Unlock() != HAL_OK) return false;
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    const bool ok = journal.save(settings);
    HAL_FLASH_Lock();
    return ok;
}
