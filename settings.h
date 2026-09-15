#pragma once

#include <stdint.h>

struct LabelerSettings {
    float pitch_mm;
    float diameter_mm;
    float thickness_mm;
    uint32_t steps_per_revolution;
    float wound_length_mm;
    uint32_t config_speed;
    uint32_t config_accelerate;
};

void settings_load(LabelerSettings *settings);
bool settings_save(const LabelerSettings *settings);
