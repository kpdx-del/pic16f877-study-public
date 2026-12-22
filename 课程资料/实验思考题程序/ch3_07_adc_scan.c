/* 实验七。四位共阳显示：左起 C0 显示通道 0..7，C3 显示整数电压。
 * C0..3 接 RC0..3，SA..SH 接 RD0..7，参考电压 VSS/VDD = 0/5 V。
 * AN0..7 依次为 RA0, RA1, RA2, RA3, RA5, RE0, RE1, RE2。
 * 各通道接确定的 0..5 V 电压。推荐源阻抗 <=2.5 kΩ，100 kΩ 电位器可加跟随器。 */
#include "display.h"

static uint8_t sample_volts(uint8_t channel)
{
    uint16_t raw;
    ADCON0 = (uint8_t)(0x41u | ((uint16_t)channel << 3)); /* Fosc/8，TAD = 2 us */
    __delay_us(50);                             /* 切换通道后给采样电容充电 */
    ADCON0 |= 0x04u;                            /* GO/DONE 位置 1 */
    while (ADCON0 & 0x04u) {
    }
    raw = ((uint16_t)ADRESH << 8) | ADRESL;
    return (uint8_t)((5u * raw + 511u) / 1023u);
}

void main(void)
{
    uint16_t elapsed = 0;
    uint8_t channel = 0, volts;
    display_init();
    TRISA = 0x3F;
    TRISE = 0x07;
    ADCON1 = 0x80;                     /* ADFM=1，PCFG=0000，八路模拟输入 */
    volts = sample_volts(channel);
    PR2 = 249;
    TMR2 = 0;
    PIR1bits.TMR2IF = 0;
    T2CON = 0x05;                      /* 4 MHz、预分频4、后分频1，每 1 ms 置标志 */
    for (;;) {
        while (!PIR1bits.TMR2IF) {
        }
        PIR1bits.TMR2IF = 0;
        if (++elapsed == 2000u) {
            elapsed = 0;
            channel = (uint8_t)((channel + 1u) & 7u);
            volts = sample_volts(channel);
        }
        /* 每 4 ms 扫一帧，首末位占空比各 1/4，中间两位熄灭。 */
        if ((elapsed & 3u) == 0) {
            display_digit(0, hex_segments[channel]);
        } else if ((elapsed & 3u) == 3) {
            display_digit(3, hex_segments[volts]);
        } else {
            PORTC = 0;
        }
    }
}
