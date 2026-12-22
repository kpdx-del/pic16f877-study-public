#ifndef LAB_DISPLAY_H
#define LAB_DISPLAY_H

#include "board.h"

/* 共阳数码管。RD0..RD7 接 a..g、dp，RC0 接最左位。 */
static inline void display_init(void)
{
    PORTC = 0;
    PORTD = 0xFF;
    TRISD = 0;
    TRISC = 0;
}

static inline void display_digit(uint8_t position, uint8_t segments)
{
    PORTC = 0;                         /* 先关旧位，再换段码，消除重影 */
    PORTD = segments;
    PORTC = (uint8_t)(1u << position);
}

static const uint8_t hex_segments[16] = {
    0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8,
    0x80, 0x90, 0x88, 0x83, 0xC6, 0xA1, 0x86, 0x8E
};

#endif
