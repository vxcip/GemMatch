#include "ui.h"
#include "presets.h"
#include <stdlib.h>

const Box ui_buttons[BUTTON_END] = {
    {0,0,0,0},             /* NONE */
    {725,193,84,44},       /* CLASSIC */
    {813,193,84,44},       /* SHOWCASE */
    {735,480,258,53},      /* HINT */
    {735,550,122,50},      /* UNDO */
    {871,550,122,50},      /* RESTART */
    {901,193,84,44},       /* DEMO */
    {740,432,122,42},      /* PREV */
    {871,432,122,42},      /* NEXT */
    {801,631,126,40},      /* TO_MENU */
    {150,351,320,70},      /* MENU_PLAY */
    {150,445,153,52},      /* MENU_RULES */
    {317,445,153,52},      /* MENU_QUIT */
    {438,603,244,56}       /* RULES_BACK */
};
static const Pos outside = {-1,-1};
static const int duration[] = {0, 0, 205, 245, 350, 260, 290};

int ui_inside(Pos p)
{
    return p.row >= 0 && p.row < N && p.col >= 0 && p.col < N;
}

int ui_equal(Pos a, Pos b)
{
    return a.row == b.row && a.col == b.col;
}

static int adjacent(Pos a, Pos b)
{
    return abs(a.row - b.row) + abs(a.col - b.col) == 1;
}

static void ui_demo_load(UI *u, int index)
{
    const Preset *preset;
    BoardRound round;
    Result result;
    if (index < 0 || index >= PRESET_COUNT) index = 0;
    preset = preset_get(index);
    u->mode = DEMO;
    u->demo = index;
    u->demoRows = preset->rows;
    u->demoCols = preset->cols;
    u->demoScanOnly = preset->scan_only;
    u->demoStart = preset_state(preset);
    u->move = preset->move;
    round = (BoardRound){0};
    result = board_round(&u->demoStart, preset->rows, preset->cols,
                         preset->scan_only ? NULL : &preset->move, &round);
    u->demoRound = round;
    u->demoCount = result == OK_MOVE ? round.count : 0;
    u->demoScore = u->demoCount * GEM_POINTS;
    u->demoSteps = preset->scan_only ? 0 : 1;
    u->phase = result == OK_MOVE ? (preset->scan_only ? CLEARING : SWAP) : IDLE;
    u->elapsed = 0;
    u->round = 0;
    u->notice = result == OK_MOVE ? GUIDE : REJECTED;
    u->selected = u->hover = u->down = outside;
    u->pressed = u->hot = NONE;
    u->keyboard = 0;
    u->best_count = 0;
    u->advice = (Move){{0,0},{0,0}};
    u->before = u->demoStart;
}

const wchar_t *ui_demo_name(const UI *u)
{
    return preset_name(u->demo);
}

void ui_init(UI *u, Button mode)
{
    *u = (UI){.mode=mode, .down=outside, .hover=outside, .selected=outside};
    if (mode == SHOWCASE) init_showcase(&u->game);
    else if (mode == DEMO) ui_demo_load(u, 0);
    else init(&u->game, 142);
}

/* 翻页不重新初始化棋盘，保留当前模式、进度和撤销栈。 */
static void open_page(UI *u, Page page)
{
    u->page = page;
    u->previewMs = 0;
    ui_unpress(u);
    u->hover = outside;
    u->hot = NONE;
    u->keyboard = 0;
    u->menuFocus = page == PAGE_RULES ? RULES_BACK : MENU_PLAY;
}

void ui_start(UI *u)
{
    ui_init(u, CLASSIC);
    open_page(u, PAGE_MENU);
}

void ui_back(UI *u)
{
    if (u->page == PAGE_RULES) ui_action(u, RULES_BACK);
    else if (u->page == PAGE_BOARD) {
        if (u->phase == SELECTED || u->notice == ADVICE) ui_cancel(u);
        else ui_action(u, TO_MENU);
    }
}

