#pragma once

#include <stdint.h>

#include "pin_config.h"

#define GROVE1602_I2C pins::LCD_I2C

void grove1602_init();
void grove1602_clear();
void grove1602_set_cursor(uint8_t column, uint8_t row);
void grove1602_print(const char *text);
