#include "gem.h"
#include "boards.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* 在同一行并排展示三个阶段，便于沿着同一列观察空位如何移动。
 * 棋盘的一行是 6 个字符，逐个输出可以避免把它当作字符串越界读取。 */
static void print_row(const State *state, int row)
{
    printf("%d |", row + 1);
    for (int col = 0; col < N; col++) {
        printf(" %c", state->cell[row][col]);
    }
}

static void print_columns(void)
{
    printf("   ");
    for (int col = 1; col <= N; col++) printf(" %d", col);
}

static void show_game(const Game *game)
{
    printf("\n当前棋盘    总分 %" PRId64 "    可撤销 %d 步\n",
           game->now.score, game->history.top);
    print_columns();
    putchar('\n');
    for (int row = 0; row < N; row++) {
        print_row(&game->now, row);
        putchar('\n');
    }
}

static void show_rounds(const Report *report, int64_t start_score)
{
    for (int i = 0; i < report->rounds; i++) {
        const RoundFrames *frame = &report->frames[i];
        printf("\n第 %d 轮    消除 %d 颗    +%d 分    总分 %" PRId64 "\n",
               i + 1, report->cleared[i], report->cleared[i] * GEM_POINTS,
               frame->after_clear.score);
        puts("    消除后             下落后             补充后");
        print_columns();
        printf("    ");
        print_columns();
        printf("    ");
        print_columns();
        putchar('\n');
        for (int row = 0; row < N; row++) {
            print_row(&frame->after_clear, row);
            printf("    ");
            print_row(&frame->after_fall, row);
            printf("    ");
            print_row(&frame->after_refill, row);
            putchar('\n');
        }
    }
    int64_t total = report->frames[report->rounds - 1].after_refill.score;
    printf("\n本次交换共 %d 轮，获得 %" PRId64 " 分，总分 %" PRId64 "。\n",
           report->rounds, total - start_score, total);
}

static void show_hint(const State *state)
{
    Move best;
    int count = hint(state, &best);
    if (count == 0) {
        puts("当前棋盘没有可行走法。输入 u 撤销或 r 重新开始。");
        return;
    }
    /* 提示只读棋盘。把数组下标加 1，输出可直接复制的控制台命令。 */
    printf("提示：输入 %d %d %d %d，首轮可消除 %d 颗，获得 %d 分。\n",
           best.a.row + 1, best.a.col + 1, best.b.row + 1, best.b.col + 1,
           count, count * GEM_POINTS);
}

static void exchange(Game *game, Move move)
{
    int64_t start_score = game->now.score;
    Report report;
    switch (play(game, move, &report)) {
        case OK_MOVE:
            show_rounds(&report, start_score);
            show_game(game);
            break;
        case BAD_POS:
            puts("请选择上下或左右相邻的两个格子。");
            break;
        case NO_MATCH:
            puts("交换后没有三连，已恢复原棋盘。");
            break;
        case FULL_HISTORY:
            puts("撤销栈已满，请输入 u 撤销或 r 重新开始。");
            break;
        case ROUND_LIMIT:
            puts("连消超过保护上限，已回到交换前的局面。");
            break;
    }
}

/* 每次读整行，再把四个单数字坐标从 1～6 转为数组下标 0～5。
 * 逐个检查字符，可以拒绝超长数字、缺少坐标和多余参数。 */
static int read_move(const char *line, Move *move)
{
    int values[4];
    for (int i = 0; i < 4; i++) {
        line += strspn(line, " \t");
        if (*line < '1' || *line > '0' + N) return 0;
        values[i] = *line++ - '1';
        if (i < 3 && *line != ' ' && *line != '\t') return 0;
    }
    if (line[strspn(line, " \t")] != '\0') return 0;
    *move = (Move){{values[0], values[1]}, {values[2], values[3]}};
    return 1;
}

int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    /* 固定种子便于答辩复现。撤销会连同种子一起恢复。 */
    const uint32_t demo_seed = 142;
    Game game;
    init(&game, demo_seed);
    puts("宝石消消乐    R 红  G 绿  Y 黄  B 蓝  P 紫  . 空位");
    puts("输入 行1 列1 行2 列2，坐标从 1 开始。试试 3 3 4 3 演示三轮连消。");
    puts("s 预设棋盘（A01～A10 或 6×6）    b 自填独立棋盘    h 提示    u 撤销    r 原版开局    q 退出");
    show_game(&game);

    int choosing = 0;
    char line[128];
    for (;;) {
        printf("\n请输入交换坐标或命令 > ");
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) break;
        if (!strchr(line, '\n') && !feof(stdin)) {
            /* 丢弃超长行的剩余部分，防止它被当成下一条命令。 */
            int ch;
            do {
                ch = getchar();
            } while (ch != '\n' && ch != EOF);
            puts("输入过长，请重新输入。");
            continue;
        }
        char *cmd = line + strspn(line, " \t");
        size_t len = strcspn(cmd, "\r\n");
        while (len && (cmd[len-1] == ' ' || cmd[len-1] == '\t')) len--;
        cmd[len] = '\0';
        if (!len) continue;
        if (strcmp(cmd, "q") == 0) break;
        /* s 后输入编号可直接重放样例，输入坐标则在 6×6 同盘上交换。 */
        int shortcut = strncmp(cmd, "s ", 2) == 0;
        if (choosing || shortcut || *cmd == 'A' || *cmd == 'a') {
            choosing = 0;
            const char *id = shortcut ? cmd + 2 : cmd;
            id += strspn(id, " \t");
            if (*id == 'A' || *id == 'a') id++;
            if (strlen(id) == 2 && id[0] == '0') id++;
            if ((id[0] >= '1' && id[0] <= '9' && !id[1]) || strcmp(id, "10") == 0) {
                show_preset(atoi(id));
                continue;
            }
            if (shortcut || *cmd == 'a' || *cmd == 'A') {
                puts("请输入 s A01 到 s A10，例如 s A09。");
                continue;
            }
        }
        if (strcmp(cmd, "s") == 0) {
            choosing = 1;
            init_showcase(&game);
            puts("A01 顶行三连   A02 双行同时消   A03 首列三连   A04 末列三连   A05 底行下落");
            puts("A06 顶行消除   A07 横向四连     A08 横向五连   A09 T 形去重   A10 十字去重");
            puts("6×6 测试棋盘已重置。每例先输入 s。试试 4 2 5 2 演示三轮级联。");
            show_game(&game);
            puts("输入 A01～A10 直接执行表中操作，或输入四个坐标交换上图宝石。");
        } else if (strcmp(cmd, "b") == 0) {
            input_board();
            show_game(&game);
        } else if (strcmp(cmd, "h") == 0) {
            show_hint(&game.now);
        } else if (strcmp(cmd, "u") == 0) {
            if (undo(&game)) {
                puts("已撤销上一次交换及其全部连消。");
                show_game(&game);
            } else {
                puts("当前没有可撤销的交换。");
            }
        } else if (strcmp(cmd, "r") == 0) {
            init(&game, demo_seed);
            show_game(&game);
        } else {
            Move move;
            if (read_move(cmd, &move)) {
                exchange(&game, move);
            } else {
                printf("请输入 4 个用空格分开的坐标（1～%d），或 s、b、h、u、r、q。\n", N);
            }
        }
    }
    printf("\n结束游戏，总分 %" PRId64 "。\n", game.now.score);
    return 0;
}
