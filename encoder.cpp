#include "encoder.h"

#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "pin_config.h"

namespace {
volatile int32_t encoder_value = 0;
uint8_t previous_state = 0;
}

void encoder_handle_gpio_irq(uint gpio, uint32_t events)
{
    (void)gpio;
    (void)events;

    const uint8_t current_state =
        static_cast<uint8_t>((gpio_get(pins::ENCODER_A) << 1) | gpio_get(pins::ENCODER_B));
    const uint8_t transition = static_cast<uint8_t>((previous_state << 2) | current_state);

    // Valid quadrature transitions: clockwise +1, counter-clockwise -1.
    static constexpr int8_t direction[] = {
        0, -1, 1, 0,
        1, 0, 0, -1,
        -1, 0, 0, 1,
        0, 1, -1, 0
    };
    encoder_value += direction[transition];
    previous_state = current_state;
}

void encoder_init()
{
    gpio_init(pins::ENCODER_A);
    gpio_init(pins::ENCODER_B);
    gpio_set_dir(pins::ENCODER_A, GPIO_IN);
    gpio_set_dir(pins::ENCODER_B, GPIO_IN);
    gpio_set_pulls(pins::ENCODER_A, true, false);
    gpio_set_pulls(pins::ENCODER_B, true, false);

    previous_state = static_cast<uint8_t>(
        (gpio_get(pins::ENCODER_A) << 1) | gpio_get(pins::ENCODER_B));
}

int32_t encoder_get_value()
{
    uint32_t interrupts = save_and_disable_interrupts();
    int32_t value = encoder_value / 4;
    restore_interrupts(interrupts);
    return value;
}

void encoder_set_value(int32_t value)
{
    uint32_t interrupts = save_and_disable_interrupts();
    encoder_value = value * 4;
    restore_interrupts(interrupts);
}
