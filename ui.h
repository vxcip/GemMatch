#ifndef GEM_UI_H
#define GEM_UI_H

#ifdef __cplusplus
extern "C" {
#endif
#include "gem.h"
#include <wchar.h>

/* 逻辑像素，渲染与命中测试使用同一套坐标。 */
enum { VIEW_W=1120, VIEW_H=740, GRID_X=143, GRID_Y=100, TILE=86 };
typedef struct { int x, y, w, h; } Box;
typedef enum {
    NONE, CLASSIC, SHOWCASE, HINT, UNDO, RESTART, DEMO, PREV, NEXT,
    TO_MENU, MENU_PLAY, MENU_RULES, MENU_QUIT, RULES_BACK, BUTTON_END
} Button;
typedef enum { PAGE_BOARD, PAGE_MENU, PAGE_RULES, PAGE_QUIT } Page;
extern const Box ui_buttons[BUTTON_END];
typedef enum { IDLE, SELECTED, SWAP, ROLLBACK, CLEARING, DROPPING, REFILLING } Phase;
typedef enum {
    GUIDE, CHOSEN, RESELECTED, ADVICE, REJECTED, FINISHED, UNDONE,
    NO_MOVES, STACK_FULL, TOO_MANY_ROUNDS, INVALID_MOVE
} Notice;

typedef struct {
    Game game;
    Report log;        /* play 一次结算，界面按轮读取，不能再次抽取随机数。 */
    State before;
    Move move, advice;
    int best_count, chains[HISTORY+1];
    Phase phase;
    int elapsed, round;
    Notice notice;
    Button mode, pressed;
    Pos selected, hover, cursor, down;
    int keyboard;
    Button hot;
    Page page;
    Button menuFocus;
    int resume, previewMs;
    /* 第四版新增：独立棋盘预设 A01-A10 的演示状态。 */
    int demo, demoRows, demoCols, demoScanOnly, demoCount, demoScore, demoSteps;
    State demoStart;
    BoardRound demoRound;
} UI;

typedef struct {
    char color;
    float row, col, scale;  /* 动画中允许非整数或负行号 */
    float burst;           /* 0 表示正常，(0,1] 表示消除的进度 */
} Jewel;
typedef struct {
    Jewel pieces[CELLS];
    int count, steps, chain;
    int64_t score;
} Frame;

void ui_init(UI *ui, Button mode);
void ui_start(UI *ui);
void ui_back(UI *ui);
int ui_busy(const UI *ui);
int ui_animating(const UI *ui);
enum { PREVIEW_SWAP_MS=360, PREVIEW_END_MS=950 };
int ui_enabled(const UI *ui, Button button);
int ui_inside(Pos p);
int ui_equal(Pos a, Pos b);
void ui_action(UI *ui, Button button);
void ui_select(UI *ui, Pos p);
void ui_cancel(UI *ui);
void ui_hover(UI *ui, int x, int y);
void ui_press(UI *ui, int x, int y);
void ui_release(UI *ui, int x, int y);
void ui_unpress(UI *ui);
void ui_key(UI *ui, int dr, int dc);
void ui_advance(UI *ui, int milliseconds);
void ui_frame(const UI *ui, Frame *frame);
const wchar_t *ui_demo_name(const UI *ui);

#ifdef __cplusplus
}
#endif
#endif
