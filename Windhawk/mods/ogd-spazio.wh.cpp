// ==WindhawkMod==
// @id              ogd-spazio
// @name            OGD Spazio del disco nelle cartelle
// @description     Nelle finestre di Esplora file, in basso a destra: spazio libero del disco che stai guardando, con una barretta colorata
// @version         2.0.1.10-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -lgdiplus -lole32 -lshell32 -luser32 -luuid
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Spazio del disco nelle cartelle

Parte del pacchetto mod #OGD di **OGD Modern Retro Theme**. In ogni finestra di
Esplora file, sulla riga in basso (quella con "4 elementi"), a destra:
**C: 221 GB liberi di 462** e una barretta con lo spazio usato, negli stessi
colori delle icone dei dischi (rossa sotto il 10% libero).

- Si aggiorna quando cambi disco o scheda, e ogni 10 secondi.
- Finestra stretta: resta solo la barretta, poi niente, per non coprire altro.
- Non compare in Questo PC, Cestino, raccolte e percorsi di rete senza lettera,
  ne quando la barra di stato di Esplora file e nascosta.

Come funziona: una piccola finestra trasparente dentro la riga di stato, che non
riceve clic. Nessuna funzione di Esplora file viene modificata.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- testo: true
  $name: Scrivi anche i GB
  $description: Spento, resta solo la barretta colorata.
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <windows.h>
#include <gdiplus.h>
#include <objbase.h>
#include <shlobj.h>
#include <algorithm>
#include <atomic>
#include <map>
#include <string>
#include <vector>

using namespace Gdiplus;

// How it works: one thread of ours listens to window events and measures the drives. The small window is created on the
// thread of the File Explorer window it sits in: it moves and closes with it, and asks it there which folder is shown.
// It never takes the mouse or the focus.

static constexpr wchar_t kClass[] = L"OGD.SpazioDisco";
static constexpr UINT kMsgSpace = WM_APP + 1;    // wParam: free bytes; lParam: total bytes, drive letter in the top byte
static constexpr UINT kMsgHide = WM_APP + 2;
static constexpr UINT kMsgLayout = WM_APP + 3;
static constexpr UINT kMsgDestroy = WM_APP + 4;
static constexpr UINT kMsgFolder = WM_APP + 5;   // answers the drive letter of the folder shown, 0 = none
static constexpr ULONGLONG kBytes = (1ULL << 56) - 1;

static bool g_text = true;
static HMODULE g_module = nullptr;
static HANDLE g_thread = nullptr;
static DWORD g_threadId = 0;
static std::atomic<bool> g_stop{false};
static ULONG_PTR g_gdiplus = 0;

// ---------------- the small window (on the thread of its File Explorer window) ----------------

struct Space {
    wchar_t letter = 0;   // 0 = nothing to show
    ULONGLONG free = 0, total = 0;
    // What is on screen now: nothing is drawn twice.
    std::wstring drawn;
    RECT at{};
};

static bool IsClass(HWND w, const wchar_t* name) {
    wchar_t c[64] = {};
    return GetClassNameW(w, c, (int)std::size(c)) && wcscmp(c, name) == 0;
}

// Same thresholds and colours as the bars on the drive icons.
static Color UsedColor(ULONGLONG free, ULONGLONG total) {
    if (free < total / 10) return Color(0xDA, 0x26, 0x26);
    int pct = (int)((total - free) * 100 / total);
    if (pct < 30) return Color(0x3B, 0xAA, 0x4A);
    if (pct < 50) return Color(0x26, 0xA0, 0xDA);
    if (pct < 65) return Color(0xF0, 0xC4, 0x1B);
    if (pct < 80) return Color(0xD9, 0x96, 0x00);
    return Color(0xE8, 0x5A, 0x24);
}

static bool Italian() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ITALIAN; }

// "221 GB", "1,9 TB", "8,4 GB".
static std::wstring Amount(ULONGLONG bytes, const wchar_t** unit) {
    double v = bytes / 1073741824.0;
    *unit = L"GB";
    if (v >= 1000) { v /= 1024; *unit = L"TB"; }
    wchar_t s[32];
    swprintf_s(s, v < 10 ? L"%.1f" : L"%.0f", v);
    if (Italian()) for (wchar_t* c = s; *c; c++) if (*c == L'.') *c = L',';
    return s;
}

