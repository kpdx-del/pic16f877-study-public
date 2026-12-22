/* 实验一：按指导书 C 例程的左右往返顺序，每次只亮一只 LED。
 * 原例程的 PORTD 观察值（十六进制，转向处只出现一次）
 * 左移 01 02 04 08 10 20 40 80；右移 40 20 10 08 04 02 01。
 * 本版按低有效电路取反输出，左移写 FE FD FB F7 EF DF BF 7F。
 */
#include "board.h"

void main(void)
{
    uint8_t lit = 1;
    uint8_t toward_rd7 = 1;

    PORTD = LED_VALUE(lit);
    TRISD = 0x00;
    for (;;) {
        PORTD = LED_VALUE(lit);
        __delay_ms(200);
        if (lit == 0x80) toward_rd7 = 0;
        if (lit == 0x01) toward_rd7 = 1;
        if (toward_rd7) lit <<= 1;
        else lit >>= 1;
    }
}
