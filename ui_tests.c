#include "ui.h"
#include "presets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr,"ui_tests.c:%d: %s\n",__LINE__,#test); exit(EXIT_FAILURE); \
} } while (0)

static int x(int col) { return GRID_X+(col-1)*TILE+TILE/2; }
static int y(int row) { return GRID_Y+(row-1)*TILE+TILE/2; }
static void click(UI *u, int row, int col)
{
    ui_press(u,x(col),y(row));
    ui_release(u,x(col),y(row));
}

static void same(const State *a, const State *b)
{
    CHECK(a->score==b->score && a->seed==b->seed);
    CHECK(!memcmp(a->cell,b->cell,sizeof a->cell));
}

static void stable_frame(const UI *u)
{
    Frame f;
    ui_frame(u,&f);
    CHECK(f.count==CELLS && f.score==u->game.now.score);
    CHECK(f.steps==u->game.history.top);
    for (int i=0;i<CELLS;++i) {
        Jewel p=f.pieces[i];
        CHECK(p.row==i/N && p.col==i%N && p.scale==1 && p.burst==0);
        CHECK(p.color==u->game.now.cell[i/N][i%N]);
    }
}

static void inputs(void)
{
    UI u;
    ui_init(&u,CLASSIC);
    State start=u.game.now;
    CHECK(!ui_enabled(&u,UNDO));
    ui_hover(&u,GRID_X-1,GRID_Y);
    CHECK(!ui_inside(u.hover));
    ui_hover(&u,GRID_X+N*TILE,GRID_Y);
    CHECK(!ui_inside(u.hover));
    ui_hover(&u,GRID_X+N*TILE-1,GRID_Y+N*TILE-1);
    CHECK(u.hover.row==N-1 && u.hover.col==N-1);
    click(&u,1,1);
    CHECK(u.phase==SELECTED);
    click(&u,1,1);
    CHECK(u.phase==IDLE);
    click(&u,1,1);
    click(&u,2,2);
    CHECK(u.phase==SELECTED && u.notice==RESELECTED);
    ui_cancel(&u);
    ui_press(&u,x(3),y(3));
    ui_release(&u,-1,-1);
    CHECK(u.phase==IDLE);
    ui_press(&u,x(3),y(3));
    ui_unpress(&u);
    ui_release(&u,x(3),y(4));
    CHECK(u.phase==IDLE);
    Box h=ui_buttons[HINT];
    ui_press(&u,h.x+2,h.y+2);
    ui_release(&u,h.x-1,h.y);
    CHECK(u.notice!=ADVICE);
    ui_press(&u,h.x+2,h.y+2);
    ui_release(&u,h.x+2,h.y+2);
    CHECK(u.notice==ADVICE && u.best_count>0);
    same(&start,&u.game.now);
    CHECK(u.game.history.top==0);
    ui_cancel(&u);
    ui_press(&u,x(3),y(3));
    ui_release(&u,x(3),y(4));
    CHECK(u.phase==SWAP);
    ui_advance(&u,5000);
    CHECK(u.game.now.score==90 && u.chains[1]==3);
    State end=u.game.now;
    ui_action(&u,UNDO);
    same(&start,&u.game.now);
    CHECK(u.notice==UNDONE);
    ui_key(&u,0,0);
    ui_key(&u,-1,0); /* 拖动结束时光标在第 4 行，向上交换回放同一步。 */
    ui_key(&u,0,0);
    ui_advance(&u,5000);
    same(&end,&u.game.now);
    ui_action(&u,SHOWCASE);
    CHECK(u.game.now.seed==1 && u.mode==SHOWCASE && !u.game.history.top);
    ui_action(&u,CLASSIC);
    same(&start,&u.game.now);
    puts("PASS pointer, keyboard, bounds, selection, drag, hint, undo, replay, modes");
}

