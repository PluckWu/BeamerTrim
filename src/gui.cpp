#include "trim.h"
#include <windows.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <gdiplus.h>
#include <thread>
#include <wrl/client.h>
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {
using namespace Gdiplus;
using std::wstring;
constexpr UINT Finished = WM_APP + 1;
constexpr int Width = 408, Height = 232;
constexpr COLORREF Background = RGB(247,247,247);
enum Control { Input = 100, Folder, Reset, Go };
HWND mainWindow, tip, buttons[4]{}, hovered;
HBRUSH background;
bool zh, busy = false, done = false;
int dpi;
wstring source, destination;
std::thread worker;
Result result;

const wchar_t* lang(const wchar_t* cn, const wchar_t* en) { return zh ? cn : en; }
HWND button(int id) { return buttons[id - Input]; }
int px(int unit) { return MulDiv(unit, dpi, 96); }

void layout() {
    auto move = [](int id, int x, int y, int w, int h) {
        MoveWindow(button(id), px(x), px(y), px(w), px(h), TRUE);
    };
    move(Input, 18, 18, 372, 138);
    move(Folder, 18, 170, destination.empty() ? 232 : 184, 44);
    move(Reset, 208, 170, 42, 44);
    move(Go, 262, 170, 128, 44);
    ShowWindow(button(Reset), destination.empty() ? SW_HIDE : SW_SHOWNA);
}

void refresh() {
    auto input = source.empty() ? lang(L"选择或拖入 PDF", L"Choose or drop a PDF") : PathFindFileNameW(source.c_str());
    auto dir = destination.empty() ? lang(L"与原文件同目录", L"Same folder as PDF") : destination.c_str();
    SetWindowTextW(button(Input), input);
    SetWindowTextW(button(Folder), dir);
    SetWindowTextW(button(Reset), lang(L"恢复默认目录", L"Reset folder"));
    wstring action = busy ? lang(L"处理中…", L"Trimming…") : L"Trim";
    if (done) action = std::to_wstring(result.before) + L" → " + std::to_wstring(result.after);
    SetWindowTextW(button(Go), action.c_str());
    for (HWND b : buttons) {
        EnableWindow(b, !busy);
        InvalidateRect(b, nullptr, FALSE);
    }
    layout();
}

void rounded(Graphics& g, RectF r, float radius, ARGB fill, ARGB border, bool dashed = false) {
    GraphicsPath path;
    float d = 2 * radius, x = r.X, y = r.Y, right = r.GetRight()-d, bottom = r.GetBottom()-d;
    path.AddArc(x,y,d,d,180,90);
    path.AddArc(right,y,d,d,270,90);
    path.AddArc(right,bottom,d,d,0,90);
    path.AddArc(x,bottom,d,d,90,90);
    path.CloseFigure();
    SolidBrush brush(fill);
    g.FillPath(&brush, &path);
    Pen pen(border, dashed ? 1.4f : 1.f);
    if (dashed) { REAL dash[]{4,3}; pen.SetDashPattern(dash,2); }
    g.DrawPath(&pen, &path);
}

bool containsCJK(const wchar_t* text) {
    for (; *text; ++text)
        if (*text >= 0x3400 && *text <= 0x9fff) return true;
    return false;
}

void drawButton(const DRAWITEMSTRUCT& item) {
    const int id = item.CtlID;
    const bool hot = hovered == item.hwndItem || (item.itemState & ODS_SELECTED);
    const int w = item.rcItem.right, h = item.rcItem.bottom;
    HDC dc = CreateCompatibleDC(item.hDC);
    auto bitmap = CreateCompatibleBitmap(item.hDC, w, h);
    auto old = SelectObject(dc, bitmap);
    FillRect(dc, &item.rcItem, background);
    const float scale = dpi / 96.f;
    const float width = w / scale, height = h / scale, cx = width/2;
    const bool primary = id == Go, drop = id == Input;
    const ARGB accent = 0xff292929, white = 0xffffffff;
    const ARGB face = done ? 0xff484848 : hot ? 0xff151515 : accent;
    {
        Graphics g(dc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.ScaleTransform(scale, scale);
        bool focus = (item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT);
        rounded(g, {1,1,width-2,height-2}, drop ? 13.f : 9.f,
                primary ? face : hot ? 0xfff1f1f1 : white,
                primary ? face : hot || focus ? accent : drop ? 0xffb6b6b6 : 0xffd9d9d9, drop);
        Pen pen(primary ? white : id == Folder ? 0xff494949 : accent, 1.65f);
        pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        pen.SetLineJoin(LineJoinRound);
        if (drop) {
            g.TranslateTransform(cx-21, 29.f);
            rounded(g,{3,0,31,40},5,0xfff3f3f3,accent);
            g.DrawLine(&pen,11,11,26,11);
            g.DrawLine(&pen,11,18,22,18);
            g.DrawLine(&pen,11,25,16,25);
            SolidBrush dot(accent);
            g.FillEllipse(&dot,21,23,23,23);
            Pen edge(white, 2.f);
            g.DrawEllipse(&edge,21,23,23,23);
            if (source.empty()) {
                g.DrawLine(&edge,28,34,37,34);
                g.DrawLine(&edge,32,30,32,39);
            } else {
                Point check[]{{28,34},{31,37},{37,31}};
                g.DrawLines(&edge,check,3);
            }
        } else if (id == Folder) {
            Point folder[]{{14,16},{20,16},{23,19},{31,19},{31,29},{14,29},{14,16}};
            g.DrawLines(&pen, folder, 7);
            g.DrawLine(&pen,15,21,30,21);
            int x = int(width)-20;
            Point arrow[]{{x-4,21},{x,25},{x+4,21}};
            g.DrawLines(&pen,arrow,3);
        } else if (id == Reset) {
            g.DrawLine(&pen,16,17,26,27);
            g.DrawLine(&pen,26,17,16,27);
        } else if (!busy && !done) {
            g.DrawEllipse(&pen,32,14,6,6);
            g.DrawEllipse(&pen,32,24,6,6);
            g.DrawLine(&pen,37,19,49,29);
            g.DrawLine(&pen,37,25,49,15);
        }
        if (focus && primary) rounded(g,{4,4,width-8,height-8},6,0,white,true);
    }
    if (id != Reset) {
        wchar_t text[1024];
        GetWindowTextW(item.hwndItem, text, ARRAYSIZE(text));
        const auto family = containsCJK(text) ? L"Microsoft YaHei UI" : L"Segoe UI";
        auto font = CreateFontW(-px(id == Folder ? 14 : 16),0,0,0,
            id == Folder ? FW_NORMAL : FW_SEMIBOLD, FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,family);
        auto prev = SelectObject(dc,font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, primary ? RGB(255,255,255) : RGB(35,35,35));
        RECT r{px(10),0,w-px(10),h};
        if (drop) r = {px(20),px(78),w-px(20),px(112)};
        if (primary && !busy && !done) r.left += px(26);
        if (id == Folder) { r.left = px(42); r.right = w-px(36); }
        DrawTextW(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_PATH_ELLIPSIS|
                  DT_END_ELLIPSIS|(id == Folder ? DT_LEFT : DT_CENTER));
        SelectObject(dc,prev);
        DeleteObject(font);
    }
    BitBlt(item.hDC,0,0,w,h,dc,0,0,SRCCOPY);
    SelectObject(dc,old);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

LRESULT CALLBACK buttonProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_MOUSEMOVE && hovered != hwnd) {
        hovered = hwnd;
        TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0};
        TrackMouseEvent(&track);
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    if (msg == WM_MOUSELEAVE) {
        if (hovered == hwnd) hovered = nullptr;
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    if (msg == WM_SETCURSOR) { SetCursor(LoadCursorW(nullptr,IDC_HAND)); return TRUE; }
    return DefSubclassProc(hwnd,msg,wp,lp);
}

void choose(bool folder) {
    using Microsoft::WRL::ComPtr;
    ComPtr<IFileOpenDialog> dialog;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog)))) return;
    dialog->SetOptions(FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_DONTADDTORECENT |
                       (folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
    dialog->SetTitle(folder ? lang(L"选择输出目录",L"Choose output folder") : lang(L"选择 PDF",L"Choose PDF"));
    COMDLG_FILTERSPEC filter{L"PDF",L"*.pdf"};
    if (!folder) dialog->SetFileTypes(1,&filter);
    ComPtr<IShellItem> item;
    PWSTR path = nullptr;
    if (SUCCEEDED(dialog->Show(mainWindow)) && SUCCEEDED(dialog->GetResult(&item)) &&
        SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))) {
        (folder ? destination : source) = path;
        CoTaskMemFree(path);
        done = false;
        refresh();
    }
}

