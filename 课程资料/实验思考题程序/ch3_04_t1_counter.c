/* 实验四第 2 题。消抖后的 K1 接 RC0/T1CKI (P30)，也可接方波。
 * Timer1 在外部上升沿加 1。低有效按键按下给出低电平，松开才计数。
 * RD 显示低 8 位。可改为显示高字节，也可监看 count16 整个值。
 * 复位后先给一个下降沿，再给第一个上升沿。
 */
#include "board.h"
#define SHOW_HIGH_BYTE 0
volatile uint16_t count16;

static uint16_t read_timer1(void)
{
    uint8_t high, low;
    do {
        high = TMR1H;
        low = TMR1L;
    } while (high != TMR1H);     /* 两字节读取跨过 xxFF 时重新取样 */
    return ((uint16_t)high << 8) | low;
}

void main(void)
{
    TRISCbits.TRISC0 = 1;
    PORTD = LED_VALUE(0);
    TRISD = 0;
    T1CON = 0x02;                /* T1OSCEN=0，外部同步计数，1:1，先停表 */
    TMR1H = 0;
    TMR1L = 0;
    T1CONbits.TMR1ON = 1;
    for (;;) {
        count16 = read_timer1();
#if SHOW_HIGH_BYTE
        PORTD = LED_VALUE((uint8_t)(count16 >> 8));
#else
        PORTD = LED_VALUE((uint8_t)count16);
#endif
    }
}
