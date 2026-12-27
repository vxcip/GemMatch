#include "boards.h"
#include "gem.h"
#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int rows, cols;
    State start;
    Move move;
    int scan_only;
} Sample;

/* 手工输入与文件测试共用同一套读取规则。空白行和 # 注释行不参与测试。 */
static int next_line(FILE *in, char line[128])
{
    while (fgets(line, 128, in)) {
        if (!strchr(line, '\n') && !feof(in)) {
            int ch;
            do {
                ch = fgetc(in);
            } while (ch != '\n' && ch != EOF);
            return -1;
        }
        line[strcspn(line, "\r\n")] = '\0';
        size_t first = strspn(line, " \t");
        if (line[first] && line[first] != '#') return 1;
    }
    return 0;
}

/* 棋盘最多 6×6，坐标和尺寸都只需一个数字。单独保留 0 和 7 以测试越界。 */
static int numbers(const char *line, int *out, int n)
{
    for (int i = 0; i < n; i++) {
        line += strspn(line, " \t");
        if (*line < '0' || *line > '9') return 0;
        out[i] = *line++ - '0';
        if (i+1 < n && *line != ' ' && *line != '\t') return 0;
    }
    return !line[strspn(line, " \t")];
}

static int read_grid(FILE *in, State *s, int rows, int cols, int allow_empty)
{
    char line[128];
    for (int r = 0; r < rows; r++) {
        if (next_line(in, line) != 1) return 0;
        int c = 0;
        for (const char *p = line; *p; p++) {
            if (*p == ' ' || *p == '\t') continue;
            char ch = (char)toupper((unsigned char)*p);
            if (c == cols || !strchr(allow_empty ? "RGYBP." : "RGYBP", ch)) return 0;
            s->cell[r][c++] = ch;
        }
        if (c != cols) return 0;
    }
    return 1;
}

static int read_sample(FILE *in, Sample *sample)
{
    char line[128];
    int size[2], coords[4];
    *sample = (Sample){0};
    if (in == stdin) {
        puts("输入行数和列数（各 1～6），例如 2 3 或 2*3。");
        fflush(stdout);
    }
    if (next_line(in, line) != 1) return 0;
    char *separator = strpbrk(line, "*xX");
    if (separator) *separator = ' ';
    if (!numbers(line, size, 2)) return 0;
    sample->rows = size[0];
    sample->cols = size[1];
    if (size[0] < 1 || size[0] > N || size[1] < 1 || size[1] > N) return 0;
    if (in == stdin) {
        printf("请逐行输入 %d 行，每行 %d 颗。可用 R G Y B P，允许空格。\n",
               size[0], size[1]);
        fflush(stdout);
    }
    if (!read_grid(in, &sample->start, size[0], size[1], 0)) return 0;
    if (in == stdin) {
        puts("输入 行1 列1 行2 列2，或输入 0 0 0 0 直接扫描。");
        fflush(stdout);
    }
    if (next_line(in, line) != 1 || !numbers(line, coords, 4)) return 0;
    sample->scan_only = !coords[0] && !coords[1] && !coords[2] && !coords[3];
    sample->move = (Move){{coords[0]-1, coords[1]-1}, {coords[2]-1, coords[3]-1}};
    return 1;
}

static Result evaluate(const Sample *sample, BoardRound *out)
{
    const Move *move = sample->scan_only ? NULL : &sample->move;
    return board_round(&sample->start, sample->rows, sample->cols, move, out);
}

static void show_grid(const char *label, const Sample *sample, const State *state)
{
    puts(label);
    for (int r = 0; r < sample->rows; r++) {
        for (int c = 0; c < sample->cols; c++) printf(" %c", state->cell[r][c]);
        putchar('\n');
    }
}

static void display_sample(const Sample *sample)
{
    BoardRound result;
    Result status = evaluate(sample, &result);
    show_grid("初始棋盘", sample, &sample->start);
    if (status == BAD_POS) {
        puts("交换越界或两个位置不相邻。");
    } else if (status == PRE_MATCH) {
        puts("初盘已有三连。请用 0 0 0 0 直接扫描，或调整棋盘后再交换。");
    } else if (!sample->scan_only) {
        show_grid("交换后", sample, &result.swapped);
    }
    if (status == NO_MATCH) puts(sample->scan_only ? "当前没有三连。" : "没有三连，交换已回滚。");
    if (status == OK_MOVE) show_grid("消除后", sample, &result.cleared);
    show_grid(status == OK_MOVE ? "下落后（保留空位）" : "原棋盘", sample, &result.fallen);
    printf("本例消除 %d 颗，得 %" PRId64 " 分。\n",
           result.count, result.fallen.score);
}

