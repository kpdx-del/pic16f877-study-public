/* 第四章实验二。RD0~RD7 -> LCD1602 的 D0~D7，RC0/RC1/RC2 -> RS/RW/EN。
 * RA0、RA1 分别接低电平有效的 K1、K2，按图 3-9-3 上拉（接线表末行误写 K1）。
 * 短按 K1 在第一行录入数字，短按 K2 在第二行录入字母；每行独立从左向右输入。
 * 按住时光标留在当前字符，约半秒后开始循环选字，松手确认；满 16 列回到行首。
 */
#include "board.h"

static void lcd_write(uint8_t data_mode, uint8_t value)
{
    PORTC = data_mode;                 /* RC1/RW 始终为 0 */
    PORTD = value;
    __delay_us(1);
    PORTC = data_mode | 0x04u;
    __delay_us(1);
    PORTC = data_mode;
    __delay_us(60);
}

static void lcd_init(void)
{
    PORTD = 0;
    PORTC = 0;
    TRISD = 0;
    TRISC = 0xF8;
    __delay_ms(50);
    lcd_write(0, 0x30);
    __delay_ms(5);
    lcd_write(0, 0x30);
    __delay_us(200);
    lcd_write(0, 0x30);
    lcd_write(0, 0x38);                /* 8 位总线、2 行、5×8 */
    lcd_write(0, 0x08);
    lcd_write(0, 0x01);
    __delay_ms(2);
    lcd_write(0, 0x06);                /* 写入后地址加 1 */
    lcd_write(0, 0x0F);                /* D=1 显示，C=1 光标，B=1 闪烁 */
}

static void move_cursor(uint8_t row, uint8_t col)
{
    lcd_write(0, (row == 0 ? 0x80u : 0xC0u) + col);
}

static uint8_t successor(uint8_t row, uint8_t value)
{
    if (row == 0)
        return value == '9' ? '0' : value + 1u;
    return value == 'Z' ? 'A' : value + 1u;
}

static void preview(uint8_t row, uint8_t col, uint8_t value)
{
    move_cursor(row, col);
    lcd_write(1, value);
    move_cursor(row, col);             /* 让闪动光标回到待确认的字符 */
}

void main(void)
{
    uint8_t col[2] = {0, 0}, value[2] = {'0', 'A'};
    ADCON1 = 0x06;
    CMCON = 0x07;
    TRISA = 0xFF;
    lcd_init();
    for (;;) {
        uint8_t key = (uint8_t)~PORTA & 0x03u;
        uint8_t row, release_ticks = 0, repeat_ticks = 50;
        if (key != 1u && key != 2u)
            continue;
        __delay_ms(20);
        if (((uint8_t)~PORTA & 0x03u) != key)
            continue;

        row = (key == 1u) ? 0 : 1;
        preview(row, col[row], value[row]);
        while (release_ticks < 3u) {
            __delay_ms(10);
            if ((PORTA & key) != 0) {  /* 连续三次采到高电平才确认释放 */
                ++release_ticks;
            } else {
                release_ticks = 0;
                if (--repeat_ticks == 0) {
                    value[row] = successor(row, value[row]);
                    preview(row, col[row], value[row]);
                    repeat_ticks = 25;
                }
            }
        }
        col[row] = (col[row] + 1u) & 15u;
        value[row] = successor(row, value[row]);
        move_cursor(row, col[row]);
    }
}
