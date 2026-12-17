// ==WindhawkMod==
// @id              ogd-barra
// @name            OGD Barra
// @description     CPU, RAM e spazio dei dischi sulla barra delle applicazioni, con le barre #OGD (rosse quando serve)
// @version         1.0.0
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-RetroShell
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lgdiplus -ladvapi32
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Barra

Parte del pacchetto mod #OGD di **OGD RetroShell**.

Sulla barra delle applicazioni compare un piccolo pannello #OGD con:
- **CPU** e **RAM** in percentuale, con una barretta sotto;
- lo **spazio libero dei dischi** che scegli (es. `C,G`), misurato davvero.

Le barrette usano le regole delle icone dei dischi di RetroShell: blu, e
**rosse** quando la CPU o la RAM superano il 90% o un disco ha meno del 10%
libero. Il testo segue il tema chiaro/scuro di Windows. I clic passano
attraverso il pannello.

Non usa simboli interni della barra: funziona su ogni build di Windows 11.
Lavora solo dentro **explorer.exe**, e solo nel processo che ha la barra.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD RetroShell**: [github.com/OldGamerDarthyTv/OGD-RetroShell](https://github.com/OldGamerDarthyTv/OGD-RetroShell)

## Crediti
Idea dai mod *Taskbar System Info* (GPL-3.0) e *Micrographics Taskbar Clock*
(MIT). Il codice e scritto da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- posizione: notifiche
  $name: Posizione
  $options:
  - notifiche: A sinistra dell'area di notifica
  - sinistra: Bordo sinistro della barra
- cpu: true
  $name: Mostra la CPU
- ram: true
  $name: Mostra la RAM
- dischi: "C"
  $name: Dischi da mostrare
  $description: Lettere separate da virgola (es. C,G). Vuoto = nessun disco.
- secondi: 2
  $name: Aggiornamento (secondi)
- margine: 8
  $name: Distanza dal riferimento (px a 100%)
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <windows.h>
#include <gdiplus/gdiplus.h>

#include <algorithm>
#include <cwchar>
#include <string>
#include <vector>

using namespace Gdiplus;

struct Settings {
    bool nearTray = true;
    bool cpu = true, ram = true;
    std::vector<wchar_t> drives;
    int seconds = 2;
    int margin = 8;
};
static Settings g_s;
static SRWLOCK g_lock = SRWLOCK_INIT;

static void LoadSettings() {
    Settings s;
    PCWSTR v = Wh_GetStringSetting(L"posizione");
    s.nearTray = !(v && wcscmp(v, L"sinistra") == 0);
    Wh_FreeStringSetting(v);
    s.cpu = Wh_GetIntSetting(L"cpu") != 0;
    s.ram = Wh_GetIntSetting(L"ram") != 0;
    v = Wh_GetStringSetting(L"dischi");
    for (const wchar_t* p = v; p && *p; p++) {
        wchar_t c = towupper(*p);
        if (c >= L'A' && c <= L'Z' && std::find(s.drives.begin(), s.drives.end(), c) == s.drives.end()) s.drives.push_back(c);
    }
    Wh_FreeStringSetting(v);
    s.seconds = std::clamp(Wh_GetIntSetting(L"secondi"), 1, 60);
    s.margin = std::clamp(Wh_GetIntSetting(L"margine"), 0, 400);
    AcquireSRWLockExclusive(&g_lock);
    g_s = s;
    ReleaseSRWLockExclusive(&g_lock);
}

// ---------------- measurements ----------------

static ULONGLONG Ft(const FILETIME& f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }
static ULONGLONG g_idle, g_total;

static int CpuPercent() {
    FILETIME idle, kernel, user;
    if (!GetSystemTimes(&idle, &kernel, &user)) return -1;
    ULONGLONG i = Ft(idle), t = Ft(kernel) + Ft(user);   // kernel time includes idle time
    int pct = -1;
    if (g_total && t > g_total) pct = (int)(100 - (i - g_idle) * 100 / (t - g_total));
    g_idle = i; g_total = t;
    return std::clamp(pct, -1, 100);
}

static int RamPercent() {
    MEMORYSTATUSEX m{sizeof(m)};
    return GlobalMemoryStatusEx(&m) ? (int)m.dwMemoryLoad : -1;
}

struct Item { std::wstring label, value; float fill; bool red; };

static std::vector<Item> Measure(const Settings& s) {
    std::vector<Item> out;
    wchar_t buf[48];
    int cpu = CpuPercent();   // always sampled, so the next reading has a baseline
    if (s.cpu) {
        if (cpu >= 0) swprintf(buf, 48, L"%d%%", cpu); else wcscpy(buf, L"--");
        out.push_back({L"CPU", buf, cpu < 0 ? 0 : cpu / 100.0f, cpu > 90});
    }
    if (s.ram) {
        int r = RamPercent();
        if (r >= 0) swprintf(buf, 48, L"%d%%", r); else wcscpy(buf, L"--");
        out.push_back({L"RAM", buf, r < 0 ? 0 : r / 100.0f, r > 90});
    }
    for (wchar_t l : s.drives) {
        wchar_t root[] = {l, L':', L'\\', 0}, label[] = {l, L':', 0};
        ULARGE_INTEGER avail{}, total{}, freeAll{};
        if (GetDiskFreeSpaceExW(root, &avail, &total, &freeAll) && total.QuadPart) {
            double gb = avail.QuadPart / 1073741824.0;
            if (gb >= 1000) swprintf(buf, 48, L"%.1f TB", gb / 1024); else swprintf(buf, 48, L"%.0f GB", gb);
            out.push_back({label, buf, (float)((total.QuadPart - avail.QuadPart) / (double)total.QuadPart),
                           avail.QuadPart * 10 < total.QuadPart});
        } else {
            out.push_back({label, L"--", 0, false});
        }
    }
    return out;
}

// ---------------- window ----------------

static const wchar_t kClass[] = L"OGD.RetroShell.Barra";
constexpr UINT WM_OGD_RELOAD = WM_APP + 1;
constexpr UINT_PTR kTimer = 1;
static HWND g_wnd, g_tray;
static HANDLE g_thread;
static HANDLE g_stop;   // set by Wh_ModUninit: every wait of the thread also watches it
static ULONG_PTR g_gdiplus;
static UINT g_taskbarCreated;

static bool LightTheme() {
    DWORD v = 0, size = sizeof(v);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &size);
    return v != 0;
}