int ui_busy(const UI *u)
{
    return u->phase >= SWAP;
}

/* 菜单的三连预览只有绘图进度，不能锁住按钮或改变实际对局。 */
static int previewing(const UI *u)
{
    return u->page == PAGE_MENU && (u->keyboard ? u->menuFocus : u->hot) == MENU_PLAY;
}

int ui_animating(const UI *u)
{
    return ui_busy(u) || (previewing(u) && u->previewMs < PREVIEW_END_MS);
}

static int blocked(const UI *u)
{
    return u->notice == NO_MOVES || u->notice == STACK_FULL;
}

/* 不同页面复用逻辑坐标，隐藏控件不参与命中测试。 */
static int visible(const UI *u, Button b)
{
    switch (u->page) {
    case PAGE_MENU: return b == MENU_PLAY || b == MENU_RULES || b == MENU_QUIT;
    case PAGE_RULES: return b == RULES_BACK;
    case PAGE_BOARD:
        if (b == PREV || b == NEXT) return u->mode == DEMO;
        return b >= CLASSIC && b <= TO_MENU;
    default: return 0;
    }
}

int ui_enabled(const UI *u, Button b)
{
    if (!visible(u, b) || ui_busy(u)) return 0;
    if (u->page != PAGE_BOARD || b == TO_MENU) return 1;
    if (u->mode == DEMO) {
        return b == DEMO || b == PREV || b == NEXT || b == RESTART ||
               b == CLASSIC || b == SHOWCASE;
    }
    if (b == UNDO) return u->game.history.top > 0;
    if (b == HINT) return !blocked(u);
    return 1;
}

void ui_unpress(UI *u)
{
    u->down = outside;
    u->pressed = NONE;
}

void ui_cancel(UI *u)
{
    ui_unpress(u);
    if (u->page != PAGE_BOARD || u->mode == DEMO) return;
    if (ui_busy(u) || blocked(u)) return;
    u->selected = outside;
    u->phase = IDLE;
    u->notice = GUIDE;
    u->keyboard = 0;
}

/* 只在局面稳定时更新可走性，提示不改变种子、分数或历史。 */
static void settled(UI *u, Notice message)
{
    Move unused;
    u->phase = IDLE;
    u->notice = message;
    if (u->game.history.top == HISTORY) u->notice = STACK_FULL;
    else if (!hint(&u->game.now, &unused)) u->notice = NO_MOVES;
}

void ui_action(UI *u, Button b)
{
    if (!ui_enabled(u, b)) return;
    ui_unpress(u);
    switch (b) {
    case TO_MENU:
        u->resume = 1;
        open_page(u, PAGE_MENU);
        return;
    case MENU_PLAY: open_page(u, PAGE_BOARD); return;
    case MENU_RULES: open_page(u, PAGE_RULES); return;
    case MENU_QUIT: open_page(u, PAGE_QUIT); return;
    case RULES_BACK: open_page(u, PAGE_MENU); return;
    default: break;
    }
    if (b == RESTART) {
        if (u->mode == DEMO) ui_demo_load(u, u->demo);
        else ui_init(u, u->mode);
        return;
    }
    if (b == CLASSIC || b == SHOWCASE) {
        if (b != u->mode) ui_init(u, b);
        return;
    }
    if (b == DEMO) {
        ui_demo_load(u, u->mode == DEMO ? u->demo : 0);
        return;
    }
    if (b == PREV || b == NEXT) {
        if (u->mode == DEMO)
            ui_demo_load(u, (u->demo + (b == NEXT ? 1 : -1) + PRESET_COUNT) % PRESET_COUNT);
        return;
    }
    ui_cancel(u);
    if (b == UNDO) {
        undo(&u->game);
        settled(u, UNDONE);
    } else if (b == HINT) {
        u->best_count = hint(&u->game.now, &u->advice);
        u->notice = u->best_count ? ADVICE : NO_MOVES;
        if (u->best_count) u->cursor = u->advice.a;
    }
}

