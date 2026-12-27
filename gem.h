#ifndef GEM_H
#define GEM_H
#include <stdint.h>

enum { N = 6, CELLS = N*N, HISTORY = 32, LIMIT = 64, GEM_POINTS = 10 };
typedef struct { int row, col; } Pos;
typedef struct { Pos a, b; } Move;
typedef struct {
    char cell[N][N];   /* 从左上角 (0,0) 开始，行号向下增长，空格记为 '.' */
    int64_t score;
    uint32_t seed;     /* 保存随机状态，撤销后重走同一步就能重现补充序列 */
} State;

typedef struct {
    State data[HISTORY];
    int top;           /* 栈中元素数，也是下一次入栈的下标 */
} Stack;

typedef struct {
    Pos data[CELLS];
    int front, rear, count;
} Queue;

typedef struct {
    State now;
    Stack history;
} Game;

typedef struct {
    State after_clear;
    State after_fall;
    State after_refill;
} RoundFrames;

typedef struct {
    int rounds;
    int cleared[LIMIT];  /* 顺序表，cleared[0] 是第一轮消除数量 */
    RoundFrames frames[LIMIT]; /* 与 cleared 使用相同下标，供界面逐轮回放 */
} Report;

typedef enum { OK_MOVE, BAD_POS, NO_MATCH, FULL_HISTORY, ROUND_LIMIT, PRE_MATCH } Result;

/* 独立棋盘只结算首轮，不消耗随机数。传入空指针 move 表示直接扫描。 */
typedef struct {
    State swapped, cleared, fallen;
    int count;
} BoardRound;

Result board_round(const State *s, int rows, int cols, const Move *move, BoardRound *out);

int push(Stack *s, const State *value);
int pop(Stack *s, State *out);
int enqueue(Queue *q, Pos p);
int dequeue(Queue *q, Pos *out);
void init(Game *g, uint32_t seed);
void init_showcase(Game *g);
Queue scan(const State *s);
void fall(State *s);
Result play(Game *g, Move move, Report *report);
int undo(Game *g);
int hint(const State *s, Move *out);
#endif
