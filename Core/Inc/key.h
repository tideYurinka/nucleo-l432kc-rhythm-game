#ifndef __KEY_H__
#define __KEY_H__

#include "main.h"
#include "gpio.h"

#define KEY_COUNT				5

#define KEY1					0
#define KEY2					1
#define KEY3					2
#define KEY4					3
#define KEY5					4

#define KEY_HOLD				0x01
#define KEY_DOWN				0x02
#define KEY_UP					0x04
#define KEY_SINGLE				0x08
#define KEY_DOUBLE				0x10
#define KEY_LONG				0x20
#define KEY_REPEAT				0x40

uint8_t Key_Check(uint8_t n, uint8_t Flag);
void Key_Reset(void);
void Key_Tick(void);

#endif
