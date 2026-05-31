#include "game.h"
#include "oled_rot.h"
#include "led.h"
#include "audio.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ==================== Global State ==================== */

Note_t notes[MAX_NOTES];
uint16_t total_notes = 0;
uint16_t judged_count = 0;

GameState_t game_state = GAME_INIT;
uint8_t game_failed = 0;

/* Result counters */
uint32_t game_score = 0;
uint32_t game_combo = 0;
uint32_t game_max_combo = 0;
uint32_t game_perfect_count = 0;
uint32_t game_good_count = 0;
uint32_t game_miss_count = 0;

/* Private state */
static uint8_t  consecutive_miss = 0;
static uint32_t last_judge_tick = 0;
static uint8_t  last_judge_result = JUDGE_NONE;  /* for feedback text */

/* ==================== Combo Multiplier ==================== */

static float GetComboMult(uint32_t combo)
{
    if (combo < 10)  return 1.0f;
    if (combo < 30)  return 1.5f;
    if (combo < 60)  return 2.0f;
    if (combo < 100) return 2.5f;
    return 3.0f;
}

/* ==================== Note Generation ==================== */

void Game_Init(void)
{
    uint16_t i;
    int8_t  lane;
    float   px_per_ms;
    uint32_t fall_ms;
    uint32_t interval_ms;
    uint32_t current_time;
    uint8_t  diff_factor[3] = {4, 2, 1};  /* Quarter, Eighth, 16th */
    
    /* Clear all notes */
    memset(notes, 0, sizeof(notes));
    
    /* Calculate timing */
    px_per_ms = g_speed * SPEED_SCALE;
    fall_ms = (uint32_t)(FALL_DISTANCE / px_per_ms);
    interval_ms = (60000UL / g_bpm) * diff_factor[g_difficulty];
    
    /* Seed random (simple LCG for embedded) */
    srand(HAL_GetTick());
    
    /* Reset game counters */
    game_score = 0;
    game_combo = 0;
    game_max_combo = 0;
    game_perfect_count = 0;
    game_good_count = 0;
    game_miss_count = 0;
    judged_count = 0;
    consecutive_miss = 0;
    game_failed = 0;
    last_judge_result = JUDGE_NONE;
    
    /* Generate notes */
    current_time = fall_ms + 500;  /* 500ms delay before first note */
    
    for (i = 0; i < g_note_count && i < MAX_NOTES; )
    {
        lane = rand() % 4;
        
        notes[i].lane = lane;
        notes[i].active = 1;
        notes[i].target_tick = HAL_GetTick() + current_time;
        notes[i].y = (float)(GetJudgeLineY() - FALL_DISTANCE);
        notes[i].judged = JUDGE_NONE;
        i++;
        
        /* Multi-note chance (purely random lanes) */
        if (g_multi_note && (rand() % 100) < MULTI_NOTE_PROB && i < g_note_count && i < MAX_NOTES)
        {
            uint8_t lanes[] = {0, 1, 2, 3};
            uint8_t j, swap, cnt;
            
            /* Fisher-Yates shuffle to randomize lane order */
            for (j = 0; j < 4; j++)
            {
                uint8_t r = j + (rand() % (4 - j));
                swap = lanes[j]; lanes[j] = lanes[r]; lanes[r] = swap;
            }
            
            /* Pick 2 random lanes (no duplicates) */
            cnt = 2;
            if ((rand() % 100) < 30 && i + 1 < g_note_count && i + 1 < MAX_NOTES)
                cnt = 3;  /* 3-note chord */
            
            for (j = 1; j < cnt && i < g_note_count && i < MAX_NOTES; j++)
            {
                notes[i].lane = lanes[j];
                notes[i].active = 1;
                notes[i].target_tick = HAL_GetTick() + current_time;
                notes[i].y = (float)(GetJudgeLineY() - FALL_DISTANCE);
                notes[i].judged = JUDGE_NONE;
                i++;
            }
        }
        
        current_time += interval_ms;
    }
    
    total_notes = i;
    game_state = GAME_PLAY;
}

/* ==================== Game Update ==================== */

