#ifndef __LED_H__
#define __LED_H__

#include "main.h"
#include "gpio.h"

#define LED_COUNT		4

#define LED_PERFECT_IDX	0
#define LED_MISS_IDX	1
#define LD3_IDX			2
#define LED_GOOD_IDX	3

void LED_Blink(uint8_t n);
void LED_Tick(void);

#endif
