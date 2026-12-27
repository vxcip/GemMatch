// Windows 绘图适配层。除读取 UI 和 Frame 外，不参与游戏判定。
#define NOMINMAX
#define UNICODE
#include "draw.h"
#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cstring>
#include <memory>
using namespace Gdiplus;

namespace {
using Picture = std::unique_ptr<Bitmap>;
ULONG_PTR token;
Picture valley, jewels[6], backdrop, buffer;
const ARGB gold=0xffffda88, ivory=0xfffff2cf, mist=0xffc2d5ff;
const int side=864, middle=GRID_X+TILE*N/2;
const wchar_t *sans=L"Microsoft YaHei", *latin=L"Segoe UI";

Picture resource(int id)
{
    HRSRC res = FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
    if (!res) return {};
    const BYTE *bytes = (const BYTE*)LockResource(LoadResource(nullptr,res));
    IStream *stream = bytes ? SHCreateMemStream(bytes,SizeofResource(nullptr,res)) : nullptr;
    if (!stream) return {};
    Picture result;
    {
        Bitmap image(stream);
        if (image.GetLastStatus()==Ok)
            result.reset(image.Clone(0,0,(int)image.GetWidth(),(int)image.GetHeight(),
                                     PixelFormat32bppPARGB));
    }
    stream->Release();
    return result;
}

float zoom(int w,int h)
{
    return std::min((float)w/VIEW_W,(float)h/VIEW_H);
}

void prepare(Graphics &g,int w,int h)
{
    float s=zoom(w,h);
    g.TranslateTransform((w-s*VIEW_W)/2,(h-s*VIEW_H)/2);
    g.ScaleTransform(s,s);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
}

void line(Graphics &g,float x,float y,float xx,float yy,ARGB c,float width=1)
{
    Pen p(c,width);
    p.SetStartCap(LineCapRound);
    p.SetEndCap(LineCapRound);
    g.DrawLine(&p,x,y,xx,yy);
}

void box(Graphics &g,float x,float y,float w,float h,float r,ARGB a,ARGB b,
         ARGB edge=0,float width=1)
{
    GraphicsPath path;
    float d=r*2;
    path.AddArc(x,y,d,d,180,90);
    path.AddArc(x+w-d,y,d,d,270,90);
    path.AddArc(x+w-d,y+h-d,d,d,0,90);
    path.AddArc(x,y+h-d,d,d,90,90);
    path.CloseFigure();
    if (a || b) {
        LinearGradientBrush fill(PointF(x,y-1),PointF(x,y+h+1),a,b);
        g.FillPath(&fill,&path);
    }
    if (edge) {
        Pen outline(edge,width);
        g.DrawPath(&outline,&path);
    }
}

void diamond(Graphics &g,float x,float y,float r,ARGB color)
{
    PointF pts[]={{x,y-r},{x+r,y},{x,y+r},{x-r,y}};
    SolidBrush b(color);
    g.FillPolygon(&b,pts,4);
}

void sparkle(Graphics &g,float x,float y,float r,ARGB color)
{
    PointF pts[]={{x,y-r},{x+r*.18f,y-r*.18f},{x+r*.8f,y},{x+r*.18f,y+r*.18f},
                  {x,y+r},{x-r*.18f,y+r*.18f},{x-r*.8f,y},{x-r*.18f,y-r*.18f}};
    SolidBrush brush(color);
    g.FillPolygon(&brush,pts,8);
}

void label(Graphics &g,const wchar_t *text,float x,float y,float size,
           ARGB color,bool bold=false,const wchar_t *name=nullptr)
{
    Font font(name?name:sans,size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
    SolidBrush b(color);
    g.DrawString(text,-1,&font,PointF(x,y),&fmt,&b);
}

void title(Graphics &g)
{
    FontFamily kai(L"KaiTi"), fallback(sans);
    FontFamily *family=kai.GetLastStatus()==Ok?&kai:&fallback;
    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);
    GraphicsPath path;
    path.AddString(L"宝石消消乐",-1,family,FontStyleRegular,51,PointF(side,133),&format);
    Pen stroke(ivory,1.5f);
    stroke.SetLineJoin(LineJoinRound);
    SolidBrush fill(ivory);
    g.DrawPath(&stroke,&path);
    g.FillPath(&fill,&path);
}

void board(Graphics &g)
{
    constexpr int x=GRID_X-26, y=GRID_Y-26, size=N*TILE+52;
    box(g,x-4,y+5,size+8,size+5,30,0x99100930,0xaa0b0826);
    box(g,x-2,y-2,size+4,size+6,28,0xffffe6aa,0xffad6736,0xff4b2942,2);
    box(g,x,y,size,size,26,0xff344a91,0xff181f51,0xfffddc8e,1.5f);
    box(g,x+5,y+5,size-10,size-10,21,0xff222f6b,0xff111840,0xff857095);
    box(g,GRID_X-2,GRID_Y-2,N*TILE+4,N*TILE+4,14,0xff060e2a,0xff080c23,0xff6574ac);
    for (int i=0;i<N;++i) {
        wchar_t n[]={wchar_t(L'1'+i),0};
        label(g,n,GRID_X+i*TILE+TILE/2.f,y+13,15,ivory,true,latin);
        label(g,n,x+13,GRID_Y+i*TILE+TILE/2.f,15,ivory,true,latin);
        for (int j=0;j<N;++j) {
            bool odd=(i+j)%2 != 0;
            box(g,GRID_X+j*TILE+1.5f,GRID_Y+i*TILE+1.5f,TILE-3,TILE-3,5,
                odd?0xff1d3165:0xff2b427e,odd?0xff14214e:0xff1c2e5f,0xff394e88);
        }
    }
    for (int dx:{0,1}) for (int dy:{0,1}) {
        float cx=x+15.f+dx*(size-30), cy=y+15.f+dy*(size-30);
        diamond(g,cx,cy,10,0xff932f29);
        diamond(g,cx,cy-1,9,0xffffdc82);
        diamond(g,cx,cy-1,6,0xff127cc9);
        diamond(g,cx,cy-2,4,0xff53f5ff);
        diamond(g,cx-1,cy-3,2,0xffedffff);
    }
    float cx=x+size-13,cy=y+size-13;
    line(g,GRID_X+6,cy,GRID_X+N*TILE-6,cy,0x889da3ed);
    line(g,cx,GRID_Y+6,cx,GRID_Y+N*TILE-6,0x889da3ed);
    for (float offset:{-18.f,0.f,18.f}) {
        float r=offset?3.f:6.f;
        diamond(g,middle+offset,cy,r,gold);
        diamond(g,cx,GRID_Y+N*TILE/2+offset,r,gold);
    }
}

void panel(Graphics &g)
{
    // 保持晚霞上的小字清晰，渐变只覆盖右侧计分区。
    GraphicsPath shadow;
    shadow.AddEllipse(704,308,320,154);
    PathGradientBrush shade(&shadow);
    shade.SetCenterColor(0x720a1546);
    shade.SetFocusScales(.62f,.28f);
    Color transparent(0x000a1546);
    int count=1;
    shade.SetSurroundColors(&transparent,&count);
    g.FillPath(&shade,&shadow);

    line(g,739,237,989,237,0x6695afe2);
    label(g,L"得分",side,277,18,mist);
    line(g,side,373,side,397,0x80bfccfc);
    label(g,L"步数",side-87,385,18,0xfff0f2ff,true);
    label(g,L"连消",side+36,385,18,0xfff0f2ff,true);
}

// 菜单的星空、字标和宝石只在翻页或缩放时绘制一次。
void glow(Graphics &g,float x,float y,float rx,float ry,ARGB tint)
{
    GraphicsPath path;
    path.AddEllipse(x-rx,y-ry,2*rx,2*ry);
    PathGradientBrush fill(&path);
    fill.SetCenterColor(tint);
    Color edge(tint & 0x00ffffff);
    int n=1;
    fill.SetSurroundColors(&edge,&n);
    g.FillPath(&fill,&path);
}

void menu_art(Graphics &g)
{
    glow(g,309,330,365,286,0xee0a1037);
    glow(g,800,316,300,300,0x85556eff);
    label(g,L"G E M    M A T C H",310,157,20,gold,true,latin);
    for(int d:{-1,1}){
        line(g,310+d*113,158,310+d*164,158,gold);
        diamond(g,310+d*174,158,4,gold);
    }
    FontFamily kai(L"KaiTi"), fallback(sans);
    GraphicsPath path;
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    path.AddString(L"宝石消消乐",-1,kai.GetLastStatus()==Ok?&kai:&fallback,
                   FontStyleRegular,84,PointF(310,239),&fmt);
    Pen edge(0xff11113c,9),rim(0xffffe3a8,2);
    edge.SetLineJoin(LineJoinRound);
    rim.SetLineJoin(LineJoinRound);
    LinearGradientBrush fill(Point(0,208),Point(0,286),0xfffffbdf,0xffffbe64);
    g.DrawPath(&edge,&path);
    g.DrawPath(&rim,&path);
    g.FillPath(&fill,&path);
    sparkle(g,310,308,9,gold);
    for(int d:{-1,1}) diamond(g,310+d*24,308,3,gold);
}

void preview(Graphics &g,const UI &u)
{
    GraphicsState saved=g.Save();
    g.TranslateTransform(794,318);
    g.RotateTransform(10);
    box(g,-174,-166,348,350,30,0xff362755,0xff2d1935);
    box(g,-174,-174,348,348,30,0xffffefa7,0xffbb7539,ivory,2);
    box(g,-168,-168,336,336,25,0xff485298,0xff181944,0xff55314c,3);
    box(g,-155,-155,310,310,14,0xff0b1135,0xff101138,gold,1);
    for(int i:{-1,1}) for(int j:{-1,1}){
        diamond(g,i*158,j*158,11,gold);
        diamond(g,i*158,j*158,7,0xff2197be);
        diamond(g,i*158,j*158,4,ivory);
    }
    float t=std::min(1.f,u.previewMs/(float)PREVIEW_SWAP_MS);
    t=t*t*(3-2*t);
    bool match=t>=1;
    const int gems[]={1,4,3,0,3,0,2,0,1};
    for(int i=0;i<9;++i){
        float x=(i%3-1)*101.f,y=(i/3-1)*101.f;
        bool lit=match && i/3==1;
        box(g,x-49,y-49,98,98,9,lit?0xff99385a:0xff354685,0xff15204b,lit?gold:0xff576ea8,lit?3:1);
    }
    for(int i=0;i<9;++i){
        float x=(i%3-1)*101.f,y=(i/3-1)*101.f;
        if(i==4)y+=101*t;
        if(i==7)y-=101*t;
        g.DrawImage(jewels[gems[i]].get(),RectF(x-46,y-46,92,92));
    }
    if(match){
        float pulse=sinf(3.14159f*(u.previewMs-PREVIEW_SWAP_MS)/(PREVIEW_END_MS-PREVIEW_SWAP_MS));
        for(int i:{-1,0,1}) sparkle(g,i*101.f-24,-24,9+17*pulse,ivory);
    }
    sparkle(g,-141,-172,18,ivory);
    sparkle(g,171,99,12,ivory);
    g.Restore(saved);
}


void rules_art(Graphics &g)
{
    const float cx=VIEW_W*.5f;
    box(g,198,67,724,510,30,0xfa22396d,0xff141e49,0xff8ab4f4,1.6f);
    box(g,204,73,712,498,25,0,0,0x5068a8ff,1);
    label(g,L"游戏说明",cx,121,35,ivory,true);
    for (int dir:{-1,1}) {
        sparkle(g,cx+dir*112,122,8,gold);
        line(g,cx+dir*133,122,cx+dir*228,122,0x6385b5ed);
    }
    // 两幅图共用同一对相邻宝石，交换后上排三颗红心相连。
    const int ids[][6]={{0,3,0,2,0,1},{0,0,0,2,3,1}};
    for (int k=0;k<2;++k) {
        float left=cx+(k?72:-240);
        for (int i=0;i<6;++i) {
            float x=left+56*(i%3), y=171.f+56*(i/3);
            bool marked=k?i<3:i%3==1;
            box(g,x,y,52,52,8,0xff365593,0xff192959,marked?gold:0xff5773ab,marked?2.f:1.f);
            g.DrawImage(jewels[ids[k][i]].get(),RectF(x+3,y+3,46,46));
        }
    }
    line(g,cx-32,224,cx+32,224,gold,3.5f);
    line(g,cx+20,213,cx+32,224,gold,3.5f);
    line(g,cx+20,235,cx+32,224,gold,3.5f);
    label(g,L"上下交换中间两颗",cx-158,303,17,mist);
    label(g,L"三颗红心消除，得 30 分",cx+154,303,17,gold);
    line(g,253,333,867,333,0x6187ace3);
    auto row=[&](float y,const wchar_t *title,const wchar_t *body) {
        label(g,title,309,y,18,gold,true);
        StringFormat fmt;
        fmt.SetLineAlignment(StringAlignmentCenter);
        Font font(sans,17,FontStyleRegular,UnitPixel);
        SolidBrush ink(0xffedf5ff);
        g.DrawString(body,-1,&font,PointF(378,y),&fmt,&ink);
    };
    row(371,L"交换",L"点击或拖动上下、左右相邻的宝石。无消除时自动换回。");
    row(413,L"计分",L"横竖连成三颗或更多同色宝石即可消除，每颗 10 分。");
    row(455,L"连消",L"宝石下落后若再次连成一排，会继续消除并累加得分。");
    row(497,L"操作",L"H 提示　 U 撤销　 R 重开　 M 返回主菜单");
    row(539,L"模式",L"C 经典棋盘　 S 同盘演示　 D 实例演示（← → 切换）");
}

void menu_button(Graphics &g,const UI &u,Button b,const wchar_t *text)
{
    const Box &r=ui_buttons[b];
    bool home=b==TO_MENU || b==MENU_RULES || b==MENU_QUIT;
    bool active=ui_enabled(&u,b) && (b==u.hot || (u.keyboard && b==u.menuFocus));
    bool down=active && b==u.pressed;
    float x=(float)r.x,y=(float)r.y+(down?3:0),w=(float)r.w,h=(float)r.h;
    float cx=x+w/2,cy=y+h/2,radius=home?11.f:16.f;
    if (b==MENU_PLAY) {
        box(g,x,y+5,w,h,21,0xff8f4c22,0xff60294a);
        box(g,x,y,w,h,21,active?0xfffffff1:0xffffeda8,active?0xffffbe58:0xffeca34d,ivory,2);
        box(g,x+5,y+5,w-10,h-10,17,0,0,0xffa76830,1);
        for(int d:{-1,1}) diamond(g,cx+d*122,cy,5,0xff864930);
        label(g,text,cx,cy-1,27,0xff372041,true);
        return;
    }
    if (!down) box(g,x,y+5,w,h,radius,0x6d0b1538,0xcf0a1234);
    ARGB start=active?0xff608bee:home?0xee364f8c:0xff4b6ec6;
    ARGB end=active?0xff294688:home?0xee1a2c56:0xff1b2d5f;
    box(g,x,y,w,h,radius,down?end:start,down?start:end,
        active?gold:0xfff3d091,home?1.25f:1.9f);
    if (!home) {
        box(g,x+4,y+4,w-8,h-8,radius-4,0,0,0x9279adff,1.15f);
        line(g,x+radius,y+5,x+w-radius,y+5,0x4acff3ff,1);
        if (active) {
            sparkle(g,x-22,cy,8,gold);
            sparkle(g,x+w+22,cy,8,gold);
        }
    }
    float size=home?18.f:22.f;
    label(g,text,cx,cy+1,size,0xaa0c1840,true);
    label(g,text,cx,cy-1,size,active?ivory:0xfff1faff,true);
}


Page cached_page;
void static_layer(int w,int h,Page page)
{
    cached_page=page;
    buffer.reset(new Bitmap(w,h,PixelFormat32bppPARGB));
    backdrop.reset(new Bitmap(w,h,PixelFormat32bppPARGB));
    Graphics g(backdrop.get());
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.DrawImage(valley.get(),0,0,w,h);
    if (page!=PAGE_BOARD) {
        prepare(g,w,h);

        if (page==PAGE_RULES) rules_art(g);
        else menu_art(g);
        return;
    }
    prepare(g,w,h);
    board(g);
    title(g);
    panel(g);
}

void icon(Graphics &g,Button b,float x,float y,ARGB color)
{
    Pen p(color,2.3f);
    p.SetStartCap(LineCapRound);
    p.SetEndCap(LineCapRound);
    p.SetLineJoin(LineJoinRound);
    if (b==HINT) {
        g.DrawArc(&p,x-9,y-12,18.f,18.f,120.f,300.f);
        line(g,x-4.5f,y+5,x-4,y+7,color,2);
        line(g,x+4.5f,y+5,x+4,y+7,color,2);
        line(g,x-4,y+7,x+4,y+7,color,2);
        line(g,x-3,y+11,x+3,y+11,color,2);
        line(g,x,y+5,x,y+1,color,2);
        line(g,x-3,y-2,x,y+1,color,2);
        line(g,x+3,y-2,x,y+1,color,2);
        for (int i:{-1,1}) {
            line(g,x+12*i,y-3,x+15*i,y-3,color,2);
            line(g,x+10*i,y-11,x+12*i,y-13,color,2);
        }
    } else if (b==UNDO) {
        PointF pts[]={{x-4,y-10},{x-10,y-4},{x-4,y+2}};
        g.DrawLines(&p,pts,3);
        line(g,x-9,y-4,x+3,y-4,color,2.3f);
        g.DrawArc(&p,x-3,y-4,12.f,12.f,-90.f,180.f);
        line(g,x-3,y+8,x+3,y+8,color,2.3f);
    } else if (b==PREV || b==NEXT) {
        float dir=b==PREV?-1.f:1.f;
        SolidBrush fill(color);
        PointF pts[]={{x+4.f*dir,y},{x-4.f*dir,y-7.f},{x-4.f*dir,y+7.f}};
        g.FillPolygon(&fill,pts,3);
        line(g,x-11.f*dir,y,x+11.f*dir,y,color,2);
    } else {
        g.DrawArc(&p,x-9,y-9,18.f,18.f,-52.f,304.f);
        PointF pts[]={{x+7,y-12},{x+7,y-6},{x+1,y-6}};
        g.DrawLines(&p,pts,3);
    }
}

void button(Graphics &g,const UI &u,Button b,const wchar_t *name)
{
    const Box &r=ui_buttons[b];
    bool enabled=ui_enabled(&u,b), over=enabled && b==u.hot;
    bool pressed=over && b==u.pressed;
    float x=(float)r.x,y=(float)r.y+(pressed?3:0),w=(float)r.w,h=(float)r.h;
    float cx=x+w/2,cy=y+h/2;
    if (b==CLASSIC || b==SHOWCASE || b==DEMO) {
        bool active=u.mode==b;
        if (active) line(g,cx-40,237,cx+40,237,gold,2.5f);
        label(g,name,cx,cy-2,18,active?gold:over?ivory:mist,active);
        return;
    }
    bool primary=b==HINT;
    ARGB top=primary?0xff475eaa:0xfa253870;
    ARGB bottom=primary?0xff334889:0xfa1a295a;
    ARGB edge=primary?0xffa4b7eb:0xff879fdc;
    ARGB text=primary?ivory:0xfff1f3ff;
    if (!enabled) {
        top=0xeb263460; bottom=0xeb202d59;
        text=0xff98a9d0; edge=0x986d83ba;
    } else if (over) {
        top=0xff526db4; bottom=0xff394f97;
        edge=0xffffdf98;
    }
    if (!pressed) box(g,x,y+3,w,h,9,0x90152049,0xad121b41);
    box(g,x,y,w,h,9,top,bottom,edge,1.4f);
    icon(g,b,cx-(primary?33:27),cy,text);
    label(g,name,cx+14,cy-1,primary?20.f:18.f,text,primary);
}

void status(Graphics &g,const UI &u)
{
    wchar_t msg[100]={};
    ARGB color=ivory;
    const wchar_t *demo=u.mode==DEMO?ui_demo_name(&u):L"";
    if (u.phase==SWAP) {
        if (u.mode==DEMO) swprintf(msg,100,L"%ls  交换中…",demo);
        else swprintf(msg,100,L"交换中…");
    } else if (u.phase==ROLLBACK || u.notice==REJECTED) {
        if (u.mode==DEMO) swprintf(msg,100,L"%ls  无法演示",demo);
        else {
            swprintf(msg,100,L"未形成三连，宝石已换回原位");
            color=0xffffbeaa;
        }
    } else if (ui_busy(&u)) {
        if (u.mode==DEMO) {
            const wchar_t *action=u.phase==CLEARING?L"消除":L"下落";
            swprintf(msg,100,L"%ls  %ls中  +%d 分",demo,action,u.demoScore);
        } else {
            const wchar_t *action=u.phase==CLEARING?L"消除":u.phase==DROPPING?L"下落":L"补充";
            swprintf(msg,100,L"第 %d 轮　%ls中　+%d 分",u.round+1,action,
                     u.log.cleared[u.round]*GEM_POINTS);
        }
        color=gold;
    } else if (ui_enabled(&u,u.hot) && u.hot!=u.mode &&
               !(u.notice==ADVICE && u.hot==HINT) && !(u.notice==UNDONE && u.hot==UNDO)) {
        switch (u.hot) {
        case TO_MENU: swprintf(msg,100,L"M  返回主菜单，保留当前进度"); break;
        case HINT: swprintf(msg,100,L"H  查看首轮消除最多的走法"); break;
        case CLASSIC: swprintf(msg,100,L"C  切换到经典棋盘，分数和历史将重置"); break;
        case SHOWCASE: swprintf(msg,100,L"S  切换到同盘演示，分数和历史将重置"); break;
        case DEMO: swprintf(msg,100,L"D  切换到实例演示（A01-A10）"); break;
        case PREV: swprintf(msg,100,L"←  上一例：A01-A10 循环切换"); break;
        case NEXT: swprintf(msg,100,L"→  下一例：A01-A10 循环切换"); break;
        case UNDO: swprintf(msg,100,L"U  撤销上一步及其全部连消"); break;
        case RESTART:
            if (u.mode==DEMO) swprintf(msg,100,L"R  重新播放当前预设");
            else swprintf(msg,100,L"R  重置当前棋盘、分数和历史");
            break;
        default: break;
        }
    } else if (u.mode==DEMO) {
        if (u.notice==FINISHED)
            swprintf(msg,100,L"%ls：消除 %d 颗，得 %d 分。点上一例/下一例继续",
                     demo,u.demoCount,u.demoScore);
        else
            swprintf(msg,100,L"%ls  %d×%d 独立棋盘演示",demo,u.demoRows,u.demoCols);
    } else switch (u.notice) {
    case GUIDE: swprintf(msg,100,L"点击或拖动相邻宝石，横竖连成三颗同色即可消除"); break;
    case CHOSEN:
        swprintf(msg,100,L"选中了第 %d 行第 %d 列。再点一次取消，点相邻格交换",
                 u.selected.row+1,u.selected.col+1); break;
    case RESELECTED: swprintf(msg,100,L"已改选。只能交换上下或左右相邻的宝石"); break;
    case ADVICE:
        swprintf(msg,100,L"交换 (%d, %d) 和 (%d, %d)，首轮可得 %d 分",
             u.advice.a.row+1,u.advice.a.col+1,u.advice.b.row+1,u.advice.b.col+1,
             u.best_count*GEM_POINTS); break;
    case FINISHED:
        swprintf(msg,100,L"%d 轮共消除 %lld 颗宝石，获得 %lld 分",u.log.rounds,
            (long long)(u.game.now.score-u.before.score)/GEM_POINTS,
            (long long)(u.game.now.score-u.before.score)); color=gold; break;
    case UNDONE: swprintf(msg,100,L"已撤销上一步，棋盘和分数已恢复"); break;
    case NO_MOVES: swprintf(msg,100,L"没有可行走法，请撤销或重开"); break;
    case STACK_FULL: swprintf(msg,100,L"已达到 32 步上限，请撤销或重开"); break;
    case TOO_MANY_ROUNDS: swprintf(msg,100,L"连消轮数超过上限，已恢复原局面"); break;
    default: swprintf(msg,100,L"无法交换，请重新选择"); break;
    }
    // 在湖面上描边显示短提示，不占用棋盘区域。
    FontFamily font(sans);
    GraphicsPath text;
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    text.AddString(msg,-1,&font,FontStyleBold,18,PointF(middle,683),&fmt);
    Pen outline(0xee0b1339,4);
    outline.SetLineJoin(LineJoinRound);
    SolidBrush brush(color);
    g.DrawPath(&outline,&text);
    g.FillPath(&brush,&text);
}

void stats(Graphics &g,const Frame &f)
{
    wchar_t num[32];
    swprintf(num,32,L"%lld",(long long)f.score);
    label(g,num,side,323,62,gold,true,latin);
    swprintf(num,32,L"%d",f.steps);
    label(g,num,side-34,385,25,ivory,true,latin);
    swprintf(num,32,L"%d",f.chain);
    label(g,num,side+87,385,25,ivory,true,latin);
}

void mark(Graphics &g,Pos p,ARGB color,ARGB tint,float width)
{
    if (!ui_inside(p)) return;
    box(g,GRID_X+p.col*TILE+3.f,GRID_Y+p.row*TILE+3.f,TILE-6,TILE-6,5,
        tint,tint,color,width);
}

void playfield(Graphics &g,const UI &u,const Frame &f)
{
    if (!ui_busy(&u)) {
        if (u.keyboard) mark(g,u.cursor,0xff94eeff,0x3022ffff,2);
        else if (ui_enabled(&u,HINT)) mark(g,u.hover,0xbbe4ffff,0x21bbfaff,2);
        if (u.notice==ADVICE) {
            mark(g,u.advice.a,gold,0x4bffb719,3);
            mark(g,u.advice.b,gold,0x4bffb719,3);
        }
        if (u.phase==SELECTED) mark(g,u.selected,0xfffef593,0x58ffbb22,4);
        mark(g,u.down,ivory,0x40ffed7c,3);
    }
    if (u.mode==DEMO) {
        SolidBrush dim(0x76030a20);
        if (u.demoCols<N)
            g.FillRectangle(&dim,GRID_X+u.demoCols*TILE,GRID_Y,(N-u.demoCols)*TILE,N*TILE);
        if (u.demoRows<N)
            g.FillRectangle(&dim,GRID_X,GRID_Y+u.demoRows*TILE,u.demoCols*TILE,(N-u.demoRows)*TILE);
        Pen frame(gold,2);
        g.DrawRectangle(&frame,GRID_X,GRID_Y,u.demoCols*TILE,u.demoRows*TILE);
    }
    GraphicsState save=g.Save();
    g.SetClip(Rect(GRID_X,GRID_Y,TILE*N,TILE*N));
    for (int i=0;i<f.count;++i) {
        const Jewel &j=f.pieces[i];
        const char *id="RGYBP";
        const char *match=std::strchr(id,j.color);
        if (!match || !j.color) continue;
        int type=(int)(match-id);
        float x=GRID_X+TILE*(j.col+.5f),y=GRID_Y+TILE*(j.row+.5f);
        const float widths[]={79,78,80,78,75};
        const float shifts[]={0,1,2,-1,1};
        float d=widths[type]*j.scale;
        y+=shifts[type];
        if (d>1) {
            SolidBrush shade(0x67030a21);
            g.FillEllipse(&shade,x-.32f*d,y+.29f*d,.64f*d,.13f*d);
            g.DrawImage(jewels[type].get(),RectF(x-d/2,y-d/2,d,d));
        }
        if (j.burst>0) {
            float t=j.burst, r=8+37*t;
            ARGB light=(ARGB(255*(1-t))<<24)|0xfff0a4;
            Pen ring(light,3*(1-t));
            g.DrawEllipse(&ring,x-r,y-r,2*r,2*r);
            for (int k=0;k<8;++k) {
                float a=.785398f*k+t;
                sparkle(g,x+cosf(a)*r,y+sinf(a)*r,12*(1-t),light);
            }
            sparkle(g,x,y,29*sinf(t*3.14159f),0xfffff6dc);
        }
    }
    g.Restore(save);
    if (u.notice==ADVICE) {
        float x=GRID_X+(u.advice.a.col+u.advice.b.col+1)*TILE*.5f;
        float y=GRID_Y+(u.advice.a.row+u.advice.b.row+1)*TILE*.5f;
        box(g,x-15,y-15,30,30,15,ivory,gold,0xff8c5410);
        label(g,u.advice.a.row==u.advice.b.row?L"↔":L"↕",x,y-1,21,0xff402235,true,L"Segoe UI Symbol");
    }
}
} // namespace