void input_board(void)
{
    Sample sample;
    puts("\n独立棋盘测试，每例只结算第一轮，点号代表空位。");
    if (!read_sample(stdin, &sample)) {
        puts("格式有误，请输入 b 重试。示例为 2 3、BRB、RBG、1 2 2 2，每项一行。");
        return;
    }
    display_sample(&sample);
}

/* 从自动测试使用的同一份数据读取初盘和交换坐标，避免手工复制两套棋盘。
 * 只把初盘和走法交给算法，清空、下落和分数都由实际运行计算。 */
void show_preset(int number)
{
    FILE *in = fopen("boards.txt", "r");
    if (!in) {
        puts("找不到 boards.txt，请从项目或 CMake 构建目录运行。");
        return;
    }
    char id[128], key[8];
    snprintf(key, sizeof key, "A%02d_", number);
    while (next_line(in, id) == 1) {
        if (strncmp(id, key, strlen(key)) != 0) continue;
        Sample sample;
        if (!read_sample(in, &sample)) {
            puts("预设棋盘格式有误，请核对 boards.txt。");
            fclose(in);
            return;
        }
        fclose(in);
        printf("A%02d   %d×%d   操作 %d %d %d %d\n", number,
               sample.rows, sample.cols, sample.move.a.row+1, sample.move.a.col+1,
               sample.move.b.row+1, sample.move.b.col+1);
        display_sample(&sample);
        return;
    }
    fclose(in);
    puts("boards.txt 中缺少该编号。");
}

/* 数据文件手工指定期望棋盘，逐格比对消除与落子，防止总分对而位置错。
 * 例如 BRB / RBG 的上排消除后仍有下排 RRG，可发现误消整盘的问题。 */
static int compare(const Sample *sample, const State *actual, const State *expected,
                   const char *stage)
{
    for (int r = 0; r < sample->rows; r++) {
        for (int c = 0; c < sample->cols; c++) {
            if (actual->cell[r][c] != expected->cell[r][c]) {
                fprintf(stderr, "%s (%d,%d) expected %c, got %c\n",
                        stage, r+1, c+1, expected->cell[r][c], actual->cell[r][c]);
                return 0;
            }
        }
    }
    return 1;
}

static int check_case(FILE *file, const char *id)
{
    Sample sample;
    BoardRound actual;
    char line[128];
    State cleared = {0}, fallen = {0};
    if (!read_sample(file, &sample) || next_line(file, line) != 1 ||
        !read_grid(file, &cleared, sample.rows, sample.cols, 1) ||
        !read_grid(file, &fallen, sample.rows, sample.cols, 1)) {
        fprintf(stderr, "FAIL %s: malformed case\n", id);
        return 0;
    }
    char *name = line + strspn(line, " \t");
    char *end = name + strcspn(name, " \t");
    if (!*end) return 0;
    *end++ = '\0';
    char *number = end;
    long count = strtol(number, &end, 10);
    if (number == end || (*end != ' ' && *end != '\t')) return 0;
    number = end;
    long points = strtol(number, &end, 10);
    if (number == end || end[strspn(end, " \t")] || count < 0 ||
        count > CELLS || points < 0 || points > CELLS*GEM_POINTS) return 0;
    Result status = evaluate(&sample, &actual);
    const char *names[] = {"OK_MOVE","BAD_POS","NO_MATCH","FULL_HISTORY","ROUND_LIMIT","PRE_MATCH"};
    if (strcmp(names[status], name) || actual.count != count ||
        actual.cleared.score != points || actual.fallen.score != points ||
        !compare(&sample, &actual.cleared, &cleared, "clear") ||
        !compare(&sample, &actual.fallen, &fallen, "fall")) {
        fprintf(stderr, "FAIL %s: expected %s %ld %ld, got %s %d %" PRId64 "\n",
                id, name, count, points, names[status], actual.count, actual.fallen.score);
        return 0;
    }
    printf("PASS %s: %dx%d %s %ld gems %ld points\n",
           id, sample.rows, sample.cols, name, count, points);
    return 1;
}

int test_boards(const char *path)
{
    FILE *in = fopen(path, "r");
    if (!in) {
        perror(path);
        return 0;
    }
    char id[128];
    int total = 0, passed = 0, status;
    while ((status = next_line(in, id)) == 1) {
        total++;
        if (!check_case(in, id)) break;
        passed++;
    }
    int ok = status == 0 && !ferror(in) && total > 0 && passed == total;
    fclose(in);
    printf("Board cases: %d/%d passed\n", passed, total);
    return ok;
}
