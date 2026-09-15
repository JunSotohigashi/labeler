#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/interp.h"
#include "hardware/timer.h"
#include "grove1602.h"
#include "encoder.h"
#include "switch.h"
#include "motor.h"
#include "settings.h"
#include "pin_config.h"

int64_t alarm_callback(alarm_id_t id, void *user_data) {
    // Put your timeout handler code in here
    return 0;
}

namespace {
enum class Mode {
    RUN,
    CONFIG_PITCH,
    CONFIG
};

constexpr float PI = 3.14159265359f;

int32_t mm_to_tenths(float value)
{
    return static_cast<int32_t>(lroundf(value * 10.0f));
}

int32_t length_to_steps(const LabelerSettings &settings, float length_mm)
{
    const float steps = length_mm * settings.steps_per_revolution /
        (PI * settings.diameter_mm);
    return steps < 1.0f ? 1 : static_cast<int32_t>(lroundf(steps));
}

int32_t pitch_to_steps(const LabelerSettings &settings)
{
    return length_to_steps(settings, settings.pitch_mm);
}

void update_diameter(LabelerSettings *settings, int direction)
{
    if (settings->thickness_mm > 0.0f) {
        const float diameter_squared = settings->diameter_mm * settings->diameter_mm +
            direction * 4.0f * settings->thickness_mm * settings->pitch_mm / PI;
        settings->diameter_mm = sqrtf(fmaxf(0.01f, diameter_squared));
    }
}

void print_line(uint8_t row, const char *text)
{
    grove1602_set_cursor(0, row);
    grove1602_print("                ");
    grove1602_set_cursor(0, row);
    grove1602_print(text);
}
}



