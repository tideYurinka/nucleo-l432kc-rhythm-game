#ifndef __AUDIO_H__
#define __AUDIO_H__

#include "main.h"

/* ---- Sound IDs ---- */
#define SOUND_PERFECT    0
#define SOUND_GOOD       1
#define SOUND_MISS       2
#define SOUND_CLEAR      3
#define SOUND_FAIL       4
#define SOUND_CLICK      5

/* ---- API ---- */
void Audio_Init(void);       /* Init DMA + start TIM7 + play self-test beep */
void Audio_Play(uint8_t id); /* Non-blocking: fill buffer, start DMA */

#endif
