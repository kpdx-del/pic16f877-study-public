/* 实验五。RC2/CCP1 (P32) 接无源蜂鸣器模块的驱动输入，模块与主板共地。
 * 矩阵键盘按实验八接线。按住 1..8 弹 do..高音 do，松开停音；
 * 按 D 完整播放一次《小星星》，结束后松键便可继续弹奏。 */
#include "keypad.h"

/* Fpwm = Fosc / [4 * 16 * (PR2 + 1)]，音域 C4、D4、E4、F4、G4、A4、B4、C5。 */
static const uint8_t period[8] = {238, 212, 189, 178, 158, 141, 126, 118};

static void silence(void)
{
    CCP1CON = 0;
    PORTC = 0;
    T2CON = 0;
}

static void play_note(uint8_t key)
{
    uint16_t duty;
    silence();
    PR2 = period[key - 1];
    duty = 2u * ((uint16_t)PR2 + 1u);    /* 50%：高电平占 4*(PR2+1) 的一半 */
    CCPR1L = (uint8_t)(duty >> 2);
    CCP1CON = (uint8_t)(0x0Cu | ((duty & 3u) << 4));
    TMR2 = 0;
    T2CON = 0x06;                         /* Timer2 开启，预分频 1:16 */
}

static void play_song(void)
{
    static const uint8_t phrase[3][7] = {
        {1, 1, 5, 5, 6, 6, 5}, {4, 4, 3, 3, 2, 2, 1}, {5, 5, 4, 4, 3, 3, 2}
    };
    static const uint8_t order[6] = {0, 1, 2, 2, 0, 1};
    uint8_t line, i;
    for (line = 0; line < 6; ++line) {
        for (i = 0; i < 7; ++i) {
            play_note(phrase[order[line]][i]);
            __delay_ms(270);
            if (i == 6) {
                __delay_ms(300);         /* 每句末音延长一拍 */
            }
            silence();
            __delay_ms(30);              /* 分开相邻的同音 */
        }
    }
}

void main(void)
{
    uint8_t held, previous = KEY_NONE;
    keypad_init();
    silence();
    TRISCbits.TRISC2 = 0;
    for (;;) {
        held = keypad_held();
        if (held != previous) {
            previous = held;
            if (held >= 1 && held <= 8) {
                play_note(held);
            } else if (held == 13) {
                play_song();
            } else {
                silence();
            }
        }
        __delay_ms(8);
    }
}
