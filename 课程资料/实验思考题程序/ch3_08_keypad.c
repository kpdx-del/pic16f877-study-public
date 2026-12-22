/* 实验八。扫描一帧显示后读一次键盘。一个完整的按下、释放周期只移位一次。
 * 最新键在最左位，之前的键依次右移；例如依次按 7、0、D，显示 d07。 */
#include "display.h"
#include "keypad.h"

void main(void)
{
    uint8_t history[8], i, held, previous = KEY_NONE;
    display_init();
    keypad_init();
    for (i = 0; i < 8; ++i) {
        history[i] = 0xFF;                 /* 空白 */
    }
    for (;;) {
        for (i = 0; i < 8; ++i) {
            display_digit(i, history[i]);
            __delay_ms(1);
        }
        PORTC = 0;
        held = keypad_held();
        if (held != KEY_NONE && previous == KEY_NONE) {
            for (i = 7; i > 0; --i) {
                history[i] = history[i - 1];
            }
            history[0] = hex_segments[held];
        }
        previous = held;
    }
}
