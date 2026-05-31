#include "oled_rot.h"
#include "oled.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* OLED_DisplayBuf is defined in oled.c, not declared in oled.h */
extern uint8_t OLED_DisplayBuf[8][128];

/* ---- Rotated framebuffer ---- */
/* rot_fb[y][x>>3]: 128 rows x 8 bytes/row.
 * Pixel (x,y) in rotated space is bit (7 - x%8) of rot_fb[y][x>>3].
 * x range: 0..63, y range: 0..127 */
uint8_t rot_fb[128][8];

/* ---- Bit-reverse lookup table (256 bytes) ---- */
/* Maps: abcd efgh -> hgfe dcba */
static const uint8_t bit_rev[256] = {
    0x00, 0x80, 0x40, 0xC0, 0x20, 0xA0, 0x60, 0xE0,
    0x10, 0x90, 0x50, 0xD0, 0x30, 0xB0, 0x70, 0xF0,
    0x08, 0x88, 0x48, 0xC8, 0x28, 0xA8, 0x68, 0xE8,
    0x18, 0x98, 0x58, 0xD8, 0x38, 0xB8, 0x78, 0xF8,
    0x04, 0x84, 0x44, 0xC4, 0x24, 0xA4, 0x64, 0xE4,
    0x14, 0x94, 0x54, 0xD4, 0x34, 0xB4, 0x74, 0xF4,
    0x0C, 0x8C, 0x4C, 0xCC, 0x2C, 0xAC, 0x6C, 0xEC,
    0x1C, 0x9C, 0x5C, 0xDC, 0x3C, 0xBC, 0x7C, 0xFC,
    0x02, 0x82, 0x42, 0xC2, 0x22, 0xA2, 0x62, 0xE2,
    0x12, 0x92, 0x52, 0xD2, 0x32, 0xB2, 0x72, 0xF2,
    0x0A, 0x8A, 0x4A, 0xCA, 0x2A, 0xAA, 0x6A, 0xEA,
    0x1A, 0x9A, 0x5A, 0xDA, 0x3A, 0xBA, 0x7A, 0xFA,
    0x06, 0x86, 0x46, 0xC6, 0x26, 0xA6, 0x66, 0xE6,
    0x16, 0x96, 0x56, 0xD6, 0x36, 0xB6, 0x76, 0xF6,
    0x0E, 0x8E, 0x4E, 0xCE, 0x2E, 0xAE, 0x6E, 0xEE,
    0x1E, 0x9E, 0x5E, 0xDE, 0x3E, 0xBE, 0x7E, 0xFE,
    0x01, 0x81, 0x41, 0xC1, 0x21, 0xA1, 0x61, 0xE1,
    0x11, 0x91, 0x51, 0xD1, 0x31, 0xB1, 0x71, 0xF1,
    0x09, 0x89, 0x49, 0xC9, 0x29, 0xA9, 0x69, 0xE9,
    0x19, 0x99, 0x59, 0xD9, 0x39, 0xB9, 0x79, 0xF9,
    0x05, 0x85, 0x45, 0xC5, 0x25, 0xA5, 0x65, 0xE5,
    0x15, 0x95, 0x55, 0xD5, 0x35, 0xB5, 0x75, 0xF5,
    0x0D, 0x8D, 0x4D, 0xCD, 0x2D, 0xAD, 0x6D, 0xED,
    0x1D, 0x9D, 0x5D, 0xDD, 0x3D, 0xBD, 0x7D, 0xFD,
    0x03, 0x83, 0x43, 0xC3, 0x23, 0xA3, 0x63, 0xE3,
    0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3,
    0x0B, 0x8B, 0x4B, 0xCB, 0x2B, 0xAB, 0x6B, 0xEB,
    0x1B, 0x9B, 0x5B, 0xDB, 0x3B, 0xBB, 0x7B, 0xFB,
    0x07, 0x87, 0x47, 0xC7, 0x27, 0xA7, 0x67, 0xE7,
    0x17, 0x97, 0x57, 0xD7, 0x37, 0xB7, 0x77, 0xF7,
    0x0F, 0x8F, 0x4F, 0xCF, 0x2F, 0xAF, 0x6F, 0xEF,
    0x1F, 0x9F, 0x5F, 0xDF, 0x3F, 0xBF, 0x7F, 0xFF,
};

/* ==================== Pixel Drawing ==================== */

void ROT_DrawPoint(int16_t x, int16_t y)
{
    if (x >= 0 && x < ROT_WIDTH && y >= 0 && y < ROT_HEIGHT)
    {
        rot_fb[y][x >> 3] |= (0x80 >> (x & 7));
    }
}