/* 按同盘测试输入.txt 的次序逐一模拟鼠标。 */
static void showcase(void)
{
    const int cases[][5]={
        {3,3,3,4,30},{4,2,5,2,90},{4,5,5,5,40},{4,3,5,3,50},{5,5,5,6,50},
        {1,1,1,2,30},{6,4,6,5,30},{1,1,2,1,30},{4,6,5,6,30},
        {1,3,1,4,0},{6,1,6,2,0},{2,1,3,1,0},{2,6,3,6,0},{3,3,4,3,0},
        {3,4,3,5,0},{5,2,5,3,0}
    };
    UI u;
    ui_init(&u,SHOWCASE);
    State fresh=u.game.now;
    for (size_t i=0;i<sizeof cases/sizeof *cases;++i) {
        const int *a=cases[i];
        ui_action(&u,RESTART);
        same(&fresh,&u.game.now);
        click(&u,a[0],a[1]);
        click(&u,a[2],a[3]);
        CHECK(u.phase==SWAP);
        Frame f;
        ui_frame(&u,&f);
        CHECK(!f.score && !f.steps);
        int phases=0, ticks=0;
        int64_t previous=0;
        while (ui_busy(&u)) {
            CHECK(++ticks<300);
            phases |= 1 << u.phase;
            Phase was=u.phase;
            for (int b=CLASSIC;b<BUTTON_END;++b) {
                CHECK(!ui_enabled(&u,(Button)b));
                ui_action(&u,(Button)b);
            }
            ui_cancel(&u);
            click(&u,1,1);
            ui_key(&u,0,0);
            CHECK(u.phase==was && u.mode==SHOWCASE);
            ui_frame(&u,&f);
            CHECK(f.score>=previous && f.score<=a[4] && f.count<=CELLS);
            previous=f.score;
            if (u.phase==DROPPING) {
                CHECK(f.score==u.log.frames[u.round].after_clear.score);
                CHECK(f.count==CELLS-u.log.cleared[u.round]);
            }
            if (u.phase==REFILLING) CHECK(f.count==CELLS);
            ui_advance(&u,17);
        }
        CHECK(u.game.now.score==a[4]);
        CHECK(u.game.history.top==(a[4]>0));
        if (a[4]) {
            CHECK(phases==((1<<SWAP)|(1<<CLEARING)|(1<<DROPPING)|(1<<REFILLING)));
            CHECK(u.chains[1]==(a[4]==90 ? 3 : 1));
            same(&u.game.now,&u.log.frames[u.log.rounds-1].after_refill);
        } else {
            CHECK(phases==((1<<SWAP)|(1<<ROLLBACK)) && u.notice==REJECTED);
            same(&fresh,&u.game.now);
        }
        stable_frame(&u);
    }
    puts("PASS 7 showcase groups (16 moves), animation phases, lock and scoring");
}

static void limits(void)
{
    UI u;
    ui_init(&u,CLASSIC);
    for (int r=0;r<N;++r)
        for (int c=0;c<N;++c) u.game.now.cell[r][c]="RGYBP"[(r+c)%5];
    ui_action(&u,HINT);
    CHECK(u.notice==NO_MOVES && !ui_enabled(&u,HINT));
    ui_action(&u,RESTART);
    u.game.history.top=HISTORY-1;
    click(&u,3,3);
    click(&u,4,3);
    ui_advance(&u,5000);
    CHECK(u.notice==STACK_FULL && ui_enabled(&u,UNDO));
    click(&u,2,2);
    CHECK(u.phase==IDLE);
    ui_action(&u,UNDO);
    CHECK(u.notice==UNDONE && u.game.now.score==0);
    puts("PASS no moves and history limit");
}

static void demos(void)
{
    static const int counts[PRESET_COUNT] = {3,6,3,3,3,3,4,5,5,5};
    UI u;
    ui_init(&u,DEMO);
    for (int i=0;i<PRESET_COUNT;++i) {
        CHECK(u.mode==DEMO && u.demo==i);
        CHECK(u.demoCount==counts[i]);
        CHECK(u.demoScore==counts[i]*GEM_POINTS);
        Frame f;
        ui_frame(&u,&f);
        int phases=0, ticks=0;
        while (ui_busy(&u)) {
            CHECK(++ticks<100);
            phases |= 1<<u.phase;
            ui_frame(&u,&f);
            CHECK(f.count<=CELLS && f.score<=u.demoScore);
            CHECK(!ui_enabled(&u,HINT) && !ui_enabled(&u,UNDO));
            ui_advance(&u,17);
        }
        CHECK(u.notice==FINISHED);
        if (i==9) CHECK(!(phases&(1<<SWAP)) && (phases&(1<<CLEARING)) && (phases&(1<<DROPPING)));
        else CHECK((phases&(1<<SWAP)) && (phases&(1<<CLEARING)) && (phases&(1<<DROPPING)));
        CHECK(ui_enabled(&u,PREV) && ui_enabled(&u,NEXT));
        if (i<PRESET_COUNT-1) ui_action(&u,NEXT);
    }
    CHECK(u.demo==PRESET_COUNT-1);
    ui_action(&u,NEXT);
    CHECK(u.demo==0);
    ui_advance(&u,5000);
    ui_action(&u,PREV);
    CHECK(u.demo==PRESET_COUNT-1);
    ui_action(&u,RESTART);
    CHECK(u.demo==PRESET_COUNT-1 && ui_busy(&u));
    ui_advance(&u,5000);
    CHECK(u.demoScore==50 && u.notice==FINISHED);
    ui_action(&u,DEMO);
    CHECK(u.demo==PRESET_COUNT-1 && ui_busy(&u));
    ui_advance(&u,5000);
    puts("PASS A01-A10 demo mode, auto animation, wrap and restart");
}