static void AutoMiss(Note_t *note)
{
    note->judged = JUDGE_MISS;
    note->active = 0;
    game_miss_count++;
    judged_count++;
    consecutive_miss++;
    game_combo = 0;
    LED_Blink(LED_MISS_IDX);
    last_judge_tick = HAL_GetTick();
    last_judge_result = JUDGE_MISS;
}

void Game_Update(int32_t dt)
{
    (void)dt;
    uint16_t i;
    float px_per_ms = g_speed * SPEED_SCALE;
    int32_t time_diff;
    
    for (i = 0; i < total_notes; i++)
    {
        if (!notes[i].active || notes[i].judged != JUDGE_NONE)
            continue;
        
        time_diff = (int32_t)(notes[i].target_tick - HAL_GetTick());
        notes[i].y = (float)GetJudgeLineY() - (float)time_diff * px_per_ms;
        
        /* Auto-miss: note has passed below the border line */
        if (notes[i].y > (float)(GetBorderLineY() + NOTE_HEIGHT))
        {
            AutoMiss(&notes[i]);
        }
    }
    
    /* Check win/lose conditions */
    if (consecutive_miss >= MAX_CONSECUTIVE_MISS)
    {
        game_failed = 1;
        game_state = GAME_RESULT;
    }
    else if (judged_count >= total_notes)
    {
        game_state = GAME_RESULT;
    }
}

/* ==================== Key Judgment (Position-based) ==================== */

void Game_Judge(uint8_t lane)
{
    uint16_t i;
    int16_t  best_index = -1;
    float    best_dist = 9999.0f;
    float    dist;
    
    /* Find the unjudged note on this lane closest to the judge line */
    for (i = 0; i < total_notes; i++)
    {
        if (notes[i].lane != lane) continue;
        if (!notes[i].active) continue;
        if (notes[i].judged != JUDGE_NONE) continue;
        
        dist = notes[i].y - (float)GetJudgeLineY();
        if (dist < 0.0f) dist = -dist;
        
        if (dist < best_dist)
        {
            best_dist = dist;
            best_index = i;
        }
    }
    
    if (best_index < 0)
    {
        /* No note to judge on this lane */
        return;
    }
    
    Note_t *note = &notes[best_index];
    
    if (best_dist <= (float)GetJudgePerfectDist())
    {
        note->judged = JUDGE_PERFECT;
        note->active = 0;
        game_perfect_count++;
        game_combo++;
        if (game_combo > game_max_combo) game_max_combo = game_combo;
        game_score += (uint32_t)(300.0f * GetComboMult(game_combo));
        consecutive_miss = 0;
        LED_Blink(LED_PERFECT_IDX);
        last_judge_result = JUDGE_PERFECT;
        Audio_Play(SOUND_PERFECT);
    }
    else if (best_dist <= (float)GetJudgeGoodDist())
    {
        note->judged = JUDGE_GOOD;
        note->active = 0;
        game_good_count++;
        game_combo++;
        if (game_combo > game_max_combo) game_max_combo = game_combo;
        game_score += (uint32_t)(100.0f * GetComboMult(game_combo));
        consecutive_miss = 0;
        LED_Blink(LED_GOOD_IDX);
        last_judge_result = JUDGE_GOOD;
        Audio_Play(SOUND_GOOD);
    }
    else
    {
        note->judged = JUDGE_MISS;
        note->active = 0;
        game_miss_count++;
        game_combo = 0;
        consecutive_miss++;
        LED_Blink(LED_MISS_IDX);
        last_judge_result = JUDGE_MISS;
        Audio_Play(SOUND_MISS);
    }
    
    judged_count++;
    last_judge_tick = HAL_GetTick();
}

uint8_t Game_IsFinished(void)
{
    return (game_state == GAME_RESULT);
}

/* ==================== Game Render ==================== */