int main()
{
    stdio_init_all();

    gpio_init(pins::STATUS_LED);
    gpio_set_dir(pins::STATUS_LED, GPIO_OUT);

    // I2C Initialisation. Using it at 400Khz.
    i2c_init(pins::LCD_I2C, 400 * 1000);
    
    gpio_set_function(pins::LCD_SDA, GPIO_FUNC_I2C);
    gpio_set_function(pins::LCD_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(pins::LCD_SDA);
    gpio_pull_up(pins::LCD_SCL);
    grove1602_init();
    encoder_init();
    switch_init();
    motor_init();
    LabelerSettings settings;
    settings_load(&settings);
    motor_set_steps_per_target(settings.steps_per_revolution);
    motor_set_max_speed(settings.config_speed);
    motor_set_acceleration(settings.config_accelerate);
    // For more examples of I2C use see https://github.com/raspberrypi/pico-examples/tree/master/i2c

    // Interpolator example code
    interp_config cfg = interp_default_config();
    // Now use the various interpolator library functions for your use case
    // e.g. interp_config_clamp(&cfg, true);
    //      interp_config_shift(&cfg, 2);
    // Then set the config 
    interp_set_config(interp0, 0, &cfg);
    // For examples of interpolator use see https://github.com/raspberrypi/pico-examples/tree/master/interp

    // Timer example code - This example fires off the callback after 2000ms
    add_alarm_in_ms(2000, alarm_callback, NULL, false);
    // For more examples of timer use see https://github.com/raspberrypi/pico-examples/tree/master/timer

    Mode mode = Mode::RUN;
    uint8_t config_item = 0;
    int32_t commanded_steps = motor_get_position_steps();
    int32_t last_encoder_value = encoder_get_value();
    uint64_t next_display_us = 0;
    uint64_t next_led_toggle_us = 0;

    while (true) {
        const uint64_t now = time_us_64();
        const int32_t encoder_value = encoder_get_value();
        const int32_t encoder_delta = encoder_value - last_encoder_value;
        last_encoder_value = encoder_value;

        if (mode == Mode::RUN) {
            if (encoder_delta != 0) {
                commanded_steps += encoder_delta * length_to_steps(settings, 0.5f);
                motor_set_jog_target_steps(commanded_steps);
            }

            const bool forward_triggered =
                switch_forward_pressed() || photo_interrupter_triggered();
            const bool reverse_triggered = switch_reverse_pressed();
            if (!motor_is_running() && forward_triggered) {
                commanded_steps += pitch_to_steps(settings);
                motor_set_target_steps(commanded_steps);
                settings.wound_length_mm += settings.pitch_mm;
                update_diameter(&settings, 1);
            } else if (!motor_is_running() && reverse_triggered) {
                commanded_steps -= pitch_to_steps(settings);
                motor_set_target_steps(commanded_steps);
                settings.wound_length_mm = fmaxf(
                    0.0f, settings.wound_length_mm - settings.pitch_mm);
                update_diameter(&settings, -1);
            }
            if (switch_pressed()) {
                mode = Mode::CONFIG_PITCH;
                encoder_set_value(mm_to_tenths(settings.pitch_mm));
                last_encoder_value = encoder_get_value();
            } else if (switch_long_pressed()) {
                mode = Mode::CONFIG;
                config_item = 0;
                encoder_set_value(mm_to_tenths(settings.diameter_mm));
                last_encoder_value = encoder_get_value();
            }
        } else if (mode == Mode::CONFIG_PITCH) {
            if (encoder_delta != 0) {
                if (encoder_value < 0) {
                    encoder_set_value(0);
                    last_encoder_value = 0;
                } else {
                    settings.pitch_mm = fmaxf(0.1f, encoder_value / 10.0f);
                }
            }
            if (switch_pressed()) {
                mode = Mode::RUN;
                encoder_set_value(0);
                last_encoder_value = 0;
            }
        } else {
            if (encoder_delta != 0) {
                if (config_item == 0) {
                    if (encoder_value < 0) {
                        encoder_set_value(0);
                        last_encoder_value = 0;
                    } else {
                        settings.diameter_mm = fmaxf(0.1f, encoder_value / 10.0f);
                    }
                } else if (config_item == 1) {
                    if (encoder_value < 0) {
                        encoder_set_value(0);
                        last_encoder_value = 0;
                    } else {
                        settings.thickness_mm = encoder_value / 100.0f;
                    }
                } else if (config_item == 2) {
                    settings.steps_per_revolution = encoder_value < 1
                        ? 1 : static_cast<uint32_t>(encoder_value);
                    motor_set_steps_per_target(settings.steps_per_revolution);
                } else if (config_item == 3) {
                    if (encoder_value < 1) {
                        encoder_set_value(1);
                        last_encoder_value = 1;
                    } else {
                        settings.config_speed = static_cast<uint32_t>(encoder_value);
                        motor_set_max_speed(settings.config_speed);
                    }
                } else {
                    if (encoder_value < 1) {
                        encoder_set_value(1);
                        last_encoder_value = 1;
                    } else {
                        settings.config_accelerate = static_cast<uint32_t>(encoder_value);
                        motor_set_acceleration(settings.config_accelerate);
                    }
                }
            }
            if (switch_pressed()) {
                config_item = static_cast<uint8_t>((config_item + 1) % 5);
                if (config_item == 0) {
                    encoder_set_value(mm_to_tenths(settings.diameter_mm));
                } else if (config_item == 1) {
                    encoder_set_value(static_cast<int32_t>(lroundf(
                        settings.thickness_mm * 100.0f)));
                } else {
                    if (config_item == 2) {
                        encoder_set_value(settings.steps_per_revolution);
                    } else if (config_item == 3) {
                        encoder_set_value(settings.config_speed);
                    } else {
                        encoder_set_value(settings.config_accelerate);
                    }
                }
                last_encoder_value = encoder_get_value();
            }
            if (switch_long_pressed()) {
                const uint64_t save_deadline = time_us_64() + 1000000;
                while (motor_is_running() && time_us_64() < save_deadline) {
                    tight_loop_contents();
                }
                if (!motor_is_running() && settings_save(&settings)) {
                    printf("Settings saved\n");
                } else {
                    printf("Settings save failed\n");
                }
                mode = Mode::RUN;
                encoder_set_value(0);
                last_encoder_value = 0;
            }
        }

        if (now >= next_display_us) {
            char line[17];
            if (mode == Mode::RUN) {
                const int32_t pitch_tenths = mm_to_tenths(settings.pitch_mm);
                snprintf(line, sizeof(line), "RUN P%ld.%ld",
                         pitch_tenths / 10, pitch_tenths % 10);
                print_line(0, line);
                snprintf(line, sizeof(line), "POS %7ld", motor_get_position_steps());
                print_line(1, line);
            } else if (mode == Mode::CONFIG_PITCH) {
                const int32_t pitch_tenths = mm_to_tenths(settings.pitch_mm);
                snprintf(line, sizeof(line), "PITCH %ld.%ldmm",
                         pitch_tenths / 10, pitch_tenths % 10);
                print_line(0, line);
                print_line(1, "SHORT: RUN");
            } else if (config_item == 0) {
                const int32_t diameter_tenths = mm_to_tenths(settings.diameter_mm);
                snprintf(line, sizeof(line), "DIA %ld.%ldmm",
                         diameter_tenths / 10, diameter_tenths % 10);
                print_line(0, line);
                print_line(1, "S:NEXT L:SAVE");
            } else if (config_item == 1) {
                const int32_t thickness_hundredths = static_cast<int32_t>(lroundf(
                    settings.thickness_mm * 100.0f));
                snprintf(line, sizeof(line), "THICK %ld.%02ldmm",
                         thickness_hundredths / 100, thickness_hundredths % 100);
                print_line(0, line);
                print_line(1, "S:NEXT L:SAVE");
            } else if (config_item == 2) {
                snprintf(line, sizeof(line), "STEPS %8lu", settings.steps_per_revolution);
                print_line(0, line);
                print_line(1, "S:NEXT L:SAVE");
            } else if (config_item == 3) {
                snprintf(line, sizeof(line), "SPEED %7lu", settings.config_speed);
                print_line(0, line);
                print_line(1, "steps/s S:NEXT");
            } else {
                snprintf(line, sizeof(line), "ACCEL %7lu", settings.config_accelerate);
                print_line(0, line);
                print_line(1, "steps/s2 S:NEXT");
            }
            next_display_us = now + 100000;
        }

        if (now >= next_led_toggle_us) {
            gpio_put(pins::STATUS_LED, !gpio_get(pins::STATUS_LED));
            next_led_toggle_us = now + 500000;
        }
        sleep_ms(1);
    }
}