void error(const wchar_t* message) {
    MessageBoxW(mainWindow,message,L"BeamerTrim",MB_OK | MB_ICONWARNING);
}

void run() {
    if (source.empty()) { choose(false); if (source.empty()) return; }
    KillTimer(mainWindow,1);
    done = false;
    busy = true;
    refresh();
    worker = std::thread([] {
        try { result = trim(source,destination); }
        catch (...) { result = {Error::copy}; }
        PostMessageW(mainWindow,Finished,0,0);
    });
}

void finish() {
    worker.join();
    busy = false;
    done = result.error == Error::none;
    refresh();
    if (done) SetTimer(mainWindow,1,4500,nullptr);
    else if (result.error == Error::output)
        error(lang(L"无法保存文件，请选择其他目录。", L"Can't save the PDF. Choose another folder."));
    else if (result.error == Error::copy)
        error(lang(L"无法复制 PDF 页面。", L"Couldn't copy the PDF pages."));
    else error(lang(L"无法读取 PDF，请检查文件是否损坏或加密。",L"Can't read this PDF. It may be damaged or encrypted."));
}

const wchar_t* tooltip(HWND control) {
    if (control == button(Input)) return source.empty() ?
        lang(L"选择一个 Beamer PDF",L"Choose a Beamer PDF") : source.c_str();
    if (control == button(Folder)) return destination.empty() ?
        lang(L"选择输出目录",L"Choose output folder") : destination.c_str();
    if (control == button(Reset)) return lang(L"恢复默认目录",L"Reset folder");
    return done ? result.file.c_str() : lang(L"仅保留每组的最后一页",L"Keep the last page of each overlay sequence");
}

