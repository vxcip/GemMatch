#include "gem.h"
#include "boards.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* 即使编译时定义了 NDEBUG，检查依然会运行。失败时给出行号和表达式。 */
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); \
    exit(EXIT_FAILURE); \
} } while (0)

static const Move example = {{2,2},{3,2}};

static int same(const State *a, const State *b)
{
    /* 只比较有意义的成员，避免结构体对齐填充字节影响结果。 */
    return a->score == b->score && a->seed == b->seed &&
           memcmp(a->cell, b->cell, sizeof a->cell) == 0;
}

static void invalid(void)
{
    Game g;
    Report log;
    init(&g, 1);
    State before = g.now;
    Move cases[] = {
        {{0,0},{0,1}}, {{5,5},{5,4}}, {{0,0},{1,0}}, {{5,5},{4,5}},
        {{0,0},{0,0}}, {{1,1},{2,2}}, {{0,0},{0,2}},
        {{-1,0},{0,0}}, {{0,-1},{0,0}}, {{5,5},{6,5}}, {{5,5},{5,6}}
    };
    for (int i = 0; i < 11; i++) {
        CHECK(play(&g, cases[i], &log) == (i < 4 ? NO_MATCH : BAD_POS));
        CHECK(same(&before, &g.now) && g.history.top == 0 && log.rounds == 0);
    }
    puts("PASS invalid moves and four edges");
}

static void cross(void)
{
    /* 将第 3 行的中间 G 与右侧 R 对换，横竖两条三连共享中心。 */
    Game g = { .now = { .cell = {
        {'G','Y','B','P','G','Y'},
        {'Y','B','R','G','Y','B'},
        {'R','R','G','R','Y','P'},
        {'P','G','R','Y','B','P'},
        {'G','Y','B','P','G','Y'},
        {'Y','B','P','G','Y','B'}
    }, .seed = 1 } };
    Report log;
    CHECK(scan(&g.now).count == 0);
    CHECK(play(&g, (Move){{2,2},{2,3}}, &log) == OK_MOVE);
    CHECK(log.cleared[0] == 5);
    CHECK(g.now.score == 50 && log.rounds == 1);
    puts("PASS cross: 5 unique gems, 50 points");
}

static void replay(uint32_t seed, int rounds, const char expected[N][N])
{
    Game g;
    Report log;
    init(&g, seed);
    State before = g.now;
    CHECK(play(&g, example, &log) == OK_MOVE);
    CHECK(log.rounds == rounds && g.now.score == 30*rounds);
    for (int i = 0; i < rounds; i++) CHECK(log.cleared[i] == 3);
    /* 首轮第 3 行 B B B 消失后，第 2 列的 G、Y 依次落入第 2、3 行。
     * 逐轮检查下落期间没有提前取随机数，补充后再核对下一轮匹配数。 */
    CHECK(memcmp(log.frames[0].after_clear.cell[2], "Y...GP", N) == 0);
    CHECK(memcmp(log.frames[0].after_fall.cell[0], "R...RG", N) == 0);
    CHECK(memcmp(log.frames[0].after_fall.cell[1], "GGYPGY", N) == 0);
    CHECK(memcmp(log.frames[0].after_fall.cell[2], "YYPRGP", N) == 0);
    for (int i = 0; i < rounds; i++) {
        const RoundFrames *frame = &log.frames[i];
        CHECK(frame->after_clear.score == 30 * (i + 1));
        CHECK(frame->after_clear.seed == frame->after_fall.seed);
        CHECK(frame->after_fall.score == frame->after_refill.score);
        CHECK(!memchr(frame->after_refill.cell, '.', sizeof frame->after_refill.cell));
        CHECK(scan(&frame->after_refill).count == (i + 1 < rounds ? 3 : 0));
    }
    CHECK(same(&log.frames[rounds - 1].after_refill, &g.now));
    /* 逐格核对，包括顶部新生成的宝石。再检查没有残留匹配和空洞。 */
    CHECK(memcmp(g.now.cell, expected, sizeof g.now.cell) == 0);
    CHECK(scan(&g.now).count == 0 && g.history.top == 1);
    CHECK(!memchr(g.now.cell, '.', sizeof g.now.cell));
    State after = g.now;
    CHECK(undo(&g) && same(&before, &g.now));
    CHECK(!undo(&g));
    CHECK(play(&g, example, &log) == OK_MOVE && same(&after, &g.now));
    printf("PASS seed %u: %d rounds, %d points, undo and replay\n",
           (unsigned)seed, rounds, 30*rounds);
}

