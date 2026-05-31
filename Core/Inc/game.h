#ifndef __GAME_H__
#define __GAME_H__

#include <stdint.h>

/* ---- Game Constants ---- */
#define LANE_COUNT          4
#define LANE_WIDTH          16
#define NOTE_WIDTH          14
#define NOTE_HEIGHT         8
#define LANE_X(n)           ((n) * LANE_WIDTH)

#define NOTE_AREA_TOP       24
#define JUDGE_LINE_Y        96
#define NOTE_AREA_HEIGHT    72
#define FALL_DISTANCE       88          /* total distance above screen to judge line */

/* Judgment settings (scale with difficulty: 0=Quarter,1=Eighth,2=16th) */
extern uint8_t g_difficulty;

static inline uint8_t GetJudgeOffset(void)    { return 8 + g_difficulty * 2;  }  /* line position: mild shift */
static inline uint8_t GetJudgeLineY(void)     { return JUDGE_LINE_Y - GetJudgeOffset(); }   /* upper = judge line */
static inline uint8_t GetBorderLineY(void)    { return JUDGE_LINE_Y + GetJudgeOffset(); }   /* lower = border */
static inline uint8_t GetJudgePerfectDist(void) { return 12 + g_difficulty * 4; }           /* Perfect: touching line + margin */
static inline uint8_t GetJudgeGoodDist(void)  { return 24 + g_difficulty * 4; }             /* Good: wider range */
#define MAX_CONSECUTIVE_MISS 5
#define MULTI_NOTE_PROB     20          /* 20% */

#define SPEED_SCALE         0.02f       /* speed * SCALE = px/ms fall rate */

#define MAX_NOTES           256
#define MAX_JUDGE_TEXT_TICKS 800        /* ms for judge feedback text */

/* ---- Enums ---- */
typedef enum {
    JUDGE_NONE = 0,
    JUDGE_PERFECT,
    JUDGE_GOOD,
    JUDGE_MISS
} JudgeResult_t;

typedef enum {
    GAME_INIT = 0,
    GAME_PLAY,
    GAME_RESULT
} GameState_t;

/* ---- Note Structure ---- */
typedef struct {
    uint8_t  lane;          /* 0..3 */
    uint8_t  active;        /* 1 = active */
    float    y;             /* current Y in rotated space */
    uint32_t target_tick;   /* HAL_GetTick() value when note reaches judge line */
    uint8_t  judged;        /* JudgeResult_t */
} Note_t;

/* ---- Game API ---- */
/* All timing uses HAL_GetTick() (1ms SysTick counter) */

/* note count for display: remaining unjudged notes */
extern uint16_t total_notes;           /* total notes in this game */
extern uint16_t judged_count;          /* notes already judged */

extern GameState_t game_state;
extern uint8_t game_failed;            /* 1 = failed by consecutive miss */

/* ---- Game API ---- */
void Game_Init(void);                       /* Generate notes, reset stats, enter PLAY */
void Game_Update(int32_t dt);               /* Update note positions, detect misses */
void Game_Render(void);                     /* Render game screen (rotated) */
void Game_Judge(uint8_t lane);              /* Handle key press on a lane */
void Game_DrawResult(void);                 /* Draw result screen once */
uint8_t Game_IsFinished(void);              /* Returns 1 if game ended */

/* ---- Result data (readable after GAME_RESULT) ---- */
extern uint32_t game_score;
extern uint32_t game_combo;
extern uint32_t game_max_combo;
extern uint32_t game_perfect_count;
extern uint32_t game_good_count;
extern uint32_t game_miss_count;

/* ---- Game settings (extern, defined in main.c) ---- */
extern float    g_speed;
extern uint8_t  g_difficulty;
extern uint8_t  g_multi_note;
extern uint16_t g_bpm;
extern uint16_t g_note_count;

#endif