static void exchange(UI *u, Pos a, Pos b)
{
    u->move = (Move){a,b};
    u->before = u->game.now;
    u->selected = outside;
    u->phase = IDLE;
    u->round = u->elapsed = 0;
    u->notice = GUIDE;
    Result result = play(&u->game, u->move, &u->log);
    switch (result) {
    case OK_MOVE:
        u->chains[u->game.history.top] = u->log.rounds;
        u->phase = SWAP;
        break;
    case NO_MATCH: /* 只做视觉交换与回弹。算法已保留原局面。 */
        u->phase = SWAP;
        break;
    case FULL_HISTORY: u->notice = STACK_FULL; break;
    case ROUND_LIMIT: u->notice = TOO_MANY_ROUNDS; break;
    default: u->notice = INVALID_MOVE; break;
    }
}

void ui_select(UI *u, Pos p)
{
    if (u->page != PAGE_BOARD || u->mode == DEMO || ui_busy(u) || blocked(u) || !ui_inside(p)) return;
    u->cursor = p;
    if (u->phase == SELECTED) {
        if (ui_equal(u->selected,p)) { ui_cancel(u); return; }
        if (adjacent(u->selected,p)) { exchange(u,u->selected,p); return; }
        u->notice = RESELECTED;
    } else u->notice = CHOSEN;
    u->selected = p;
    u->phase = SELECTED;
}

void ui_key(UI *u, int dr, int dc)
{
    if (u->page != PAGE_BOARD) {
        ui_unpress(u);
        u->keyboard = 1;
        u->hot = NONE;
        if (!dr && !dc) ui_action(u, u->menuFocus);
        else if (u->page == PAGE_MENU) {
            if (dc) u->menuFocus = dc < 0 ? MENU_RULES : MENU_QUIT;
            else if (u->menuFocus == MENU_PLAY)
                u->menuFocus = dr > 0 ? MENU_RULES : MENU_QUIT;
            else u->menuFocus = MENU_PLAY;
            if (!previewing(u)) u->previewMs = 0;
        }
        return;
    }
    if (u->mode == DEMO) {
        if (ui_busy(u)) return;
        if (dc < 0) ui_action(u, PREV);
        else if (dc > 0) ui_action(u, NEXT);
        return;
    }
    if (ui_busy(u) || blocked(u)) return;
    ui_unpress(u);
    Pos p = {u->cursor.row+dr, u->cursor.col+dc};
    if (ui_inside(p)) u->cursor = p;
    u->keyboard = 1;
    if (!dr && !dc) ui_select(u,u->cursor);
}

void ui_hover(UI *u, int x, int y)
{
    u->hover = outside;
    u->hot = NONE;
    if (u->page != PAGE_BOARD) {
        u->keyboard = 0;
        if (u->page == PAGE_MENU) u->menuFocus = MENU_PLAY;
    }
    if (u->page == PAGE_BOARD && x >= GRID_X && y >= GRID_Y &&
        x < GRID_X+N*TILE && y < GRID_Y+N*TILE)
        u->hover = (Pos){(y-GRID_Y)/TILE,(x-GRID_X)/TILE};
    for (int b=CLASSIC; b<BUTTON_END; ++b) {
        if (!visible(u,(Button)b)) continue;
        Box rect = ui_buttons[b];
        if (x>=rect.x && x<rect.x+rect.w && y>=rect.y && y<rect.y+rect.h)
            u->hot = (Button)b;
    }
    if (!previewing(u)) u->previewMs = 0;
}

void ui_press(UI *u, int x, int y)
{
    ui_hover(u,x,y);
    if (ui_busy(u)) return;
    u->keyboard = 0;
    if (ui_enabled(u,u->hot)) u->pressed = u->hot;
    else if (u->page == PAGE_BOARD && u->mode != DEMO && !blocked(u)) u->down = u->hover;
}

