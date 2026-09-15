#include "switch.h"

#include "encoder.h"
#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "pin_config.h"

namespace {
constexpr uint64_t LONG_PRESS_US = 1000000;

volatile bool switch_is_down = false;
volatile uint64_t switch_pressed_at = 0;
volatile bool short_press_event = false;
volatile bool long_press_event = false;
volatile bool forward_event = false;
volatile bool reverse_event = false;
volatile bool photo_event = false;

void gpio_callback(uint gpio, uint32_t events)
{
    if (gpio == pins::FORWARD_SWITCH && (events & GPIO_IRQ_EDGE_FALL) != 0) {
        forward_event = true;
        return;
    }
    if (gpio == pins::REVERSE_SWITCH && (events & GPIO_IRQ_EDGE_FALL) != 0) {
        reverse_event = true;
        return;
    }
    if (gpio == pins::PHOTO_INTERRUPTER && (events & GPIO_IRQ_EDGE_FALL) != 0) {
        photo_event = true;
        return;
    }
    if (gpio != pins::ENCODER_BUTTON) {
        encoder_handle_gpio_irq(gpio, events);
        return;
    }

    const uint64_t now = time_us_64();
    if ((events & GPIO_IRQ_EDGE_FALL) != 0 && !switch_is_down) {
        switch_is_down = true;
        switch_pressed_at = now;
    } else if ((events & GPIO_IRQ_EDGE_RISE) != 0 && switch_is_down) {
        switch_is_down = false;
        if (now - switch_pressed_at >= LONG_PRESS_US) {
            long_press_event = true;
        } else {
            short_press_event = true;
        }
    }
}
}

void switch_init()
{
    gpio_init(pins::ENCODER_BUTTON);
    gpio_set_dir(pins::ENCODER_BUTTON, GPIO_IN);
    gpio_set_pulls(pins::ENCODER_BUTTON, true, false);
    gpio_init(pins::FORWARD_SWITCH);
    gpio_init(pins::REVERSE_SWITCH);
    gpio_init(pins::PHOTO_INTERRUPTER);
    gpio_set_dir(pins::FORWARD_SWITCH, GPIO_IN);
    gpio_set_dir(pins::REVERSE_SWITCH, GPIO_IN);
    gpio_set_dir(pins::PHOTO_INTERRUPTER, GPIO_IN);
    gpio_set_pulls(pins::FORWARD_SWITCH, true, false);
    gpio_set_pulls(pins::REVERSE_SWITCH, true, false);
    gpio_set_pulls(pins::PHOTO_INTERRUPTER, true, false);
    switch_is_down = !gpio_get(pins::ENCODER_BUTTON);
    switch_pressed_at = switch_is_down ? time_us_64() : 0;

    const uint32_t edge_events = GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL;
    gpio_set_irq_enabled_with_callback(pins::ENCODER_A, edge_events, true, &gpio_callback);
    gpio_set_irq_enabled(pins::ENCODER_B, edge_events, true);
    gpio_set_irq_enabled(pins::ENCODER_BUTTON, edge_events, true);
    gpio_set_irq_enabled(pins::FORWARD_SWITCH, GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(pins::REVERSE_SWITCH, GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(pins::PHOTO_INTERRUPTER, GPIO_IRQ_EDGE_FALL, true);
}

bool switch_pressed()
{
    uint32_t interrupts = save_and_disable_interrupts();
    const bool event = short_press_event;
    short_press_event = false;
    restore_interrupts(interrupts);
    return event;
}

bool switch_long_pressed()
{
    uint32_t interrupts = save_and_disable_interrupts();
    const bool event = long_press_event;
    long_press_event = false;
    restore_interrupts(interrupts);
    return event;
}

bool switch_forward_pressed()
{
    uint32_t interrupts = save_and_disable_interrupts();
    const bool event = forward_event;
    forward_event = false;
    restore_interrupts(interrupts);
    return event;
}

bool switch_reverse_pressed()
{
    uint32_t interrupts = save_and_disable_interrupts();
    const bool event = reverse_event;
    reverse_event = false;
    restore_interrupts(interrupts);
    return event;
}

bool photo_interrupter_triggered()
{
    uint32_t interrupts = save_and_disable_interrupts();
    const bool event = photo_event;
    photo_event = false;
    restore_interrupts(interrupts);
    return event;
}
