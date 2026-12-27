#include "gem.h"
#include <stdlib.h>

/* 顺序栈，后进先出。假设已有 A、B 两个快照，则 top=2，
 * data[0] 是 A，data[1] 是 B。撤销时先取回 B，再取回 A。
 * 结构体赋值会复制内部的整个二维数组，各快照互相独立。 */
int push(Stack *s, const State *value)
{
    if (s->top == HISTORY) return 0;  /* 栈满，拒绝写入越界位置 */
    s->data[s->top] = *value;
    s->top++;                         /* 写完才移动栈顶 */
    return 1;
}

int pop(Stack *s, State *out)
{
    if (s->top == 0) return 0;        /* 空栈不能再减，否则下标变为 -1 */
    s->top--;                         /* 先退到最后一个有效元素 */
    *out = s->data[s->top];           /* 直接覆盖当前局面即可完成撤销 */
    return 1;
}

int undo(Game *g)
{
    return pop(&g->history, &g->now);
}

/* 循环队列，先进先出。front 指向队首元素，rear 指向下次写入位置。
 * 取模使下标从 35 回到 0。空队和满队都可能出现 front==rear，
 * 因此另用 count 区分，36 个位置全部可用。 */
int enqueue(Queue *q, Pos p)
{
    if (q->count == CELLS) return 0;
    q->data[q->rear] = p;
    q->rear = (q->rear + 1) % CELLS;
    q->count++;
    return 1;
}

int dequeue(Queue *q, Pos *out)
{
    if (q->count == 0) return 0;
    *out = q->data[q->front];
    q->front = (q->front + 1) % CELLS;
    q->count--;
    return 1;
}

void init(Game *g, uint32_t seed)
{
    /* 课件第 5 页左图。可交换 (2,2) 和 (3,2) 形成 BBB。 */
    *g = (Game){ .now = { .cell = {
        {'R','G','Y','P','R','G'},
        {'G','Y','P','R','G','Y'},
        {'Y','B','R','B','G','P'},
        {'P','R','B','G','Y','R'},
        {'R','G','Y','P','R','G'},
        {'G','Y','P','R','G','Y'}
    }, .seed = seed } };
}

/* 同一棋盘的七组验收用例。每次都从 0 分、空撤销栈和种子 1 开始。
 * 消除后的补充顺序会影响后续匹配，所以重置时要同时恢复种子。 */
void init_showcase(Game *g)
{
    *g = (Game){ .now = { .cell = {
        {'G','B','B','P','Y','R'},
        {'B','G','P','Y','P','Y'},
        {'Y','G','R','P','R','G'},
        {'Y','Y','P','Y','Y','B'},
        {'R','B','Y','Y','B','Y'},
        {'G','B','G','B','Y','Y'}
    }, .seed = 1 } };
}

/* 从每格向右、向下各看一个长度为 3 的窗口。
 * 四连 ABCD（四格同色）被窗口 ABC、BCD 覆盖，两个中间格会重复命中。
 * 横竖交叉的中心也会重复命中，因此必须在入队前按坐标去重。
 * 全部扫描完才修改棋盘，避免先消掉横线导致纵线无法识别。 */
static Queue scan_area(const State *s, int rows, int cols)
{
    Queue q = {0};
    int seen[N][N] = {0};
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            char color = s->cell[r][c];
            if (color == '.') continue;
            for (int d = 0; d < 2; d++) {
                int dr = d, dc = 1 - d; /* d=0 向右，d=1 向下 */
                if (r + 2*dr >= rows || c + 2*dc >= cols) continue;
                if (s->cell[r+dr][c+dc] != color ||
                    s->cell[r+2*dr][c+2*dc] != color) continue;
                for (int i = 0; i < 3; i++) {
                    Pos p = {r + i*dr, c + i*dc};
                    if (!seen[p.row][p.col]) {
                        seen[p.row][p.col] = 1;
                        enqueue(&q, p); /* 每格至多一次，队长不会超过 CELLS */
                    }
                }
            }
        }
    }
    return q;
}

Queue scan(const State *s)
{
    return scan_area(s, N, N);
}

static void drop(State *s, int rows, int cols)
{
    for (int c = 0; c < cols; c++) {
        /* write 是下一个可放置宝石的位置。自底向上读，遇空只移动 read。
         * write 始终 >= read，所以写入不会破坏上方尚未读取的宝石。
         * 例如从上到下 R . G . B Y 压缩后为 . . R G B Y。 */
        int write = rows - 1;
        for (int read = rows - 1; read >= 0; read--) {
            if (s->cell[read][c] != '.') {
                s->cell[write][c] = s->cell[read][c];
                write--;
            }
        }
        /* 清掉移走后留下的旧值，才能看到顶部真实的空位。 */
        while (write >= 0) s->cell[write--][c] = '.';
    }
}

static void refill(State *s)
{
    /* 按列从左到右，每列自下而上补空，保持固定种子的生成顺序。 */
    for (int c = 0; c < N; c++) {
        for (int r = N - 1; r >= 0; r--) {
            if (s->cell[r][c] != '.') continue;
            s->seed = 1664525u * s->seed + 1013904223u;
            s->cell[r][c] = "RGYBP"[(s->seed >> 16) % 5];
        }
    }
}

