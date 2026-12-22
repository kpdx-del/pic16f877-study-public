/* 实验四第 1 题。K1 经硬件消抖接 RA4/T0CKI (P14)，RD 显示二进制计数。
 * 低有效按键：下降沿对应按下，上升沿对应松开。可改分频或计数边沿。
 * T0CKI 边沿驱动硬件计数，TMR0 从 FF 回到 00 才产生溢出中断。
 * 对比 RB0/INT 的按下/松开中断见 ch3_02_extint.c。
 */
#include "board.h"
#ifndef COUNTER_DIVISOR
#define COUNTER_DIVISOR 1
#endif
#ifndef COUNT_FALLING_EDGE
#define COUNT_FALLING_EDGE 1
#endif

volatile uint8_t overflows;       /* 在调试器中观察溢出次数，按模 256 显示 */

void __interrupt() interrupt_handler(void)
{
    INTCONbits.T0IF = 0;
    ++overflows;
}

void main(void)
{
    TRISAbits.TRISA4 = 1;
    PORTD = LED_VALUE(0);
    TRISD = 0;
    /* T0CS=1 使用 RA4，T0SE 确定计数沿。PSA=1 绕过 Timer0 预分频器。 */
#if COUNTER_DIVISOR == 1
    OPTION_REG = 0xa8 | (COUNT_FALLING_EDGE << 4);
#elif COUNTER_DIVISOR == 2
    OPTION_REG = 0xa0 | (COUNT_FALLING_EDGE << 4);
#elif COUNTER_DIVISOR == 4
    OPTION_REG = 0xa1 | (COUNT_FALLING_EDGE << 4);
#else
#error Select divisor 1, 2 or 4.
#endif
    TMR0 = 0;
    INTCONbits.T0IF = 0;
    INTCONbits.T0IE = 1;
    INTCONbits.GIE = 1;
    for (;;) PORTD = LED_VALUE(TMR0);
}
