#include "settings.h"

#include <string.h>

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/flash.h"
#include "pico/stdlib.h"

namespace {
constexpr uint32_t SETTINGS_MAGIC = 0x4C424C52;
constexpr uint32_t SETTINGS_VERSION = 2;
constexpr uint32_t FLASH_TARGET_OFFSET = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;
constexpr uint32_t SETTINGS_PAGE_BYTES = 256;

struct StoredSettings {
    uint32_t magic;
    uint32_t version;
    LabelerSettings settings;
    uint32_t checksum;
};

const StoredSettings *stored_settings()
{
    return reinterpret_cast<const StoredSettings *>(XIP_BASE + FLASH_TARGET_OFFSET);
}

uint32_t checksum(const StoredSettings &stored)
{
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&stored.settings);
    uint32_t value = 2166136261u;
    for (size_t index = 0; index < sizeof(stored.settings); ++index) {
        value ^= bytes[index];
        value *= 16777619u;
    }
    return value;
}

void __not_in_flash_func(program_settings)(void *param)
{
    const StoredSettings *stored = static_cast<const StoredSettings *>(param);
    uint8_t page[SETTINGS_PAGE_BYTES] = {};
    const uint8_t *source = reinterpret_cast<const uint8_t *>(stored);
    for (uint32_t index = 0; index < sizeof(*stored); ++index) {
        page[index] = source[index];
    }
    flash_range_erase(FLASH_TARGET_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(FLASH_TARGET_OFFSET, page, SETTINGS_PAGE_BYTES);
}

LabelerSettings defaults()
{
    return {50.0f, 30.0f, 0.0f, 200, 0.0f, 1000, 4000};
}
}

void settings_load(LabelerSettings *settings)
{
    const StoredSettings *stored = stored_settings();
    if (stored->magic == SETTINGS_MAGIC && stored->version == SETTINGS_VERSION &&
        stored->checksum == checksum(*stored) && stored->settings.pitch_mm > 0.0f &&
        stored->settings.diameter_mm > 0.0f && stored->settings.steps_per_revolution > 0 &&
        stored->settings.config_speed > 0 && stored->settings.config_accelerate > 0) {
        *settings = stored->settings;
    } else {
        *settings = defaults();
    }
}

bool settings_save(const LabelerSettings *settings)
{
    StoredSettings stored = {SETTINGS_MAGIC, SETTINGS_VERSION, *settings, 0};
    stored.checksum = checksum(stored);

    const int result = flash_safe_execute(program_settings, &stored, 1000);
    return result == PICO_OK && memcmp(stored_settings(), &stored, sizeof(stored)) == 0;
}