/* ==================== Rectangle Drawing ==================== */

void ROT_DrawRectangle(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t filled)
{
    if (filled)
    {
        int16_t i, j;
        int16_t end_x = x + w;
        int16_t end_y = y + h;
        if (end_x > ROT_WIDTH)  end_x = ROT_WIDTH;
        if (end_y > ROT_HEIGHT) end_y = ROT_HEIGHT;
        for (j = (y > 0 ? y : 0); j < end_y; j++)
        {
            for (i = (x > 0 ? x : 0); i < end_x; i++)
            {
                rot_fb[j][i >> 3] |= (0x80 >> (i & 7));
            }
        }
    }
    else
    {
        int16_t i;
        /* Top & bottom edges */
        for (i = x; i < x + w; i++)
        {
            ROT_DrawPoint(i, y);
            ROT_DrawPoint(i, y + h - 1);
        }
        /* Left & right edges */
        for (i = y + 1; i < y + h - 1; i++)
        {
            ROT_DrawPoint(x, i);
            ROT_DrawPoint(x + w - 1, i);
        }
    }
}

/* ==================== Line Drawing (Bresenham) ==================== */

void ROT_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int16_t dx, dy, sx, sy, err, e2;
    
    dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 > y0) ? (y0 - y1) : (y1 - y0);  /* negative for screen coords */
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx + dy;
    
    while (1)
    {
        ROT_DrawPoint(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* ==================== Text Rendering (6x8 font) ==================== */

void ROT_ShowChar6x8(int16_t x, int16_t y, char ch)
{
    if (ch < ' ' || ch > '~') return;
    
    const uint8_t *g = OLED_F6x8[(uint8_t)(ch - ' ')];
    int16_t col, row;
    
    for (col = 0; col < 6; col++)
    {
        int16_t ax = x + col;
        if (ax < 0 || ax >= ROT_WIDTH) continue;
        
        uint8_t byte = g[col];
        uint8_t mask = 0x80 >> (ax & 7);
        uint8_t idx = ax >> 3;
        
        for (row = 0; row < 8; row++)
        {
            int16_t ay = y + row;
            if (ay >= 0 && ay < ROT_HEIGHT && (byte & (1 << row)))
            {
                rot_fb[ay][idx] |= mask;
            }
        }
    }
}

void ROT_ShowString6x8(int16_t x, int16_t y, const char *str)
{
    while (*str)
    {
        ROT_ShowChar6x8(x, y, *str);
        x += 6;
        str++;
    }
}

void ROT_Printf6x8(int16_t x, int16_t y, const char *fmt, ...)
{
    char buf[32];
    va_list arg;
    va_start(arg, fmt);
    vsnprintf(buf, sizeof(buf), fmt, arg);
    va_end(arg);
    ROT_ShowString6x8(x, y, buf);
}

/* ==================== Framebuffer Control ==================== */

void ROT_Clear(void)
{
    memset(rot_fb, 0, sizeof(rot_fb));
}

void ROT_ClearArea(int16_t x, int16_t y, uint8_t w, uint8_t h)
{
    int16_t i, j;
    int16_t end_x = x + w;
    int16_t end_y = y + h;
    if (end_x > ROT_WIDTH)  end_x = ROT_WIDTH;
    if (end_y > ROT_HEIGHT) end_y = ROT_HEIGHT;
    
    for (j = (y > 0 ? y : 0); j < end_y; j++)
    {
        for (i = (x > 0 ? x : 0); i < end_x; i++)
        {
            rot_fb[j][i >> 3] &= ~(0x80 >> (i & 7));
        }
    }
}

/* ==================== Convert & Update to Physical OLED ==================== */

void ROT_Update(void)
{
    uint8_t page, col;
    
    /*
     * Mapping from rotated framebuffer to physical OLED:
     *   rotated (x_r, y_r) -> physical (x_p = 127 - y_r, y_p = x_r)
     * 
     * OLED_DisplayBuf[page][col] contains 8 vertical pixels:
     *   physical y = page*8 .. page*8+7, physical x = col
     * 
     * For physical page=p, col=c:
     *   y_r = 127 - c   (fixed for all 8 bits in this byte)
     *   x_r = p*8 .. p*8+7  (8 consecutive pixels, LSB=top bit=rot_fb MSB)
     * 
     * So: OLED_DisplayBuf[p][c] = bit_rev[ rot_fb[127-c][p] ]
     */
    for (page = 0; page < 8; page++)
    {
        for (col = 0; col < 128; col++)
        {
            OLED_DisplayBuf[page][col] = bit_rev[rot_fb[127 - col][page]];
        }
    }
    OLED_Update();
}