void Game_Render(void)
{
    uint16_t i;
    float combo_mult;
    int16_t ny;
    
    ROT_Clear();
    
    /* ---- Header (y=0..23) ---- */
    /* Row 0: Score */
    ROT_Printf6x8(0, 0, "Sc:%lu", (unsigned long)game_score);
    
    /* Row 1: Combo + Multiplier */
    combo_mult = GetComboMult(game_combo);
    ROT_Printf6x8(0, 8, "Cb:%lux%.1f", (unsigned long)game_combo, (double)combo_mult);
    
    /* Row 2: BPM + remaining notes */
    ROT_Printf6x8(0, 16, "B%d N%d", g_bpm, total_notes - judged_count);
    
    /* ---- Lane separators (vertical lines) ---- */
    ROT_DrawLine(0,  NOTE_AREA_TOP, 0,  103);
    ROT_DrawLine(16, NOTE_AREA_TOP, 16, 103);
    ROT_DrawLine(32, NOTE_AREA_TOP, 32, 103);
    ROT_DrawLine(48, NOTE_AREA_TOP, 48, 103);
    ROT_DrawLine(63, NOTE_AREA_TOP, 63, 103);
    
    /* ---- Judge zone: upper=judge line, lower=border line ---- */
    ROT_DrawLine(0, GetJudgeLineY(),  63, GetJudgeLineY());     /* judge line */
    ROT_DrawLine(0, GetBorderLineY(), 63, GetBorderLineY());    /* border  */
    
    /* ---- Notes ---- */
    for (i = 0; i < total_notes; i++)
    {
        if (!notes[i].active || notes[i].judged != JUDGE_NONE)
            continue;
        
        ny = (int16_t)notes[i].y - NOTE_HEIGHT / 2;
        if (ny > -NOTE_HEIGHT && ny < ROT_HEIGHT)
        {
            ROT_DrawRectangle(LANE_X(notes[i].lane) + 1, ny, NOTE_WIDTH, NOTE_HEIGHT, 1);
        }
    }
    
    /* ---- Judge Feedback Text ---- */
    if (last_judge_result != JUDGE_NONE)
    {
        uint32_t elapsed = HAL_GetTick() - last_judge_tick;
        if (elapsed < MAX_JUDGE_TEXT_TICKS)
        {
            if (last_judge_result == JUDGE_PERFECT)
                ROT_ShowString6x8(12, 112, "Perfect!");
            else if (last_judge_result == JUDGE_GOOD)
                ROT_ShowString6x8(16, 112, "Good");
            else
                ROT_ShowString6x8(16, 112, "Miss");
        }
        else
        {
            last_judge_result = JUDGE_NONE;
        }
    }
    
    ROT_Update();
}

/* ==================== Result Screen ==================== */

void Game_DrawResult(void)
{
    float accuracy;
    const char *rating;
    
    ROT_Clear();
    
    /* Title */
    if (game_failed)
        ROT_ShowString6x8(0, 0, "== FAILED ==");
    else
        ROT_ShowString6x8(0, 0, "== CLEAR ==");
    
    /* Calculate accuracy and rating */
    if (total_notes > 0)
    {
        accuracy = (float)(game_perfect_count * 300 + game_good_count * 100)
                   / (float)(total_notes * 300) * 100.0f;
    }
    else
    {
        accuracy = 0.0f;
    }
    
    if (accuracy >= 100.0f)       rating = "SSS";
    else if (accuracy >= 95.0f)   rating = "SS";
    else if (accuracy >= 90.0f)   rating = "S";
    else if (accuracy >= 80.0f)   rating = "A";
    else if (accuracy >= 70.0f)   rating = "B";
    else if (accuracy >= 60.0f)   rating = "C";
    else                          rating = "D";
    
    /* Rating (centered, large via spacing) */
    ROT_ShowString6x8(8, 12, rating);
    
    /* Score */
    ROT_Printf6x8(0, 24, "Sc:%lu", (unsigned long)game_score);
    
    /* Stats - one per line to avoid overflow */
    ROT_Printf6x8(0, 36, "P:%lu", (unsigned long)game_perfect_count);
    ROT_Printf6x8(0, 46, "G:%lu", (unsigned long)game_good_count);
    ROT_Printf6x8(0, 56, "M:%lu", (unsigned long)game_miss_count);
    
    ROT_Printf6x8(0, 68, "Cb:%lu", (unsigned long)game_max_combo);
    ROT_Printf6x8(0, 78, "Ac:%.1f%%", (double)accuracy);
    
    /* Separator */
    ROT_DrawLine(0, 88, 63, 88);
    
    ROT_Printf6x8(0, 94, "T:%d", total_notes);
    ROT_Printf6x8(0, 104, "B:%d", g_bpm);
        
    ROT_Update();
}