// The taskbar of this explorer process (another explorer.exe may own it).
static HWND OwnTray() {
    HWND t = FindWindowW(L"Shell_TrayWnd", nullptr);
    DWORD pid = 0;
    if (t) GetWindowThreadProcessId(t, &pid);
    return pid == GetCurrentProcessId() ? t : nullptr;
}

static void Paint() {
    if (!g_wnd) return;
    if (!g_tray || !IsWindow(g_tray)) {
        g_tray = OwnTray();
        if (!g_tray) { ShowWindow(g_wnd, SW_HIDE); return; }
        SetWindowLongPtrW(g_wnd, GWLP_HWNDPARENT, (LONG_PTR)g_tray);   // owned: stays above the taskbar
    }
    AcquireSRWLockShared(&g_lock);
    Settings s = g_s;
    ReleaseSRWLockShared(&g_lock);

    RECT tb; GetWindowRect(g_tray, &tb);
    HMONITOR mon = MonitorFromWindow(g_tray, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)}; GetMonitorInfoW(mon, &mi);
    RECT vis; IntersectRect(&vis, &tb, &mi.rcMonitor);
    int tbH = tb.bottom - tb.top, tbW = tb.right - tb.left;
    // Auto-hidden or vertical taskbar: nothing to show.
    if (tbH <= 0 || tbW < tbH * 3 || (vis.bottom - vis.top) < tbH / 2) { ShowWindow(g_wnd, SW_HIDE); return; }

    auto items = Measure(s);
    if (items.empty()) { ShowWindow(g_wnd, SW_HIDE); return; }

    UINT dpi = GetDpiForWindow(g_tray); if (!dpi) dpi = 96;
    float k = dpi / 96.0f;
    auto px = [&](float v) { return v * k; };

    bool light = LightTheme();
    Color cText = light ? Color(255, 0x1D, 0x1A, 0x14) : Color(255, 0xF2, 0xEF, 0xE6);
    Color cLabel = light ? Color(255, 0x6A, 0x60, 0x50) : Color(255, 0xE8, 0xB8, 0x4A);
    Color cTrack = light ? Color(255, 0xD0, 0xD0, 0xD0) : Color(140, 0xE6, 0xE6, 0xE6);
    Color cBlue(255, 0x26, 0xA0, 0xDA), cRed(255, 0xDA, 0x26, 0x26);

    FontFamily fam(L"Segoe UI");
    Font fLabel(&fam, px(10), FontStyleBold, UnitPixel);
    Font fValue(&fam, px(12), FontStyleRegular, UnitPixel);

    // Widths, measured first.
    std::vector<float> widths;
    float gap = px(12), total = 0;
    {
        Bitmap scratch(1, 1, PixelFormat32bppPARGB);
        Graphics g(&scratch);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        for (auto& it : items) {
            RectF a, b;
            g.MeasureString(it.label.c_str(), -1, &fLabel, PointF(0, 0), &a);
            g.MeasureString(it.value.c_str(), -1, &fValue, PointF(0, 0), &b);
            float w = std::max(a.Width + b.Width, px(46));
            widths.push_back(w);
            total += w;
        }
        total += gap * (items.size() - 1) + px(4);
    }
    int w = (int)total + 1, h = tbH;
    int m = (int)px((float)s.margin);
    int x = tb.left + m;
    if (s.nearTray) {
        HWND notify = FindWindowExW(g_tray, nullptr, L"TrayNotifyWnd", nullptr);
        RECT nr;
        if (notify && GetWindowRect(notify, &nr) && nr.right > nr.left) x = nr.left - m - w;
        else x = tb.right - (int)px(320) - m - w;   // no tray window: keep clear of the clock area
    }
    int y = tb.top;

    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, dib);
    {
        Bitmap surface(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        Graphics g(&surface);
        // An almost invisible backdrop keeps the text crisp (ClearType needs an opaque-ish surface).
        g.Clear(Color(1, 0, 0, 0));
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        SolidBrush bText(cText), bLabel(cLabel), bTrack(cTrack), bBlue(cBlue), bRed(cRed);
        float cx = px(2);
        float textY = h / 2.0f - px(11), barY = h / 2.0f + px(6), barH = std::max(2.0f, px(3));
        for (size_t i = 0; i < items.size(); i++) {
            const auto& it = items[i];
            RectF a;
            g.MeasureString(it.label.c_str(), -1, &fLabel, PointF(0, 0), &a);
            g.DrawString(it.label.c_str(), -1, &fLabel, PointF(cx, textY + px(2)), &bLabel);
            g.DrawString(it.value.c_str(), -1, &fValue, PointF(cx + a.Width - px(2), textY), &bText);
            g.FillRectangle(&bTrack, cx, barY, widths[i], barH);
            g.FillRectangle(it.red ? &bRed : &bBlue, cx, barY, widths[i] * std::clamp(it.fill, 0.0f, 1.0f), barH);
            cx += widths[i] + gap;
        }
    }
    POINT pos{x, y}, src{0, 0}; SIZE size{w, h};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_wnd, screen, &pos, &size, mem, &src, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    if (!IsWindowVisible(g_wnd)) ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
}

