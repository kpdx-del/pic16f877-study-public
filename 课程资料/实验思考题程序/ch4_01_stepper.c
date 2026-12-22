/* 第四章实验一。RC0~RC3 接实验箱电机模块 SA~SD（经 ULN2003A 驱动）。
 * RD0~RD5 接带上拉的独立按键 K1~K6，按下接地。复位时线圈断电。
 * K1 正转、K2 反转、K3 快速、K4 慢速、K5 停止并断电；
 * 增接的 K6 循环选单相四拍、双相四拍、单双相八拍。可测 RC3..RC0 的码序。
 */
#include "board.h"

static const uint8_t phase_code[] = {
    0x01, 0x03, 0x02, 0x06, 0x04, 0x0C, 0x08, 0x09
};
enum { SINGLE_PHASE, DOUBLE_PHASE, HALF_STEP };
enum { FORWARD = 1, REVERSE = 2, FAST = 4, SLOW = 8, STOP = 16, MODE = 32 };

/* 四拍取八拍表中的偶数项或奇数项。切换模式时先走到相邻的合法相位。 */
static uint8_t next_phase(uint8_t phase, uint8_t mode, uint8_t reverse)
{
    uint8_t stride = 1;
    if (mode != HALF_STEP && (phase & 1u) == mode)
        stride = 2;
    return (phase + (reverse ? 8u - stride : stride)) & 7u;
}

void main(void)
{
    uint8_t mode = SINGLE_PHASE, phase = 0, running = 0, reverse = 0;
    uint8_t delay_ms = 50, target_ms = 50, remaining = 0;
    uint8_t candidate = 0, stable = 0, repeats = 0;
    PORTC = 0;
    TRISC = 0xF0;
    TRISD = 0xFF;
    for (;;) {
        uint8_t keys, pressed = 0;
        __delay_ms(1);
        keys = (uint8_t)~PORTD & 0x3Fu;
        if (keys != candidate) {
            candidate = keys;
            repeats = 1;
        } else if (repeats < 20u && ++repeats == 20u) {
            pressed = candidate & (uint8_t)~stable;
            stable = candidate;
        }
        if (pressed & MODE)
            mode = (mode == HALF_STEP) ? SINGLE_PHASE : mode + 1u;
        if (pressed & FAST)
            target_ms = 5;
        if (pressed & SLOW)
            target_ms = 50;
        if (stable & STOP) {
            running = 0;
            PORTC = 0;
            continue;
        }
        if (pressed & (FORWARD | REVERSE)) {
            reverse = (pressed & REVERSE) != 0;
            if (!running) {
                running = 1;
                delay_ms = 50;
                remaining = 0;
            }
        }
        if (!running)
            continue;
        if (remaining == 0) {
            phase = next_phase(phase, mode, reverse);
            PORTC = phase_code[phase];
            if (delay_ms > target_ms)
                --delay_ms;
            else if (delay_ms < target_ms)
                ++delay_ms;
            remaining = delay_ms;
        }
        --remaining;
    }
}