static std::wstring SpaceText(const Space& s) {
    const wchar_t *uf, *ut;
    std::wstring f = Amount(s.free, &uf), t = Amount(s.total, &ut);
    std::wstring out = std::wstring(1, s.letter) + L": " + f + L" " + uf + (Italian() ? L" liberi di " : L" free of ") + t;
    if (wcscmp(uf, ut) != 0) out += std::wstring(L" ") + ut;
    return out;
}

static bool DarkApps() {
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme",
                 RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
}

// The free row at the bottom of the folder window: under all the panes. False if the status bar is hidden.
static bool StatusRow(HWND host, HWND self, UINT dpi, RECT* row) {
    RECT rc;
    GetClientRect(host, &rc);
    LONG bottom = 0;
    for (HWND c = GetWindow(host, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        if (c == self || !IsWindowVisible(c)) continue;
        RECT r;
        GetWindowRect(c, &r);
        MapWindowPoints(nullptr, host, (POINT*)&r, 2);
        if (r.right > r.left && r.bottom > bottom) bottom = r.bottom;
    }
    LONG height = rc.bottom - bottom;
    if (bottom <= 0 || height < MulDiv(16, dpi, 96) || height > MulDiv(48, dpi, 96)) return false;
    *row = {0, bottom, rc.right, rc.bottom};
    return true;
}

static void Hide(HWND w, Space* s) {
    s->drawn.clear();
    if (IsWindowVisible(w)) ShowWindow(w, SW_HIDE);
}

static void Layout(HWND w, Space* s) {
    HWND host = GetParent(w);
    UINT dpi = GetDpiForWindow(host);
    auto px = [dpi](int v) { return MulDiv(v, dpi, 96); };
    RECT row;
    if (!s->letter || !s->total || !StatusRow(host, w, dpi, &row)) { Hide(w, s); return; }

    std::wstring text = SpaceText(*s);
    NONCLIENTMETRICSW ncm = {sizeof(ncm)};
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi);
    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    int bar = px(90), textW = 0, height = row.bottom - row.top;
    {
        Graphics g(dc);
        Font font(dc, &ncm.lfStatusFont);
        RectF box;
        g.MeasureString(text.c_str(), -1, &font, PointF(0, 0), StringFormat::GenericTypographic(), &box);
        textW = (int)box.Width + px(10);
    }
    // Left: the item count and the selection; right: the two view buttons.
    int right = row.right - px(62), room = right - px(330);
    bool withText = g_text && room >= textW + bar;
    int width = withText ? textW + bar : bar;
    if (room < bar) {
        DeleteDC(dc);
        ReleaseDC(nullptr, screen);
        Hide(w, s);
        return;
    }
    RECT at = {right - width, row.top, right, row.bottom};
    HIGHCONTRASTW hc = {sizeof(hc)};
    bool contrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
    bool dark = DarkApps();
    int fill = (int)((bar - 2) * (double)(s->total - s->free) / s->total + 0.5);
    std::wstring key = text + L"|" + std::to_wstring(fill) + (withText ? L"t" : L"b") + (contrast ? L"c" : dark ? L"d" : L"l") + std::to_wstring(dpi);
    bool same = key == s->drawn && EqualRect(&at, &s->at) && IsWindowVisible(w);
    if (!same) {
        BITMAPINFO bi = {};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp) {
            HGDIOBJ old = SelectObject(dc, bmp);
            {
                Bitmap image(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
                Graphics g(&image);
                g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                if (withText) {
                    Color ink = dark ? Color(0xFF, 0xFF, 0xFF) : Color(0x1A, 0x1A, 0x1A);
                    if (contrast) ink.SetFromCOLORREF(GetSysColor(COLOR_WINDOWTEXT));
                    SolidBrush brush(ink);
                    Font font(dc, &ncm.lfStatusFont);
                    StringFormat format(StringFormat::GenericTypographic());
                    format.SetLineAlignment(StringAlignmentCenter);
                    format.SetFormatFlags(StringFormatFlagsNoWrap);
                    g.DrawString(text.c_str(), -1, &font, RectF(0, 0, (REAL)textW, (REAL)height), &format, &brush);
                }
                int bh = px(10), x = width - bar, y = (height - bh) / 2;
                SolidBrush edge(Color(0x8C, 0x8C, 0x8C)), track(Color(0xE6, 0xE6, 0xE6)), used(UsedColor(s->free, s->total));
                g.FillRectangle(&edge, x, y, bar, bh);
                g.FillRectangle(&track, x + 1, y + 1, bar - 2, bh - 2);
                g.FillRectangle(&used, x + 1, y + 1, std::max(1, fill), bh - 2);
            }
            GdiFlush();
            SetWindowPos(w, HWND_TOP, at.left, at.top, width, height, SWP_NOACTIVATE);
            SIZE size = {width, height};
            POINT zero = {};
            BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            if (UpdateLayeredWindow(w, screen, nullptr, &size, dc, &zero, 0, &blend, ULW_ALPHA)) {
                s->drawn = key;
                s->at = at;
                SetWindowTextW(w, text.c_str());   // read by screen readers
                ShowWindow(w, SW_SHOWNOACTIVATE);
            }
            SelectObject(dc, old);
            DeleteObject(bmp);
        }
    }
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
}

