#include "led.h"

#define LED_BLINK_TIME		100		/* 闪烁 100ms */

static uint16_t LED_Time[LED_COUNT];

/* LED 引脚输出控制 */
static void LED_Write(uint8_t n, uint8_t state)
{
	GPIO_PinState s = state ? GPIO_PIN_RESET : GPIO_PIN_SET;	/* 低电平亮 */
	switch (n)
	{
		case LED_PERFECT_IDX:
			HAL_GPIO_WritePin(LED_PERFECT_GPIO_Port, LED_PERFECT_Pin, s);
			break;
		case LED_MISS_IDX:
			HAL_GPIO_WritePin(LED_MISS_GPIO_Port, LED_MISS_Pin, s);
			break;
		case LD3_IDX:
			HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, s);
			break;
		case LED_GOOD_IDX:
			HAL_GPIO_WritePin(LED_GOOD_GPIO_Port, LED_GOOD_Pin, s);
			break;
	}
}

/* 调用一次, LED 亮 100ms 后自动熄灭 */
void LED_Blink(uint8_t n)
{
	if (n >= LED_COUNT) return;
	LED_Write(n, 1);				/* 亮 */
	LED_Time[n] = LED_BLINK_TIME;	/* 开始倒计时 */
}

/* 由 TIM6 ISR 每 1ms 调用一次 */
void LED_Tick(void)
{
	uint8_t i;
	for (i = 0; i < LED_COUNT; i++)
	{
		if (LED_Time[i] > 0)
		{
			LED_Time[i]--;
			if (LED_Time[i] == 0)
			{
				LED_Write(i, 0);	/* 灭 */
			}
		}
	}
}