static void button_click(UI *u, Button b)
{
    Box r=ui_buttons[b];
    ui_press(u,r.x+r.w/2,r.y+r.h/2);
    CHECK(u->pressed==b);
    ui_release(u,r.x+r.w/2,r.y+r.h/2);
}

static void menu(void)
{
    UI u;
    ui_start(&u);
    CHECK(u.page==PAGE_MENU && !u.resume && u.menuFocus==MENU_PLAY);
    State start=u.game.now;
    /* 主菜单覆盖了棋盘，点击空白区或跨按钮松开都不能触发棋盘操作。 */
    CHECK(!ui_enabled(&u,DEMO) && !ui_enabled(&u,HINT));
    click(&u,1,1);
    ui_action(&u,SHOWCASE);
    ui_select(&u,(Pos){2,2});
    CHECK(!ui_inside(u.hover) && u.phase==IDLE && u.mode==CLASSIC);
    Box p=ui_buttons[MENU_PLAY], q=ui_buttons[MENU_QUIT];
    ui_hover(&u,p.x+10,p.y+10);
    CHECK(ui_animating(&u) && !ui_busy(&u) && ui_enabled(&u,MENU_PLAY));
    ui_advance(&u,200);
    CHECK(u.previewMs==200);
    ui_advance(&u,5000);
    CHECK(!ui_animating(&u) && u.previewMs==PREVIEW_END_MS);
    same(&start,&u.game.now);
    ui_hover(&u,-1,-1);
    CHECK(u.previewMs==0);
    ui_press(&u,p.x+1,p.y+1);
    ui_release(&u,q.x+1,q.y+1);
    CHECK(u.page==PAGE_MENU && u.pressed==NONE);
    ui_press(&u,q.x+1,q.y+1);
    ui_unpress(&u);
    ui_release(&u,q.x+1,q.y+1);
    CHECK(u.page==PAGE_MENU);
    ui_key(&u,-1,0);
    CHECK(u.menuFocus==MENU_QUIT);
    ui_key(&u,1,0);
    CHECK(u.menuFocus==MENU_PLAY);
    ui_key(&u,1,0);
    CHECK(u.menuFocus==MENU_RULES);
    ui_key(&u,0,1);
    CHECK(u.menuFocus==MENU_QUIT);
    ui_key(&u,0,-1);
    ui_key(&u,0,0);
    CHECK(u.page==PAGE_RULES && !ui_enabled(&u,MENU_QUIT));
    ui_action(&u,DEMO);
    ui_action(&u,MENU_QUIT);
    CHECK(u.page==PAGE_RULES && !ui_busy(&u));
    button_click(&u,RULES_BACK);
    button_click(&u,MENU_RULES);
    ui_back(&u);
    CHECK(u.page==PAGE_MENU && !u.resume);
    ui_key(&u,0,0);
    CHECK(u.page==PAGE_BOARD && !ui_enabled(&u,MENU_QUIT));
    same(&start,&u.game.now);
    click(&u,1,1);
    ui_back(&u);
    CHECK(u.page==PAGE_BOARD && u.phase==IDLE);
    click(&u,3,3);
    click(&u,4,3);
    ui_back(&u);
    CHECK(ui_busy(&u) && u.page==PAGE_BOARD);
    ui_advance(&u,5000);
    State after=u.game.now;
    CHECK(after.score==90);
    button_click(&u,TO_MENU);
    CHECK(u.page==PAGE_MENU && u.resume);
    button_click(&u,MENU_RULES);
    ui_key(&u,0,0);
    ui_action(&u,RESTART);
    button_click(&u,MENU_PLAY);
    CHECK(u.page==PAGE_BOARD && u.game.history.top==1 && u.chains[1]==3);
    same(&after,&u.game.now);
    ui_action(&u,UNDO);
    same(&start,&u.game.now);
    ui_action(&u,DEMO);
    ui_advance(&u,5000);
    ui_action(&u,NEXT);
    ui_advance(&u,5000);
    ui_back(&u);
    CHECK(u.page==PAGE_MENU);
    button_click(&u,MENU_PLAY);
    CHECK(u.page==PAGE_BOARD && u.mode==DEMO && u.demo==1 && u.notice==FINISHED);
    button_click(&u,TO_MENU);
    button_click(&u,MENU_QUIT);
    CHECK(u.page==PAGE_QUIT);
    ui_start(&u);
    ui_key(&u,-1,0);
    ui_key(&u,0,0);
    CHECK(u.page==PAGE_QUIT);
    puts("PASS start menu, match preview, rules, input isolation, resume, undo, demo and exit");
}

int main(void)
{
    inputs();
    showcase();
    limits();
    demos();
    menu();
    puts("ALL UI TESTS PASSED");
    return 0;
}