// The drive of the folder shown in the tab the window sits in. 0 for This PC, Recycle Bin, libraries, \\server.
static wchar_t FolderDrive(HWND w) {
    HWND tab = GetParent(w);
    while (tab && !IsClass(tab, L"ShellTabWindowClass")) tab = GetAncestor(tab, GA_PARENT);
    // The tab gives its IShellBrowser to its own thread (WM_USER + 7, the same since Windows 95); it is not ours to release.
    IShellBrowser* browser = tab ? (IShellBrowser*)SendMessageW(tab, WM_USER + 7, 0, 0) : nullptr;
    IShellView* view = nullptr;
    if (!browser || FAILED(browser->QueryActiveShellView(&view)) || !view) return 0;
    wchar_t letter = 0;
    IFolderView* folderView = nullptr;
    IPersistFolder2* folder = nullptr;
    PIDLIST_ABSOLUTE pidl = nullptr;
    wchar_t path[MAX_PATH] = {};
    if (SUCCEEDED(view->QueryInterface(IID_PPV_ARGS(&folderView))) && SUCCEEDED(folderView->GetFolder(IID_PPV_ARGS(&folder))) &&
        SUCCEEDED(folder->GetCurFolder(&pidl)) && pidl) {
        PWSTR name = nullptr;   // no length limit, unlike SHGetPathFromIDList
        if (SUCCEEDED(SHGetNameFromIDList(pidl, SIGDN_FILESYSPATH, &name)) && name) {
            wcsncpy_s(path, name, 4);
            CoTaskMemFree(name);
        }
        CoTaskMemFree(pidl);
    }
    if (folder) folder->Release();
    if (folderView) folderView->Release();
    view->Release();
    if (path[0] && path[1] == L':') letter = towupper(path[0]);
    return letter >= L'A' && letter <= L'Z' ? letter : 0;
}

static LRESULT CALLBACK SpaceProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    Space* s = (Space*)GetWindowLongPtrW(w, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE:
            SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR) new Space);
            break;
        case WM_NCDESTROY:
            SetWindowLongPtrW(w, GWLP_USERDATA, 0);
            delete s;
            break;
        case WM_NCHITTEST: return HTTRANSPARENT;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_ERASEBKGND: return 1;
        case kMsgSpace:
            if (s) {
                s->letter = (wchar_t)((ULONGLONG)lp >> 56);
                s->free = wp;
                s->total = (ULONGLONG)lp & kBytes;
                Layout(w, s);
            }
            return 0;
        case kMsgHide:
            if (s) { s->letter = 0; Hide(w, s); }
            return 0;
        case kMsgLayout:
            if (s) Layout(w, s);
            return 0;
        case kMsgFolder: return FolderDrive(w);
        case kMsgDestroy:
            DestroyWindow(w);
            return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

