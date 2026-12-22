/* 实验三两道题共用同一灯效。把 TIMER_NUMBER 设为 0 或 2 分别构建。
 * 按表依次以 1000、500、125 ms 为亮/灭时长，每档闪两个完整周期。
 * 示波器接 RD0。调整 half_period_us[] 可观察其他节奏。
 */
#include "board.h"
#ifndef TIMER_NUMBER
#define TIMER_NUMBER 0
#endif
#if _XTAL_FREQ != 4000000UL
#error Timer constants below require a 4 MHz oscillator.
#endif

#if TIMER_NUMBER == 0
#define TICK_US 1024UL           /* 256 × 1:4 × 1 us */
#elif TIMER_NUMBER == 2
#define TICK_US 1000UL           /* (PR2+1) × 1:4 × 1 us */
#else
#error Select Timer0 or Timer2.
#endif

static const uint32_t half_period_us[] = {1000000UL, 500000UL, 125000UL};
static uint32_t elapsed_us;
static uint8_t stage;
static uint8_t toggles;
static uint8_t lit = 0xff;

void __interrupt() interrupt_handler(void)
{
#if TIMER_NUMBER == 0
    INTCONbits.T0IF = 0;         /* 自由运行，无需写入 TMR0 重装初值 */
#else
    PIR1bits.TMR2IF = 0;
#endif
    elapsed_us += TICK_US;
    if (elapsed_us >= half_period_us[stage]) {
        elapsed_us -= half_period_us[stage];  /* 保留余数，避免累计误差 */
        lit ^= 0xff;
        PORTD = LED_VALUE(lit);
        if (++toggles == 4) {
            toggles = 0;
            if (++stage == 3) stage = 0;
        }
    }
}

void main(void)
{
    PORTD = LED_VALUE(lit);
    TRISD = 0;
#if TIMER_NUMBER == 0
    OPTION_REG = 0x81;           /* 内部时钟，预分频器给 Timer0，1:4 */
    TMR0 = 0;
    INTCONbits.T0IF = 0;
    INTCONbits.T0IE = 1;
#else
    TMR2 = 0;
    PR2 = 249;
    T2CON = 0x05;                /* 开启，预分频 1:4，后分频 1:1 */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;
#endif
    INTCONbits.GIE = 1;
    for (;;) { }
}
