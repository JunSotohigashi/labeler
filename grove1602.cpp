#include "grove1602.h"

#include "pico/stdlib.h"

namespace {
constexpr uint8_t LCD_ADDRESS = 0x3E;
constexpr uint8_t LCD_COMMAND = 0x80;
constexpr uint8_t LCD_DATA = 0x40;

void send_command(uint8_t command)
{
    uint8_t buffer[] = {LCD_COMMAND, command};
    i2c_write_blocking(GROVE1602_I2C, LCD_ADDRESS, buffer, sizeof(buffer), false);
}

void send_data(uint8_t data)
{
    uint8_t buffer[] = {LCD_DATA, data};
    i2c_write_blocking(GROVE1602_I2C, LCD_ADDRESS, buffer, sizeof(buffer), false);
}
}

void grove1602_init()
{
    sleep_ms(50);
    send_command(0x38);
    send_command(0x39);
    send_command(0x14);
    send_command(0x70);
    send_command(0x5C);
    send_command(0x6C);
    sleep_ms(200);
    send_command(0x38);
    send_command(0x0C);
    grove1602_clear();
}

void grove1602_clear()
{
    send_command(0x01);
    sleep_ms(2);
}

void grove1602_set_cursor(uint8_t column, uint8_t row)
{
    if (row > 1) {
        row = 1;
    }
    if (column > 15) {
        column = 15;
    }

    const uint8_t row_offsets[] = {0x00, 0x40};
    send_command(0x80 | (row_offsets[row] + column));
}

void grove1602_print(const char *text)
{
    while (*text != '\0') {
        send_data(static_cast<uint8_t>(*text));
        ++text;
    }
}