// Creates the small window on the thread that owns host: a hook on that thread only, for one message.
static UINT g_createMsg = 0;
static LRESULT CALLBACK CreateHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        const CWPSTRUCT* c = (const CWPSTRUCT*)lp;
        if (c->message == g_createMsg && c->wParam == (WPARAM)g_module && !FindWindowExW(c->hwnd, nullptr, kClass, nullptr))
            CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_NOPARENTNOTIFY, kClass, L"",
                            WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 1, 1, c->hwnd, nullptr, g_module, nullptr);
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}
static HWND CreateIn(HWND host) {
    DWORD tid = GetWindowThreadProcessId(host, nullptr);
    HHOOK hook = tid ? SetWindowsHookExW(WH_CALLWNDPROC, CreateHook, nullptr, tid) : nullptr;
    if (!hook) return nullptr;
    SendMessageTimeoutW(host, g_createMsg, (WPARAM)g_module, 0, SMTO_ABORTIFHUNG, 2000, nullptr);
    UnhookWindowsHookEx(hook);
    return FindWindowExW(host, nullptr, kClass, nullptr);
}

// ---------------- our thread: which folder, how much space ----------------

static std::map<HWND, HWND> g_made;   // folder window (DirectUIHWND) -> ours; used by our thread only
static UINT_PTR g_soon = 0, g_layoutSoon = 0, g_every = 0;

static bool Ours(HWND w) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}
static void ShowIn(HWND tab) {
    HWND view = FindWindowExW(tab, nullptr, L"DUIViewWndClassName", nullptr);
    HWND host = view ? FindWindowExW(view, nullptr, L"DirectUIHWND", nullptr) : nullptr;
    if (!host) return;
    auto it = g_made.find(host);
    HWND mine = it != g_made.end() && GetParent(it->second) == host ? it->second : nullptr;
    if (!mine) {
        mine = CreateIn(host);
        if (!mine) return;
        g_made[host] = mine;
    }
    DWORD_PTR letter = 0;
    if (!SendMessageTimeoutW(mine, kMsgFolder, 0, 0, SMTO_ABORTIFHUNG, 2000, &letter)) return;   // busy: next time
    ULARGE_INTEGER avail = {}, total = {};
    wchar_t root[] = {(wchar_t)letter, L':', L'\\', 0};
    if (!letter || !GetDiskFreeSpaceExW(root, &avail, &total, nullptr) || !total.QuadPart || total.QuadPart > kBytes)
        PostMessageW(mine, kMsgHide, 0, 0);
    else
        PostMessageW(mine, kMsgSpace, (WPARAM)std::min(avail.QuadPart, total.QuadPart), (LPARAM)(total.QuadPart | ((ULONGLONG)letter << 56)));
}

static BOOL CALLBACK FindFolderWindows(HWND w, LPARAM list) {
    if (IsWindowVisible(w) && Ours(w) && IsClass(w, L"CabinetWClass")) ((std::vector<HWND>*)list)->push_back(w);
    return TRUE;
}

static void Refresh() {
    for (auto it = g_made.begin(); it != g_made.end();) it = IsWindow(it->second) ? std::next(it) : g_made.erase(it);
    std::vector<HWND> windows;
    EnumWindows(FindFolderWindows, (LPARAM)&windows);
    if (windows.empty()) {
        if (g_every) { KillTimer(nullptr, g_every); g_every = 0; }
        return;
    }
    if (!g_every) g_every = SetTimer(nullptr, 0, 10000, nullptr);
    for (HWND w : windows)   // every tab is a child window; only the one in front is visible
        for (HWND tab = nullptr; !g_stop && (tab = FindWindowExW(w, tab, L"ShellTabWindowClass", nullptr));)
            if (IsWindowVisible(tab)) ShowIn(tab);
}

