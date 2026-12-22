#ifndef PIC16F877A_LAB_BOARD_H
#define PIC16F877A_LAB_BOARD_H

/* 实验箱使用 4 MHz 外部晶振，指导书指定 HS。 */
#define _XTAL_FREQ 4000000UL
#include <xc.h>
#include <stdint.h>

#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF

/* 图 3-1-1：RD 灌电流点亮独立 LED。掩码里 1 表示希望点亮。 */
#define LED_ACTIVE_LOW 1
#if LED_ACTIVE_LOW
#define LED_VALUE(mask) ((uint8_t)~(uint8_t)(mask))
#else
#define LED_VALUE(mask) ((uint8_t)(mask))
#endif

#endif