static void Arm() {
    AcquireSRWLockShared(&g_lock);
    int sec = g_s.seconds;
    ReleaseSRWLockShared(&g_lock);
    SetTimer(g_wnd, kTimer, sec * 1000, nullptr);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_taskbarCreated && g_taskbarCreated) { g_tray = nullptr; Paint(); return 0; }
    switch (msg) {
        case WM_TIMER:
            if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) { DestroyWindow(w); return 0; }
            Paint();
            return 0;
        case WM_OGD_RELOAD: LoadSettings(); Arm(); Paint(); return 0;
        case WM_DISPLAYCHANGE: case WM_SETTINGCHANGE: case WM_DPICHANGED: Paint(); return 0;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_CLOSE: DestroyWindow(w); return 0;
        case WM_DESTROY: KillTimer(w, kTimer); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

static DWORD WINAPI UiThread(LPVOID) {
    // Only the explorer.exe that owns the taskbar shows the panel; wait for it at logon.
    for (int i = 0; i < 120 && !(g_tray = OwnTray()); i++) {
        if (FindWindowW(L"Shell_TrayWnd", nullptr)) return 0;   // the taskbar belongs to another explorer.exe
        if (WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) return 0;
    }
    if (!g_tray) return 0;

    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = ThisModule(); wc.lpszClassName = kClass;
    RegisterClassW(&wc);
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass,
                            L"OGD Barra", WS_POPUP, 0, 0, 1, 1, g_tray, nullptr, wc.hInstance, nullptr);
    if (!g_wnd) { UnregisterClassW(kClass, wc.hInstance); return 1; }
    // Uninit may have run while the window was being created: it could not post WM_CLOSE to it.
    if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) DestroyWindow(g_wnd);
    CpuPercent();   // baseline for the first reading
    Paint();
    Arm();
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    g_wnd = nullptr;
    UnregisterClassW(kClass, wc.hInstance);
    return 0;
}

BOOL Wh_ModInit() {
    LoadSettings();
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdiplus, &in, nullptr) != Ok) return FALSE;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, UiThread, nullptr, 0, nullptr) : nullptr;
    return g_thread != nullptr;
}

void Wh_ModSettingsChanged() {
    if (g_wnd) PostMessageW(g_wnd, WM_OGD_RELOAD, 0, 0);
    else LoadSettings();
}

void Wh_ModUninit() {
    if (g_stop) SetEvent(g_stop);
    if (g_wnd) PostMessageW(g_wnd, WM_CLOSE, 0, 0);
    if (g_thread) {
        // The thread must be gone before the DLL is unloaded: its code lives in this DLL.
        // WM_CLOSE ends it at once; if it was still creating the window, the next timer tick does.
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_stop) CloseHandle(g_stop);
    GdiplusShutdown(g_gdiplus);
}
