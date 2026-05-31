#include "audio.h"
#include "dac.h"
#include "tim.h"       /* CubeMX htim7 extern */
#include <math.h>

/* ---- Audio timing ---- */
#define SAMPLE_RATE         16000       /* Hz */
#define AUDIO_BUF_SIZE      3200        /* 200ms max @ 16kHz */

/* ---- Tone definitions ---- */
#define PERFECT_FREQ1       660         /* E5→A5 rising, short */
#define PERFECT_DUR1_MS     30
#define PERFECT_FREQ2       880
#define PERFECT_DUR2_MS     50
#define GOOD_FREQ           440         /* A4 – beep */
#define GOOD_DURATION_MS    80
#define MISS_FREQ           350         /* two short beeps with gap, like Good but lower */
#define MISS_DUR_MS         25
#define MISS_GAP_MS         18
/* UI feedback */
#define CLICK_FREQ          1200        /* short blip for key press */
#define CLICK_DURATION_MS   12
/* Result jingles */
#define CLEAR_FREQ1         523         /* C5–E5–G5 ascending */
#define CLEAR_DUR1_MS       80
#define CLEAR_FREQ2         660
#define CLEAR_DUR2_MS       80
#define CLEAR_FREQ3         784
#define CLEAR_DUR3_MS       120
#define FAIL_FREQ1          220         /* low descending double-buzz */
#define FAIL_DUR1_MS        40
#define FAIL_FREQ2          165
#define FAIL_DUR2_MS        50

/* ---- DMA buffer (halfword = 12-bit right-aligned DAC data) ---- */
static uint16_t audio_buf[AUDIO_BUF_SIZE];
static uint16_t audio_samples;          /* how many samples in current play */

/* ---- Internal helpers ---- */

/* Fill audio_buf[] from the start */
static void Audio_FillTone(uint16_t freq, uint16_t dur_ms, uint8_t square)
{
    uint16_t i;
    float t;
    uint16_t val;

    audio_samples = (dur_ms * SAMPLE_RATE) / 1000;
    if (audio_samples > AUDIO_BUF_SIZE)
        audio_samples = AUDIO_BUF_SIZE;

    for (i = 0; i < audio_samples; i++)
    {
        t = (float)i / (float)SAMPLE_RATE;
        if (square)
        {
            float phase = fmodf((float)freq * t, 1.0f);
            val = (phase < 0.5f) ? 2048 + 2047 : 2047;
        }
        else
        {
            val = (uint16_t)(2048.0f + 2047.0f * sinf(6.283185307f * (float)freq * t));
        }
        if (val > 4095) val = 4095;
        audio_buf[i] = val;
    }
}

/* Append a tone after existing data (used for multi-segment sounds) */
static void Audio_AppendTone(uint16_t freq, uint16_t dur_ms, uint8_t square)
{
    uint16_t start = audio_samples;
    uint16_t count = (dur_ms * SAMPLE_RATE) / 1000;
    uint16_t i;
    float t;
    uint16_t val;

    if (start + count > AUDIO_BUF_SIZE)
        count = AUDIO_BUF_SIZE - start;

    for (i = 0; i < count; i++)
    {
        t = (float)i / (float)SAMPLE_RATE;
        if (square)
        {
            float phase = fmodf((float)freq * t, 1.0f);
            val = (phase < 0.5f) ? 2048 + 2047 : 2047;
        }
        else
        {
            val = (uint16_t)(2048.0f + 2047.0f * sinf(6.283185307f * (float)freq * t));
        }
        if (val > 4095) val = 4095;
        audio_buf[start + i] = val;
    }
    audio_samples += count;
}

/* Append silence (DAC center = 2048) */
static void Audio_AppendSilence(uint16_t dur_ms)
{
    uint16_t start = audio_samples;
    uint16_t count = (dur_ms * SAMPLE_RATE) / 1000;
    uint16_t i;

    if (start + count > AUDIO_BUF_SIZE)
        count = AUDIO_BUF_SIZE - start;

    for (i = 0; i < count; i++)
        audio_buf[start + i] = 2048;

    audio_samples += count;
}

/* DMA transfer-complete callback */
void HAL_DAC_ConvCpltCallbackCh1(DAC_HandleTypeDef *hdac)
{
    (void)hdac;
    HAL_DAC_Stop_DMA(&hdac1, DAC_CHANNEL_1);
}

/* ---- Self-test: ascending tone sequence (blocking, before main loop) ---- */
static void Audio_BootTest(void)
{
    /* 440Hz 60ms → 660Hz 60ms → 880Hz 100ms */
    Audio_FillTone(440, 60, 0);
    HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_1,
                      (uint32_t *)audio_buf, audio_samples, DAC_ALIGN_12B_R);
    HAL_Delay(80);

    Audio_FillTone(660, 60, 0);
    HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_1,
                      (uint32_t *)audio_buf, audio_samples, DAC_ALIGN_12B_R);
    HAL_Delay(80);

    Audio_FillTone(880, 100, 0);
    HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_1,
                      (uint32_t *)audio_buf, audio_samples, DAC_ALIGN_12B_R);
    HAL_Delay(130);
}

/* ---- API ---- */

/* Start TIM7 and play self-test beep (CubeMX already inits TIM7+DAC+DMA) */
void Audio_Init(void)
{
    HAL_TIM_Base_Start(&htim7);
    Audio_BootTest();
}

/* Non-blocking audio play: fill buffer & start DMA transfer */
void Audio_Play(uint8_t id)
{
    if (hdac1.State == HAL_DAC_STATE_BUSY)
    {
        /* Previous sound still playing — stop it before starting new one */
        HAL_DAC_Stop_DMA(&hdac1, DAC_CHANNEL_1);
    }

    switch (id)
    {
    case SOUND_PERFECT:
        Audio_FillTone(PERFECT_FREQ1, PERFECT_DUR1_MS, 0);
        Audio_AppendTone(PERFECT_FREQ2, PERFECT_DUR2_MS, 0);
        break;
    case SOUND_GOOD:
        Audio_FillTone(GOOD_FREQ, GOOD_DURATION_MS, 0);
        break;
    case SOUND_MISS:
        Audio_FillTone(MISS_FREQ, MISS_DUR_MS, 0);
        Audio_AppendSilence(MISS_GAP_MS);
        Audio_AppendTone(MISS_FREQ, MISS_DUR_MS, 0);
        break;
    case SOUND_CLEAR:
        Audio_FillTone(CLEAR_FREQ1, CLEAR_DUR1_MS, 0);
        Audio_AppendTone(CLEAR_FREQ2, CLEAR_DUR2_MS, 0);
        Audio_AppendTone(CLEAR_FREQ3, CLEAR_DUR3_MS, 0);
        break;
    case SOUND_FAIL:
        Audio_FillTone(FAIL_FREQ1, FAIL_DUR1_MS, 1);
        Audio_AppendTone(FAIL_FREQ2, FAIL_DUR2_MS, 1);
        break;
    case SOUND_CLICK:
        Audio_FillTone(CLICK_FREQ, CLICK_DURATION_MS, 0);
        break;
    }

    /* Output buffer via DMA — TIM7 TRGO drives each sample to DAC */
    HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_1,
                      (uint32_t *)audio_buf, audio_samples,
                      DAC_ALIGN_12B_R);
}