int draw_start()
{
    GdiplusStartupInput options;
    if (GdiplusStartup(&token,&options,nullptr)!=Ok) return 0;
    valley=resource(101);
    Picture sheet=resource(102);
    if (!valley || !sheet) return 0;
    // 原图 3 列 2 行，先一次性缩小，避免在每帧重采样整张图。
    for (int i=0;i<6;++i) {
        jewels[i].reset(new Bitmap(160,160,PixelFormat32bppPARGB));
        Graphics g(jewels[i].get());
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        if (g.DrawImage(sheet.get(),Rect(0,0,160,160),i%3*512,i/3*512,512,512,UnitPixel)!=Ok) return 0;
    }
    return 1;
}

void draw_stop()
{
    buffer.reset();
    backdrop.reset();
    valley.reset();
    for (auto &j:jewels) j.reset();
    if (token) GdiplusShutdown(token);
    token=0;
}

HICON draw_icon()
{
    HICON icon=nullptr;
    jewels[5]->GetHICON(&icon);
    return icon;
}

void draw_to_logical(int w,int h,int *x,int *y)
{
    float s=zoom(w,h);
    if (s<=0) { *x=*y=-1; return; }
    *x=(int)floorf((*x-(w-s*VIEW_W)/2)/s);
    *y=(int)floorf((*y-(h-s*VIEW_H)/2)/s);
}

