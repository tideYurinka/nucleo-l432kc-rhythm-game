#ifndef __OLED_ROT_H__
#define __OLED_ROT_H__

#include <stdint.h>

/* Rotated screen dimensions (90° CW, vertical) */
#define ROT_WIDTH   64
#define ROT_HEIGHT  128

/* Rotation framebuffer: 128 rows x 8 bytes/row = 1024 bytes */
extern uint8_t rot_fb[128][8];

/* Drawing functions (all coordinates in rotated space) */
void ROT_DrawPoint(int16_t x, int16_t y);
void ROT_DrawRectangle(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t filled);
void ROT_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1);

/* Text functions (6x8 font in rotated space) */
void ROT_ShowChar6x8(int16_t x, int16_t y, char ch);
void ROT_ShowString6x8(int16_t x, int16_t y, const char *str);
void ROT_Printf6x8(int16_t x, int16_t y, const char *fmt, ...);

/* Framebuffer control */
void ROT_Clear(void);
void ROT_ClearArea(int16_t x, int16_t y, uint8_t w, uint8_t h);

/* Update: convert rot_fb to physical OLED_DisplayBuf and refresh */
void ROT_Update(void);

#endif
