#pragma once

#include "hardware/i2c.h"
#include "pico/stdlib.h"

namespace pins {
// LCD
constexpr i2c_inst_t *LCD_I2C = i2c0;
constexpr uint LCD_SDA = 8;
constexpr uint LCD_SCL = 9;

// Stepper motor driver inputs: IN1, IN2, IN3, IN4
constexpr uint MOTOR_IN1 = 2;
constexpr uint MOTOR_IN2 = 3;
constexpr uint MOTOR_IN3 = 4;
constexpr uint MOTOR_IN4 = 5;

// Rotary encoder
constexpr uint ENCODER_A = 10;
constexpr uint ENCODER_B = 11;
constexpr uint ENCODER_BUTTON = 12;

// Automatic feed inputs
constexpr uint FORWARD_SWITCH = 6;
constexpr uint REVERSE_SWITCH = 7;
constexpr uint PHOTO_INTERRUPTER = 13;

constexpr uint STATUS_LED = PICO_DEFAULT_LED_PIN;
}
