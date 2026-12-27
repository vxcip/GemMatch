#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include "draw.h"

static UI game_ui;
static ULONGLONG last_tick;
static int tracking;

static void update_timer(HWND window)
{
    if (ui_animating(&game_ui)) {
        if (!last_tick) {
            last_tick = GetTickCount64();
            if (!SetTimer(window,1,15,NULL)) ui_advance(&game_ui,100000);
        }
    } else if (last_tick) {
        KillTimer(window,1);
        last_tick = 0;
    }
    InvalidateRect(window,NULL,FALSE);
}

static void key_down(WPARAM key)
{
    switch (key) {
    case VK_ESCAPE: ui_back(&game_ui); break;
    case 'M': ui_action(&game_ui,TO_MENU); break;
    case VK_UP: ui_key(&game_ui,-1,0); break;
    case VK_DOWN: ui_key(&game_ui,1,0); break;
    case VK_LEFT: ui_key(&game_ui,0,-1); break;
    case VK_RIGHT: ui_key(&game_ui,0,1); break;
    case VK_SPACE: case VK_RETURN: ui_key(&game_ui,0,0); break;
    case 'H': ui_action(&game_ui,HINT); break;
    case 'U': ui_action(&game_ui,UNDO); break;
    case 'R': ui_action(&game_ui,RESTART); break;
    case 'S': ui_action(&game_ui,SHOWCASE); break;
    case 'C': ui_action(&game_ui,CLASSIC); break;
    case 'D': ui_action(&game_ui,DEMO); break;
    }
}

static LRESULT CALLBACK events(HWND window, UINT msg, WPARAM wp, LPARAM lp)
{
    RECT client;
    switch (msg) {
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize = (POINT){800,560};
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window,&paint);
        GetClientRect(window,&client);
        if (client.right && client.bottom)
            draw_window(dc,client.right,client.bottom,&game_ui);
        EndPaint(window,&paint);
        return 0;
    }
    case WM_TIMER: {
        if (!last_tick || wp != 1) return 0;
        ULONGLONG now = GetTickCount64();
        ULONGLONG dt = now-last_tick;
        last_tick = now;
        ui_advance(&game_ui,(int)(dt>100?100:dt));
        break;
    }
    case WM_KEYDOWN:
        if ((lp & (1L<<30)) && (wp<VK_LEFT || wp>VK_DOWN)) return 0;
        key_down(wp);
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        GetClientRect(window,&client);
        draw_to_logical(client.right,client.bottom,&x,&y);
        if (msg==WM_LBUTTONDOWN) {
            SetCapture(window);
            ui_press(&game_ui,x,y);
        } else if (msg==WM_LBUTTONUP) {
            ui_release(&game_ui,x,y);
            if (GetCapture()==window) ReleaseCapture();
        } else {
            if (!tracking) {
                TRACKMOUSEEVENT track = {sizeof(track),TME_LEAVE,window,0};
                tracking = TrackMouseEvent(&track);
            }
            Pos prev = game_ui.hover;
            Button old = game_ui.hot;
            int keyboard = game_ui.keyboard;
            ui_hover(&game_ui,x,y);
            int hand = ui_enabled(&game_ui,game_ui.hot) ||
                (ui_inside(game_ui.hover) && ui_enabled(&game_ui,HINT));
            if (hand) SetCursor(LoadCursor(NULL,IDC_HAND));
            if (ui_equal(prev,game_ui.hover) && old==game_ui.hot && keyboard==game_ui.keyboard) return 0;
        }
        break;
    }
    case WM_RBUTTONDOWN:
        if (game_ui.page == PAGE_RULES) ui_back(&game_ui);
        else ui_cancel(&game_ui);
        break;
    case WM_CAPTURECHANGED: ui_unpress(&game_ui); break;
    case WM_KILLFOCUS:
    case WM_CANCELMODE:
        ui_unpress(&game_ui);
        if (GetCapture()==window) ReleaseCapture();
        break;
    case WM_MOUSELEAVE:
        tracking = 0;
        ui_hover(&game_ui,-1,-1);
        break;
    case WM_DESTROY:
        KillTimer(window,1);
        PostQuitMessage(0);
        return 0;
    default: return DefWindowProcW(window,msg,wp,lp);
    }
    if (game_ui.page == PAGE_QUIT) {
        DestroyWindow(window);
        return 0;
    }
    update_timer(window);
    return 0;
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE prev,LPSTR args,int show)
{
    (void)prev;
    (void)args;
    SetProcessDPIAware();
    if (!draw_start()) {
        MessageBoxW(NULL,L"无法加载图形资源，请检查程序是否完整。",L"宝石消消乐",MB_ICONERROR);
        draw_stop();
        return 1;
    }
    ui_start(&game_ui);
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = events;
    wc.hCursor = LoadCursor(NULL,IDC_ARROW);
    wc.hIcon = draw_icon();
    wc.lpszClassName = L"GemMatchWindow";
    RegisterClassW(&wc);

    RECT area, rect = {0,0,VIEW_W,VIEW_H};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    int width = area.right-area.left, height = area.bottom-area.top;
    HDC dc = GetDC(NULL);
    int dpi = GetDeviceCaps(dc,LOGPIXELSX);
    ReleaseDC(NULL,dc);
    int w = min(VIEW_W*dpi/96,min(width-40,(height-76)*VIEW_W/VIEW_H));
    rect.right=w;
    rect.bottom=w*VIEW_H/VIEW_W;
    AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    w = rect.right-rect.left;
    int h = rect.bottom-rect.top;
    HWND window = CreateWindowW(wc.lpszClassName,L"宝石消消乐 第四版  ·  Gem Match",
        WS_OVERLAPPEDWINDOW,area.left+(width-w)/2,area.top+(height-h)/2,
        w,h,NULL,NULL,instance,NULL);
    if (window) {
        ShowWindow(window,show);
        MSG message;
        while (GetMessageW(&message,NULL,0,0)>0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    UnregisterClassW(wc.lpszClassName,instance);
    if (wc.hIcon) DestroyIcon(wc.hIcon);
    draw_stop();
    return window ? 0 : 1;
}
