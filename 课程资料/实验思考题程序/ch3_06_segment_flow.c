/* 实验六。八位数码管 C0..C7 接 RC0..7，SA..SH 接 RD0..7。
 * 从左向右走一遍，再从右向左返回；去程每段 96 ms，回程 120 ms。 */
#include "display.h"

void main(void)
{
    uint8_t position = 0, rightward = 1, segment, frame;
    display_init();
    for (;;) {
        for (segment = 0; segment < 7; ++segment) {
            uint8_t frames = rightward ? 12 : 15;
            for (frame = 0; frame < frames; ++frame) {
                display_digit(position, (uint8_t)~(1u << segment));
                __delay_ms(1);
                PORTC = 0;                 /* 与八位扫描一致的占空比 */
                __delay_ms(7);
            }
        }
        if (position == 7) {
            rightward = 0;
        } else if (position == 0) {
            rightward = 1;
        }
        if (rightward) {
            ++position;
        } else {
            --position;
        }
    }
}
