#ifndef BOARDS_H
#define BOARDS_H

/* 控制台手动输入一个独立棋盘，或从文件逐例核对预期结果。 */
void input_board(void);
void show_preset(int number);
int test_boards(const char *path);

#endif