void ui_release(UI *u, int x, int y)
{
    ui_hover(u,x,y);
    Pos from = u->down, to = u->hover;
    Button button = u->pressed;
    ui_unpress(u);
    if (ui_busy(u)) return;
    if (button != NONE && button == u->hot) ui_action(u,button);
    else if (u->page == PAGE_BOARD && u->mode != DEMO && ui_inside(from) && ui_inside(to) && !blocked(u)) {
        if (ui_equal(from,to)) ui_select(u,to);
        else if (adjacent(from,to)) {
            u->cursor = to;
            exchange(u,from,to);
        } else {
            u->selected = u->cursor = to;
            u->phase = SELECTED;
            u->notice = RESELECTED;
        }
    }
}

/* 计时器只推进状态。跨过帧边界时保留剩余时间，不用 Sleep 阻塞消息循环。 */
void ui_advance(UI *u, int ms)
{
    if (ms <= 0) return;
    if (u->page != PAGE_BOARD) {
        if (previewing(u)) {
            int left = PREVIEW_END_MS - u->previewMs;
            u->previewMs += ms < left ? ms : left;
        }
        return;
    }
    if (!ui_busy(u)) return;
    u->elapsed += ms;
    while (ui_busy(u) && u->elapsed >= duration[u->phase]) {
        u->elapsed -= duration[u->phase];
        if (u->mode == DEMO) {
            if (u->phase == SWAP) u->phase = CLEARING;
            else if (u->phase == CLEARING) u->phase = DROPPING;
            else if (u->phase == DROPPING) {
                u->phase = IDLE;
                u->elapsed = 0;
                u->notice = FINISHED;
                return;
            } else return;
            continue;
        }
        switch (u->phase) {
        case SWAP: u->phase = u->log.rounds ? CLEARING : ROLLBACK; break;
        case ROLLBACK: settled(u,REJECTED); break;
        case CLEARING: u->phase = DROPPING; break;
        case DROPPING: u->phase = REFILLING; break;
        case REFILLING:
            if (++u->round < u->log.rounds) u->phase = CLEARING;
            else settled(u,FINISHED);
            break;
        default: return;
        }
    }
}

static void piece(Frame *f, char color, float row, float col, float size, float burst)
{
    if (color != '.') f->pieces[f->count++] = (Jewel){color,row,col,size,burst};
}

static void still(Frame *f, const State *s, const Move *skip)
{
    for (int r=0; r<N; ++r)
        for (int c=0; c<N; ++c) {
            Pos p={r,c};
            if (skip && (ui_equal(p,skip->a) || ui_equal(p,skip->b))) continue;
            piece(f,s->cell[r][c],(float)r,(float)c,1,0);
        }
}

static float smooth(float t) { return t*t*(3-2*t); }

static void moving(Frame *f, const State *s, Pos a, Pos b, float t)
{
    float arc = 0.53f*t*(1-t);
    piece(f,s->cell[a.row][a.col],a.row+(b.row-a.row)*t+(b.col-a.col)*arc,
          a.col+(b.col-a.col)*t-(b.row-a.row)*arc,1,0);
}

static void demo_still(Frame *f, const State *s, int rows, int cols,
                       const Move *skip)
{
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            Pos p = {r, c};
            if (skip && (ui_equal(p, skip->a) || ui_equal(p, skip->b))) continue;
            piece(f, s->cell[r][c], (float)r, (float)c, 1, 0);
        }
}