static void CALLBACK OnEvent(HWINEVENTHOOK, DWORD event, HWND w, LONG obj, LONG child, DWORD, DWORD) {
    if (obj != OBJID_WINDOW || child != CHILDID_SELF || !w) return;
    if (event == EVENT_OBJECT_LOCATIONCHANGE) {
        if (!g_layoutSoon && !g_made.empty() && (IsClass(w, L"DirectUIHWND") || IsClass(w, L"SHELLDLL_DefView") || IsClass(w, L"ShellTabWindowClass")))
            g_layoutSoon = SetTimer(nullptr, 0, 10, nullptr);
        return;
    }
    // A new folder or tab changes the title of the window; a new tab shows a new view.
    if ((event == EVENT_OBJECT_NAMECHANGE && IsClass(w, L"CabinetWClass")) ||
        (event == EVENT_OBJECT_SHOW && (IsClass(w, L"SHELLDLL_DefView") || IsClass(w, L"CabinetWClass")))) {
        if (g_soon) KillTimer(nullptr, g_soon);
        g_soon = SetTimer(nullptr, 0, 200, nullptr);
    }
}

static DWORD WINAPI SpaceThread(LPVOID) {
    DWORD pid = GetCurrentProcessId();
    HWINEVENTHOOK shown = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, OnEvent, pid, 0, WINEVENT_OUTOFCONTEXT);
    HWINEVENTHOOK moved = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_NAMECHANGE, nullptr, OnEvent, pid, 0, WINEVENT_OUTOFCONTEXT);
    g_soon = SetTimer(nullptr, 0, 200, nullptr);
    MSG m;
    while (!g_stop && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!m.hwnd && m.message == WM_TIMER) {
            if (m.wParam == g_layoutSoon) {
                KillTimer(nullptr, g_layoutSoon);
                g_layoutSoon = 0;
                for (auto& p : g_made) PostMessageW(p.second, kMsgLayout, 0, 0);
            } else if (m.wParam == g_soon || m.wParam == g_every) {
                if (g_soon) { KillTimer(nullptr, g_soon); g_soon = 0; }
                Refresh();
            }
            continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (shown) UnhookWinEvent(shown);
    if (moved) UnhookWinEvent(moved);
    // Every window of ours goes before the code does.
    for (auto& p : g_made)
        if (IsWindow(p.second)) SendMessageW(p.second, kMsgDestroy, 0, 0);
    g_made.clear();
    return 0;
}

// ---------------- mod callbacks ----------------

BOOL Wh_ModInit() {
    g_text = Wh_GetIntSetting(L"testo") != 0;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)SpaceProc, &g_module);
    g_createMsg = RegisterWindowMessageW(L"OGD.SpazioDisco.Crea");
    WNDCLASSW wc = {};
    wc.lpfnWndProc = SpaceProc;
    wc.hInstance = g_module;
    wc.lpszClassName = kClass;
    if (!RegisterClassW(&wc)) {
        Wh_Log(L"Spazio: classe non registrata (%lu)", GetLastError());
        return FALSE;
    }
    GdiplusStartupInput input;
    if (GdiplusStartup(&g_gdiplus, &input, nullptr) != Ok) {
        UnregisterClassW(kClass, g_module);
        return FALSE;
    }
    g_stop = false;
    g_thread = CreateThread(nullptr, 0, SpaceThread, nullptr, 0, &g_threadId);
    if (!g_thread) {
        GdiplusShutdown(g_gdiplus);
        UnregisterClassW(kClass, g_module);
        return FALSE;
    }
    Wh_Log(L"Spazio del disco nelle cartelle: attivo");
    return TRUE;
}

void Wh_ModUninit() {
    if (!g_thread) return;
    g_stop = true;
    // The thread must really end before the code is unloaded: a disk that does not answer is not
    // waited for.
    do {
        PostThreadMessageW(g_threadId, WM_NULL, 0, 0);
        CancelSynchronousIo(g_thread);
    } while (WaitForSingleObject(g_thread, 200) == WAIT_TIMEOUT);
    CloseHandle(g_thread);
    g_thread = nullptr;
    GdiplusShutdown(g_gdiplus);
    UnregisterClassW(kClass, g_module);
}
