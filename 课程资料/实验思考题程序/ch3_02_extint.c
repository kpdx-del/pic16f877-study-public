/* RB0/INT(P00) 接低有效 K1，RD 接 8 个 LED。Timer2 每毫秒采样按键。
 * TRIGGER_ON_RELEASE=0 在按下时启动，改为 1 演示上升沿松开触发。
 * 正常时全灯亮、灭各 500 ms。有效按键启动一秒一步的流水灯，
 * 再次有效触发从头计时，距上次触发 20 秒后恢复闪烁。
 */
#include "board.h"
#define TRIGGER_ON_RELEASE 0
#define FILTER_MS 20
#if _XTAL_FREQ != 4000000UL
#error Timer2 values below require a 4 MHz oscillator.
#endif

enum key_state { ARMED, CHECK_EDGE, WAIT_RETURN };
static enum key_state key = ARMED;
static uint8_t same_level_ms;
static uint8_t previous_level = 1;
static uint16_t run_ms;
static uint16_t step_ms = 500;
static uint8_t lit = 0xff;

static void update_lights(void)
{
    if (run_ms && --run_ms == 0) {
        lit = 0xff;
        step_ms = 500;
    } else if (--step_ms == 0) {
        if (run_ms) {
            lit = lit == 0x80 ? 1 : (uint8_t)(lit << 1);
            step_ms = 1000;
        } else {
            lit ^= 0xff;
            step_ms = 500;
        }
    }
    PORTD = LED_VALUE(lit);
}

static void sample_key(void)
{
    uint8_t level;
    if (key == ARMED) return;
    level = PORTBbits.RB0;
    if (level != previous_level) same_level_ms = 0;
    previous_level = level;
    if (same_level_ms < FILTER_MS) ++same_level_ms;
    if (same_level_ms != FILTER_MS) return;

    if (level == TRIGGER_ON_RELEASE) {
        if (key == CHECK_EDGE) {
            run_ms = 20000;
            step_ms = 1000;
            lit = 1;
            PORTD = LED_VALUE(lit);
            key = WAIT_RETURN;    /* 长按期间只确认一次 */
        }
    } else {
        /* 静止电平连续 20 次：可以重新响应。清除屏蔽期间的抖动边沿。 */
        INTCONbits.INTF = 0;
        if (PORTBbits.RB0 == TRIGGER_ON_RELEASE) {
            key = CHECK_EDGE;    /* 捕获重启窗口中恰好到来的边沿 */
            same_level_ms = 0;
        } else {
            key = ARMED;
            INTCONbits.INTE = 1;
        }
    }
}

void __interrupt() interrupt_handler(void)
{
    if (INTCONbits.INTE && INTCONbits.INTF) {
        INTCONbits.INTE = 0;
        INTCONbits.INTF = 0;
        key = CHECK_EDGE;
        same_level_ms = 0;
    }
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        update_lights();
        sample_key();
    }
}

void main(void)
{
    PORTD = LED_VALUE(lit);
    TRISD = 0;
    TRISBbits.TRISB0 = 1;
    OPTION_REGbits.INTEDG = TRIGGER_ON_RELEASE;
    TMR2 = 0;
    PR2 = 249;                   /* 250 × 4 × 1 us = 1 ms */
    T2CON = 0x05;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.INTF = 0;
    INTCONbits.INTE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    for (;;) { }
}