RECT bounds(DWORD style) {
    RECT r{0,0,px(Width),px(Height)};
    AdjustWindowRectExForDpi(&r,style,FALSE,0,dpi);
    return r;
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        mainWindow = hwnd;
        tip = CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                               0,0,0,0,hwnd,nullptr,nullptr,nullptr);
        SendMessageW(tip,TTM_SETMAXTIPWIDTH,0,px(440));
        for (int id = Input; id <= Go; ++id) {
            HWND b = CreateWindowW(L"BUTTON",L"",WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
                                    0,0,0,0,hwnd,HMENU(INT_PTR(id)),nullptr,nullptr);
            buttons[id-Input] = b;
            SetWindowSubclass(b,buttonProc,1,0);
            TOOLINFOW info{sizeof(info)};
            info.uFlags = TTF_IDISHWND|TTF_SUBCLASS;
            info.hwnd = hwnd;
            info.uId = UINT_PTR(b);
            info.lpszText = LPSTR_TEXTCALLBACKW;
            SendMessageW(tip,TTM_ADDTOOLW,0,LPARAM(&info));
        }
        DragAcceptFiles(hwnd,TRUE);
        refresh();
        return 0;
    }
    case WM_DPICHANGED: {
        dpi = HIWORD(wp);
        SendMessageW(tip,TTM_SETMAXTIPWIDTH,0,px(440));
        auto pos = reinterpret_cast<RECT*>(lp);
        RECT r = bounds(GetWindowLongW(hwnd,GWL_STYLE));
        SetWindowPos(hwnd,nullptr,pos->left,pos->top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER);
        layout();
        return 0;
    }
    case WM_DRAWITEM: drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lp)); return TRUE;
    case WM_NOTIFY: {
        auto data = reinterpret_cast<NMTTDISPINFOW*>(lp);
        if (data->hdr.code == TTN_GETDISPINFOW)
            data->lpszText = const_cast<wchar_t*>(tooltip(HWND(data->hdr.idFrom)));
        return 0;
    }
    case WM_DROPFILES: {
        HDROP drop = HDROP(wp);
        wchar_t path[32768]{};
        if (!busy && DragQueryFileW(drop,0xffffffff,nullptr,0) == 1)
            DragQueryFileW(drop,0,path,ARRAYSIZE(path));
        DragFinish(drop);
        if (busy) return 0;
        if (_wcsicmp(PathFindExtensionW(path),L".pdf") || (GetFileAttributesW(path)&FILE_ATTRIBUTE_DIRECTORY)) {
            error(lang(L"请拖入一个 PDF 文件。",L"Drop one PDF file."));
        } else {
            source = path;
            done = false;
            refresh();
        }
        return 0;
    }
    case WM_COMMAND:
        if (!busy && HIWORD(wp) == BN_CLICKED) {
            switch (LOWORD(wp)) {
            case Input: choose(false); break;
            case Folder: choose(true); break;
            case Reset: destination.clear(); done = false; refresh(); SetFocus(button(Folder)); break;
            case Go: run(); break;
            }
        }
        return 0;
    case Finished: finish(); return 0;
    case WM_TIMER: KillTimer(hwnd,1); done = false; refresh(); return 0;
    case WM_CLOSE: if (busy) return 0; break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_WIN95_CLASSES};
    InitCommonControlsEx(&controls);
    ULONG_PTR token;
    GdiplusStartupInput options;
    GdiplusStartup(&token,&options,nullptr);