static void structures(void)
{
    Stack stack = {0};
    State state = {0};
    for (int i = 0; i < HISTORY; i++) {
        state.score = i;
        CHECK(push(&stack, &state));
    }
    CHECK(!push(&stack, &state));
    for (int i = HISTORY - 1; i >= 0; i--) {
        CHECK(pop(&stack, &state) && state.score == i);
    }
    CHECK(!pop(&stack, &state));
    puts("PASS stack: LIFO, full, empty");

    State board;
    memset(board.cell, 'R', sizeof board.cell);
    Queue q = scan(&board); /* 全盘同色：每格都被横竖窗口覆盖，仍然只有 36 格 */
    Pos p = {0};
    CHECK(q.count == CELLS && !enqueue(&q, p));
    CHECK(dequeue(&q, &p) && p.row == 0 && p.col == 0);
    CHECK(enqueue(&q, p));  /* 复用刚刚释放的下标 0，该元素现在排在队尾 */
    int seen[N][N] = {0};
    for (int i = 0; i < CELLS; i++) {
        CHECK(dequeue(&q, &p));
        CHECK(p.row >= 0 && p.row < N && p.col >= 0 && p.col < N);
        CHECK(!seen[p.row][p.col]);
        seen[p.row][p.col] = 1;
    }
    CHECK(p.row == 0 && p.col == 0 && !dequeue(&q, &p));
    puts("PASS circular queue: FIFO, wrap, full board, empty");
}

static void extra(void)
{
    State s = {0};
    memset(s.cell, '.', sizeof s.cell);
    for (int i = 0; i < N; i++) {
        s.cell[i][N-1] = 'B';
        CHECK(scan(&s).count == (i < 2 ? 0 : i+1));
    }
    puts("PASS vertical runs of 3 to 6 on last column");

    Game g;
    Report log;
    init(&g, 142);
    State before = g.now;
    for (int i = 0; i < HISTORY; i++) CHECK(push(&g.history, &before));
    CHECK(play(&g, example, &log) == FULL_HISTORY);
    CHECK(same(&before, &g.now) && log.rounds == 0 && g.history.top == HISTORY);
    CHECK(undo(&g) && play(&g, example, &log) == OK_MOVE);
    CHECK(log.rounds == 3 && g.now.score == 90);
    puts("PASS full history: rollback and retry");
}

static void advice(void)
{
    Game g;
    init(&g, 1);
    State before = g.now;
    Move best;
    int count = hint(&g.now, &best);
    CHECK(count >= 3 && same(&before, &g.now));
    /* 用完整回合接口逐一试走，独立检查树根是否取得首轮最大值。 */
    int maximum = 0;
    Report log;
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            for (int d = 0; d < 2; d++) {
                Move m = {{r,c},{r+d,c+1-d}};
                if (play(&g, m, &log) == OK_MOVE) {
                    if (log.cleared[0] > maximum) maximum = log.cleared[0];
                    CHECK(undo(&g));
                }
            }
        }
    }
    CHECK(count == maximum);
    CHECK(play(&g, best, &log) == OK_MOVE && log.cleared[0] == count);
    State dead = { .cell = {
        {'R','G','Y','B','P','R'},
        {'G','Y','B','P','R','G'},
        {'Y','B','P','R','G','Y'},
        {'B','P','R','G','Y','B'},
        {'P','R','G','Y','B','P'},
        {'R','G','Y','B','P','R'}
    } };
    CHECK(hint(&dead, &best) == 0);
    puts("PASS binary tree: best first round and no legal move");
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "--boards") == 0)
        return test_boards(argv[2]) ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc != 1 && !(argc == 2 && strcmp(argv[1], "--core") == 0)) {
        fputs("Usage: gem_tests [--core | --boards FILE]\n", stderr);
        return EXIT_FAILURE;
    }
    static const char one[N][N] = {
        {'R','G','R','G','R','G'},
        {'G','G','Y','P','G','Y'},
        {'Y','Y','P','R','G','P'},
        {'P','R','R','G','Y','R'},
        {'R','G','Y','P','R','G'},
        {'G','Y','P','R','G','Y'}
    };
    static const char three[N][N] = {
        {'R','Y','P','Y','R','G'},
        {'G','G','Y','P','G','Y'},
        {'Y','Y','P','R','G','P'},
        {'P','R','R','G','Y','R'},
        {'R','G','Y','P','R','G'},
        {'G','Y','P','R','G','Y'}
    };
    invalid();
    cross();
    replay(1, 1, one);
    replay(142, 3, three);
    structures();
    extra();
    advice();
    if (argc == 1) CHECK(test_boards("boards.txt"));
    puts("ALL PASSED");
    return 0;
}