void fall(State *s)
{
    drop(s, N, N);
    refill(s);
}

static int inside(Pos p, int rows, int cols)
{
    return p.row >= 0 && p.row < rows && p.col >= 0 && p.col < cols;
}

static int adjacent(Move m, int rows, int cols)
{
    /* 先检查范围再相减，行列距离之和为 1 表示两颗宝石共用一条边。 */
    if (!inside(m.a, rows, cols) || !inside(m.b, rows, cols)) return 0;
    return abs(m.a.row - m.b.row) + abs(m.a.col - m.b.col) == 1;
}

static void swap_cells(State *s, Move m)
{
    char *a = &s->cell[m.a.row][m.a.col];
    char *b = &s->cell[m.b.row][m.b.col];
    char tmp = *a;
    *a = *b;
    *b = tmp;
}

/* 每轮先清空整条队列，再统一下落，保证队中坐标始终对应扫描时的宝石。 */
static void clear_queue(State *s, Queue *q)
{
    Pos p;
    while (dequeue(q, &p)) {
        s->cell[p.row][p.col] = '.';
        s->score += GEM_POINTS;
    }
}

/* 小棋盘共用正式游戏的扫描、计分和下落逻辑。二维数组的容量为 6×6，
 * 实际范围只到 rows、cols。例如 2×3 的下落终点是第 2 行。
 * 每个用例单独复制局面，避免前一例的分数或随机补充影响下一例。 */
Result board_round(const State *s, int rows, int cols, const Move *move, BoardRound *out)
{
    *out = (BoardRound){ .swapped = *s, .cleared = *s, .fallen = *s };
    if (rows < 1 || rows > N || cols < 1 || cols > N) return BAD_POS;
    if (move) {
        if (!adjacent(*move, rows, cols)) return BAD_POS;
        /* 测交换时，初盘已有的三连不能算作本次交换的功劳。 */
        if (scan_area(s, rows, cols).count) return PRE_MATCH;
        swap_cells(&out->swapped, *move);
    }
    Queue q = scan_area(&out->swapped, rows, cols);
    if (!q.count) return NO_MATCH;
    out->count = q.count; /* 出队会改变 count，先记下本轮去重后的数量。 */
    out->cleared = out->swapped;
    clear_queue(&out->cleared, &q);
    out->fallen = out->cleared;
    drop(&out->fallen, rows, cols);
    return OK_MOVE;
}

/* 入口约定：棋盘已填满且没有现成匹配。init 和成功回合都满足它。
 * 先在副本上结算，失败时直接丢弃副本，棋盘、分数和随机状态一起回滚。 */
Result play(Game *g, Move m, Report *report)
{
    *report = (Report){0};
    if (!adjacent(m, N, N)) return BAD_POS;

    State next = g->now;
    swap_cells(&next, m);
    Queue q = scan(&next);
    if (q.count == 0) return NO_MATCH;

    Report log = {0};
    while (q.count > 0) {
        if (log.rounds == LIMIT) return ROUND_LIMIT;
        RoundFrames *frames = &log.frames[log.rounds];
        log.cleared[log.rounds] = q.count;
        clear_queue(&next, &q);
        /* 快照按值复制，只用于回放。撤销栈仍按一次交换保存一个局面。 */
        frames->after_clear = next;
        drop(&next, N, N);
        frames->after_fall = next;
        refill(&next);
        frames->after_refill = next;
        log.rounds++;
        q = scan(&next);  /* 重新扫描整盘，补充的宝石也可能产生三连 */
    }
    /* 一次交换即使引发多轮级联，也只保存一次交换前的快照。 */
    if (!push(&g->history, &g->now)) return FULL_HISTORY;
    g->now = next;
    *report = log;
    return OK_MOVE;
}

/* 扩展：用完全二叉树做走法提示。6 行各有 5 对左右邻居，
 * 6 列各有 5 对上下邻居，共 60 对。每个叶子代表一种交换。
 * 数组下标从 1 开始，内部结点 i 的左右孩子为 2*i、2*i+1。
 * 内部结点保存两个子树中胜出的走法及其首轮消除数。
 * 例：左子树最多消 3 颗，右子树最多消 5 颗，父结点就保存右侧结果。
 * 只比较确定的首轮，避免提示操作提前消耗随机数。 */
typedef struct {
    Move move;
    int count;
} Candidate;

int hint(const State *s, Move *out)
{
    enum { LEAVES = 2*N*(N-1) };
    Candidate tree[2*LEAVES];
    int leaf = LEAVES;
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            for (int d = 0; d < 2; d++) {
                Move m = {{r,c}, {r+d,c+1-d}};
                if (!inside(m.b, N, N)) continue; /* 只枚举向右、向下，避免重复 */
                State copy = *s;
                swap_cells(&copy, m);
                tree[leaf++] = (Candidate){m, scan(&copy).count};
            }
        }
    }
    /* 自底向上，相当于先求左右子树，再求父结点。平分时取左孩子。 */
    for (int i = LEAVES - 1; i >= 1; i--) {
        Candidate left = tree[2*i], right = tree[2*i+1];
        tree[i] = left.count >= right.count ? left : right;
    }
    if (!tree[1].count) return 0;
    *out = tree[1].move;
    return tree[1].count;
}
