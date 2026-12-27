#ifndef GEM_DRAW_H
#define GEM_DRAW_H
#include <windows.h>
#include "ui.h"
#ifdef __cplusplus
extern "C" {
#endif
int draw_start(void);
void draw_stop(void);
HICON draw_icon(void);
void draw_window(HDC dc, int w, int h, const UI *ui);
void draw_to_logical(int w, int h, int *x, int *y);
#ifdef __cplusplus
}
#endif
#endif
