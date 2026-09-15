#include "motor.h"

#include <math.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "pin_config.h"

namespace {
constexpr uint MOTOR_PINS[] = {
    pins::MOTOR_IN1, pins::MOTOR_IN2, pins::MOTOR_IN3, pins::MOTOR_IN4
};

// Change this value to match the motor and driver mechanism.
uint32_t steps_per_target = 20;
uint32_t max_speed_steps_per_second = 1000;
uint32_t acceleration_steps_per_second2 = 1000;
constexpr float MIN_SPEED_STEPS_PER_SECOND = 1.0f;

// 1-2 phase excitation: A, AB, B, BC, C, CD, D, DA.
constexpr uint8_t STEP_PATTERN[] = {
    0b1000, 0b1100, 0b0100, 0b0110,
    0b0010, 0b0011, 0b0001, 0b1001
};

volatile int32_t target_steps = 0;
volatile int32_t position_steps = 0;
int8_t step_index = 0;
volatile bool motor_running = false;

void apply_step_pattern(uint8_t pattern)
{
    for (uint index = 0; index < 4; ++index) {
        gpio_put(MOTOR_PINS[index], (pattern >> (3 - index)) & 1);
    }
}

void release_motor()
{
    apply_step_pattern(0);
}

void step_motor(int direction)
{
    step_index = static_cast<int8_t>((step_index + direction + 8) % 8);
    apply_step_pattern(STEP_PATTERN[step_index]);
    position_steps += direction;
}

void motor_core1()
{
    flash_safe_execute_core_init();
    float speed_steps_per_second = MIN_SPEED_STEPS_PER_SECOND;
    int previous_direction = 0;
    while (true) {
        int32_t requested_target = target_steps;
        if (requested_target == position_steps) {
            motor_running = false;
            speed_steps_per_second = MIN_SPEED_STEPS_PER_SECOND;
            previous_direction = 0;
            release_motor();
            sleep_us(1000);
            continue;
        }
        motor_running = true;

        while (true) {
            requested_target = target_steps;
            if (position_steps == requested_target) {
                break;
            }
            const int direction = requested_target > position_steps ? 1 : -1;
            if (direction != previous_direction && previous_direction != 0) {
                speed_steps_per_second = MIN_SPEED_STEPS_PER_SECOND;
            }
            previous_direction = direction;
            const int32_t remaining_steps = requested_target > position_steps
                ? requested_target - position_steps
                : position_steps - requested_target;
            const float stopping_distance =
                (speed_steps_per_second * speed_steps_per_second) /
                (2.0f * acceleration_steps_per_second2);

            if (static_cast<float>(remaining_steps) <= stopping_distance) {
                const float squared_speed = speed_steps_per_second * speed_steps_per_second -
                    2.0f * acceleration_steps_per_second2;
                speed_steps_per_second = sqrtf(
                    squared_speed > 1.0f ? squared_speed : 1.0f);
            } else {
                speed_steps_per_second = sqrtf(
                    speed_steps_per_second * speed_steps_per_second +
                    2.0f * acceleration_steps_per_second2);
            }

            if (speed_steps_per_second < MIN_SPEED_STEPS_PER_SECOND) {
                speed_steps_per_second = MIN_SPEED_STEPS_PER_SECOND;
            }
            if (speed_steps_per_second > max_speed_steps_per_second) {
                speed_steps_per_second = static_cast<float>(max_speed_steps_per_second);
            }

            step_motor(direction);
            if (position_steps == target_steps) {
                break;
            }
            sleep_us(static_cast<uint32_t>(1000000.0f / speed_steps_per_second));
        }

        release_motor();
        motor_running = false;
    }
}
}

void motor_init()
{
    for (uint pin : MOTOR_PINS) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
    }
    release_motor();
    multicore_launch_core1(motor_core1);
}

void motor_set_steps_per_target(uint32_t steps)
{
    if (steps > 0) {
        steps_per_target = steps;
    }
}

void motor_set_max_speed(uint32_t steps_per_second)
{
    if (steps_per_second > 0) {
        max_speed_steps_per_second = steps_per_second;
    }
}

void motor_set_acceleration(uint32_t steps_per_second2)
{
    if (steps_per_second2 > 0) {
        acceleration_steps_per_second2 = steps_per_second2;
    }
}

void motor_set_target(int32_t target)
{
    motor_set_target_steps(target * static_cast<int32_t>(steps_per_target));
}

void motor_set_target_steps(int32_t target)
{
    target_steps = target;
}

void motor_set_jog_target_steps(int32_t target)
{
    target_steps = target;
}

int32_t motor_get_position()
{
    return position_steps / static_cast<int32_t>(steps_per_target);
}

int32_t motor_get_position_steps()
{
    return position_steps;
}

bool motor_is_running()
{
    return motor_running;
}
