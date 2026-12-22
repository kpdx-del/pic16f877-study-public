#ifndef LAB_KEYPAD_H
#define LAB_KEYPAD_H

#include "board.h"

enum { KEY_NONE = 0xFF, KEY_MULTIPLE = 0xFE };

static inline void keypad_init(void)
{
    ADCON1 = 0x06;                   /* RA、RE 用作数字口 */
    CMCON = 0x07;
    TRISE = 0x07;                    /* RE0..2 输入，关闭 PSP */
    TRISA = 0x3F;
    PORTA = 0;                       /* 行锁存器先写 0；靠 TRIS 选择行 */
}

/* 图 3-11-1，行 RA0..RA3，列 RA5/RE0/RE1/RE2。键盘各线有外部上拉。
 * 只将当前行拉低，其余行高阻，避免组合按键使两个输出直接相连。 */
static uint8_t keypad_scan(void)
{
    static const uint8_t caps[4][4] = {
        {7, 8, 9, 10}, {4, 5, 6, 11}, {1, 2, 3, 12}, {15, 0, 14, 13}
    };
    uint8_t row, col, columns, found = KEY_NONE;
    for (row = 0; row < 4; ++row) {
        TRISA = (uint8_t)(0x3Fu ^ (1u << row));
        __delay_us(10);
        columns = (uint8_t)(((PORTA >> 5) & 1u) | ((PORTE & 7u) << 1));
        for (col = 0; col < 4; ++col) {
            if ((columns & (1u << col)) == 0) {
                if (found != KEY_NONE) {
                    TRISA = 0x3F;
                    return KEY_MULTIPLE;
                }
                found = caps[row][col];
            }
        }
    }
    TRISA = 0x3F;
    return found;
}

/* 每约 8 ms 调用一次。连续 4 次相同（首末间约 24 ms）才确认；
 * 已确认的键一直保持，直到连续 4 次检测到整盘释放。 */
static uint8_t keypad_held(void)
{
    static uint8_t candidate = KEY_NONE, equal_count = 0, held = KEY_NONE;
    uint8_t raw = keypad_scan();
    if (raw != candidate) {
        candidate = raw;
        equal_count = 1;
    } else if (equal_count < 4) {
        ++equal_count;
    }
    if (equal_count == 4 && raw != KEY_MULTIPLE) {
        if (raw == KEY_NONE || held == KEY_NONE) {
            held = raw;
        }
    }
    return held;
}

#endif