void draw_window(HDC dc,int w,int h,const UI *ui)
{
    if (!backdrop || cached_page!=ui->page ||
        (int)backdrop->GetWidth()!=w || (int)backdrop->GetHeight()!=h)
        static_layer(w,h,ui->page);
    {
        Graphics g(buffer.get());
        g.DrawImage(backdrop.get(),0,0,w,h);
        prepare(g,w,h);
        if (ui->page==PAGE_MENU) {
            preview(g,*ui);
            menu_button(g,*ui,MENU_PLAY,ui->resume?L"继续游戏":L"开始游戏");
            menu_button(g,*ui,MENU_RULES,L"游戏说明");
            menu_button(g,*ui,MENU_QUIT,L"退出游戏");
        } else if (ui->page==PAGE_RULES) {
            menu_button(g,*ui,RULES_BACK,L"返回主菜单");
        } else {
            Frame f;
            ui_frame(ui,&f);
            playfield(g,*ui,f);
            stats(g,f);
            button(g,*ui,CLASSIC,L"经典棋盘");
            button(g,*ui,SHOWCASE,L"同盘演示");
            button(g,*ui,DEMO,L"实例演示");
            if (ui->mode==DEMO) {
                wchar_t cap[64];
                swprintf(cap,64,L"%ls  %d×%d",ui_demo_name(ui),ui->demoRows,ui->demoCols);
                label(g,cap,side,411,15,ivory,true);
                button(g,*ui,PREV,L"上一例");
                button(g,*ui,NEXT,L"下一例");
            }
            button(g,*ui,HINT,L"提示");
            button(g,*ui,UNDO,L"撤销");
            button(g,*ui,RESTART,L"重开");
            menu_button(g,*ui,TO_MENU,L"主菜单");
            status(g,*ui);
        }
    }
    Graphics screen(dc);
    screen.DrawImage(buffer.get(),0,0,w,h);
}