/* 演示棋盘放在左上角，其余格子由绘制层压暗，避免误认为 6×6 全盘。 */
static void demo_frame(const UI *u, Frame *f)
{
    int rows = u->demoRows, cols = u->demoCols;
    *f = (Frame){.steps = u->demoSteps, .chain = 1, .score = u->demoScore};
    if (!ui_busy(u)) {
        demo_still(f, &u->demoRound.fallen, rows, cols, NULL);
        return;
    }
    float t = (float)u->elapsed / duration[u->phase];
    if (u->phase == SWAP) {
        f->score = 0;
        demo_still(f, &u->demoStart, rows, cols, &u->move);
        float k = smooth(t);
        moving(f, &u->demoStart, u->move.b, u->move.a, k);
        moving(f, &u->demoStart, u->move.a, u->move.b, k);
    } else if (u->phase == CLEARING) {
        if (t < 0.38f) f->score = 0;
        const State *src = &u->demoRound.swapped;
        const State *snap = &u->demoRound.cleared;
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c) {
                int hit = snap->cell[r][c] == '.';
                float size = t < 0.32f ? 1 + 0.5f * t
                                       : 1.16f * (1 - smooth((t - 0.32f) / 0.68f));
                piece(f, src->cell[r][c], (float)r, (float)c, hit ? size : 1,
                      hit ? t : 0);
            }
    } else {
        const State *before = &u->demoRound.cleared;
        for (int c = 0; c < cols; ++c) {
            int dest = rows - 1;
            for (int r = rows - 1; r >= 0; --r) {
                char color = before->cell[r][c];
                if (color == '.') continue;
                piece(f, color, r + (dest - r) * t * t, (float)c, 1, 0);
                --dest;
            }
        }
    }
}

/* 一帧最多 36 颗。分数、步数与连消数以画面进度为准，不提前透露结算结果。 */
void ui_frame(const UI *u, Frame *f)
{
    if (u->mode == DEMO) {
        demo_frame(u, f);
        return;
    }
    int top = u->game.history.top;
    *f = (Frame){.steps=top,.chain=u->chains[top],.score=u->game.now.score};
    if (!ui_busy(u)) { still(f,&u->game.now,NULL); return; }
    float t = (float)u->elapsed/duration[u->phase];
    Pos a = u->move.a, b = u->move.b;
    if (u->phase == SWAP || u->phase == ROLLBACK) {
        if (u->log.rounds) --f->steps;
        f->chain = u->chains[f->steps];
        f->score = u->before.score;
        still(f,&u->before,&u->move);
        float k = smooth(u->phase == SWAP ? t : 1-t);
        moving(f,&u->before,b,a,k);
        moving(f,&u->before,a,b,k);
        return;
    }

    const RoundFrames *snap = &u->log.frames[u->round];
    f->chain = u->round+1;
    f->score = snap->after_clear.score;
    if (u->phase == CLEARING) {
        State src = u->before;
        if (u->round) src = u->log.frames[u->round-1].after_refill;
        else {
            src.cell[a.row][a.col] = u->before.cell[b.row][b.col];
            src.cell[b.row][b.col] = u->before.cell[a.row][a.col];
        }
        if (t < 0.38f) f->score = src.score;
        for (int r=0; r<N; ++r)
            for (int c=0; c<N; ++c) {
                int hit = snap->after_clear.cell[r][c] == '.';
                float size = t<0.32f ? 1+0.5f*t : 1.16f*(1-smooth((t-0.32f)/0.68f));
                piece(f,src.cell[r][c],(float)r,(float)c,hit?size:1,hit?t:0);
            }
    } else if (u->phase == DROPPING) {
        /* 同色宝石也按列内先后次序一一对应，避免用颜色找终点。 */
        for (int c=0; c<N; ++c) {
            int dest=N-1;
            for (int r=N-1; r>=0; --r) {
                char color = snap->after_clear.cell[r][c];
                if (color == '.') continue;
                piece(f,color,r+(dest-r)*t*t,(float)c,1,0);
                --dest;
            }
        }
    } else {
        still(f,&snap->after_fall,NULL);
        for (int c=0; c<N; ++c) {
            int holes=0;
            while (holes<N && snap->after_fall.cell[holes][c]=='.') ++holes;
            for (int r=0; r<holes; ++r)
                piece(f,snap->after_refill.cell[r][c],r-holes*(1-smooth(t)),(float)c,1,0);
        }
    }
}