#if defined(BEAMERTRIM_ZH)
    zh = true;
#elif defined(BEAMERTRIM_EN)
    zh = false;
#else
    zh = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE;
#endif
    int argc;
    auto args = CommandLineToArgvW(GetCommandLineW(),&argc);
    if (args && argc == 2 && !_wcsicmp(PathFindExtensionW(args[1]),L".pdf")) {
        wchar_t full[32768];
        DWORD len = GetFullPathNameW(args[1],ARRAYSIZE(full),full,nullptr);
        if (len && len < ARRAYSIZE(full)) source = full;
    }
    LocalFree(args);
    background = CreateSolidBrush(Background);
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(instance,MAKEINTRESOURCEW(101));
    wc.hCursor = LoadCursorW(nullptr,IDC_ARROW);
    wc.hbrBackground = background;
    wc.lpszClassName = L"BeamerTrim";
    RegisterClassW(&wc);
    dpi = GetDpiForSystem();
    DWORD style = WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r = bounds(style), area;
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    int w = r.right-r.left, h = r.bottom-r.top;
    HWND window = CreateWindowW(wc.lpszClassName,L"BeamerTrim",style,(area.left+area.right-w)/2,
        (area.top+area.bottom-h)/2,w,h,nullptr,nullptr,instance,nullptr);
    if (!window) return 1;
    ShowWindow(window,show);
    MSG msg;
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && !busy) {
            auto focus = GetFocus();
            SendMessageW(focus && focus != window ? focus : button(Go),BM_CLICK,0,0);
        } else if (!IsDialogMessageW(window,&msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    GdiplusShutdown(token);
    CoUninitialize();
    return 0;
}
