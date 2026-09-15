#pragma once

#include <stdint.h>

void motor_init();
void motor_set_steps_per_target(uint32_t steps);
void motor_set_max_speed(uint32_t steps_per_second);
void motor_set_acceleration(uint32_t steps_per_second2);
void motor_set_target(int32_t target);
void motor_set_target_steps(int32_t target_steps);
void motor_set_jog_target_steps(int32_t target_steps);
int32_t motor_get_position();
int32_t motor_get_position_steps();
bool motor_is_running();
