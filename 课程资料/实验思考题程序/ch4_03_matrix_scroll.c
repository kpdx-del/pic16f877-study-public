/* 第四章实验三。RD0/1/2 分别接 SHC/DS/STC。RC0~2 接 A1/B1/C1，
 * RC3~5 接 A2/B2/C2，RC6/7 接 EN1/EN2（高有效）。实验箱自带行、列驱动。
 * 复位后“华南理工大学机汽学院”从右向左移入，每字到中央停约 2 秒。
 * 全句移出后，从相反方向沿原路返回。每步移动一列，扫描持续刷新。
 */
#include "board.h"

/* 每字 16 行；bit15 对应左端，1 表示发光。字形取自 16 像素宋体。 */
static const uint16_t glyph[][16] = {
    {0},  /* 空白 */
    { /* 华 */
        0x0880, 0x0888, 0x1090, 0x30E0, 0x5180, 0x9684, 0x1084, 0x107C,
        0x1100, 0x0100, 0xFFFE, 0x0100, 0x0100, 0x0100, 0x0100, 0x0100
    },
    { /* 南 */
        0x0100, 0x0100, 0xFFFE, 0x0100, 0x0100, 0x7FFC, 0x4824, 0x4444,
        0x4FE4, 0x4104, 0x4104, 0x5FF4, 0x4104, 0x4104, 0x4114, 0x4008
    },
    { /* 理 */
        0x0000, 0x01FC, 0xFD24, 0x1124, 0x11FC, 0x1124, 0x1124, 0x7DFC,
        0x1020, 0x1020, 0x11FC, 0x1020, 0x1C20, 0xE020, 0x43FE, 0x0000
    },
    { /* 工 */
        0x0000, 0x0000, 0x7FFC, 0x0100, 0x0100, 0x0100, 0x0100, 0x0100,
        0x0100, 0x0100, 0x0100, 0x0100, 0x0100, 0xFFFE, 0x0000, 0x0000
    },
    { /* 大 */
        0x0100, 0x0100, 0x0100, 0x0100, 0x0100, 0xFFFE, 0x0100, 0x0100,
        0x0280, 0x0280, 0x0440, 0x0440, 0x0820, 0x1010, 0x2008, 0xC006
    },
    { /* 学 */
        0x2208, 0x1108, 0x1110, 0x0020, 0x7FFE, 0x4002, 0x8004, 0x1FE0,
        0x0040, 0x0180, 0xFFFE, 0x0100, 0x0100, 0x0100, 0x0500, 0x0200
    },
    { /* 机 */
        0x1000, 0x11F0, 0x1110, 0x1110, 0xFD10, 0x1110, 0x3110, 0x3910,
        0x5510, 0x5510, 0x9110, 0x1112, 0x1112, 0x1212, 0x120E, 0x1400
    },
    { /* 汽 */
        0x0100, 0x2100, 0x11FC, 0x1200, 0x8400, 0x41F8, 0x4800, 0x0800,
        0x13F8, 0x1008, 0xE008, 0x2008, 0x200A, 0x200A, 0x2006, 0x0002
    },
    { /* 院 */
        0x0040, 0x7820, 0x4BFE, 0x5202, 0x5404, 0x61F8, 0x5000, 0x4800,
        0x4BFE, 0x4890, 0x6890, 0x5090, 0x4112, 0x4112, 0x420E, 0x4400
    },
};
static const uint8_t text_strip[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 6, 9, 0};
static uint16_t frame[16];

static void shift_byte(uint8_t value)
{
    uint8_t i;
    for (i = 0; i < 8; ++i) {
        uint8_t data = (uint8_t)((value & 1u) << 1);
        PORTD = data;                  /* RD0 下降并设置 RD1 */
        PORTD = data | 1u;             /* RD0 上升，595 移入一位 */
        value >>= 1;
    }
}

/* 先送右边的列。循环结束时最后送入的 bit15 落在第一级 Q0，即最左列。
 * 8550 给选中行提供高电平；相应 595 的列输出必须为低，故按位取反。
 */
static void scan_frames(uint8_t count)
{
    while (count--) {
        uint8_t row;
        for (row = 0; row < 16; ++row) {
            uint16_t levels = (uint16_t)~frame[row];
            PORTC = 0;                 /* 禁止两个 138，换行时消影 */
            shift_byte((uint8_t)levels);
            shift_byte((uint8_t)(levels >> 8));
            PORTD = 0;
            PORTD = 4;                 /* RD2 上升，锁存两片 595 的列信号 */
            PORTD = 0;
            if (row < 8u)
                PORTC = 0x40u | row;
            else
                PORTC = (uint8_t)(0x80u | ((row - 8u) << 3));
            while (!PIR1bits.TMR2IF) {}
            PIR1bits.TMR2IF = 0;
        }
    }
    PORTC = 0;
}

static void slide(uint8_t old_char, uint8_t new_char, uint8_t left)
{
    uint8_t shift, r;
    for (shift = 1; shift < 16; ++shift) {
        for (r = 0; r < 16; ++r) {
            uint16_t a = glyph[old_char][r];
            uint16_t b = glyph[new_char][r];
            if (left)
                frame[r] = (a << shift) | (b >> (16u - shift));
            else
                frame[r] = (a >> shift) | (b << (16u - shift));
        }
        scan_frames(6);
    }
    for (r = 0; r < 16; ++r)
        frame[r] = glyph[new_char][r];
    scan_frames(156);
}

void main(void)
{
    uint8_t pos = 0, left = 1;
    PORTC = 0;
    PORTD = 0;
    TRISC = 0;
    TRISD = 0xF8;
    /* Timer2 使用 Fosc/4、1:16 预分频、1:1 后分频，每 0.8 ms 一行。 */
    PR2 = (uint8_t)(_XTAL_FREQ / 80000UL - 1UL);
    TMR2 = 0;
    PIR1bits.TMR2IF = 0;
    T2CON = 0x06;
    for (;;) {
        uint8_t next = left ? pos + 1u : pos - 1u;
        slide(text_strip[pos], text_strip[next], left);
        pos = next;
        if (pos == sizeof(text_strip) - 1u)
            left = 0;
        else if (pos == 0)
            left = 1;
    }
}
