#pragma once

#include <stdint.h>

#include "pico/types.h"

void encoder_init();
int32_t encoder_get_value();
void encoder_set_value(int32_t value);
void encoder_handle_gpio_irq(uint gpio, uint32_t events);
