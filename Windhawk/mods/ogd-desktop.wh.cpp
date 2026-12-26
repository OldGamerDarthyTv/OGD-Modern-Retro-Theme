// ==WindhawkMod==
// @id              ogd-desktop
// @name            OGD Desktop
// @description     Orologio #OGD sul desktop con data in italiano, CPU, RAM e spazio dei dischi, in un processo tutto suo
// @version         2.0.1.10-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         windhawk.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -lgdiplus
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Desktop

Parte del pacchetto mod #OGD di **OGD Modern Retro Theme**.

Un orologio #OGD sul desktop, sotto tutte le finestre:
- ora grande (oro #OGD, bianca o scura), con o senza secondi;
- data in italiano (es. *giovedi 17 dicembre*);
- a scelta, **CPU e RAM** in uso (aggiornate ogni 2 secondi): al posto della
  barra delle applicazioni, dove le scritte finirebbero sopra i pulsanti;
- a scelta, **lo spazio dei dischi** che indichi (es. `C,E,G`): una riga per
  disco con i GB liberi e la stessa barra delle icone di RetroShell (blu,
  rossa sotto il 10% libero). Lo spazio e misurato davvero, ogni minuto.

I clic passano attraverso: non intralcia le icone del desktop.

Gira come *mod strumento*: Windhawk lo avvia in un suo processo windhawk.exe,
quindi non entra in nessun altro programma e in nessun gioco.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)

## Crediti
Idea dal mod *Mond Desktop Clock* di Elmidin Mahmud (MIT). Lo schema "mod
strumento" e il codice ufficiale di Windhawk (Ramen Software, wiki "Mods as
tools"). Il resto e scritto da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- posizione: altoDestra
  $name: Posizione
  $options:
  - altoDestra: In alto a destra
  - altoSinistra: In alto a sinistra
  - bassoDestra: In basso a destra
  - bassoSinistra: In basso a sinistra
  - centro: Al centro
- margine: 48
  $name: Distanza dal bordo dello schermo (px a 100%)
- scala: 100
  $name: Grandezza (%)
- colori: ogd
  $name: Colori
  $options:
  - ogd: "#OGD (ora oro, testo bianco)"
  - chiaro: Bianco
  - scuro: Scuro (per sfondi chiari)
- secondi: false
  $name: Mostra i secondi
- data: true
  $name: Mostra la data
- cpu: true
  $name: Mostra la CPU in uso
- ram: true
  $name: Mostra la RAM in uso
- dischi: "C"
  $name: Dischi da mostrare
  $description: Lettere separate da virgola (es. C,E,G). Vuoto = nessun disco.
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

// ---------------- settings ----------------

struct Settings {
    std::wstring position = L"altoDestra";
    int margin = 48;
    int scale = 100;
    std::wstring colors = L"ogd";
    bool seconds = false;
    bool date = true;
    bool cpu = true;
    bool ram = true;
    std::vector<wchar_t> drives;
};
static Settings g_s;
static SRWLOCK g_lock = SRWLOCK_INIT;

static void LoadSettings() {
    Settings s;
    PCWSTR v = Wh_GetStringSetting(L"posizione"); if (v && *v) s.position = v; Wh_FreeStringSetting(v);
    s.margin = std::clamp(Wh_GetIntSetting(L"margine"), 0, 2000);
    s.scale = std::clamp(Wh_GetIntSetting(L"scala"), 40, 400);
    v = Wh_GetStringSetting(L"colori"); if (v && *v) s.colors = v; Wh_FreeStringSetting(v);
    s.seconds = Wh_GetIntSetting(L"secondi") != 0;
    s.date = Wh_GetIntSetting(L"data") != 0;
    s.cpu = Wh_GetIntSetting(L"cpu") != 0;
    s.ram = Wh_GetIntSetting(L"ram") != 0;
    v = Wh_GetStringSetting(L"dischi");
    for (const wchar_t* p = v; p && *p; p++) {
        wchar_t c = towupper(*p);
        if (c >= L'A' && c <= L'Z' && std::find(s.drives.begin(), s.drives.end(), c) == s.drives.end()) s.drives.push_back(c);
    }
    Wh_FreeStringSetting(v);
    AcquireSRWLockExclusive(&g_lock);
    g_s = s;
    ReleaseSRWLockExclusive(&g_lock);
}

// ---------------- drawing ----------------

static const wchar_t kClass[] = L"OGD.RetroShell.Desktop";
constexpr UINT WM_OGD_RELOAD = WM_APP + 1;
constexpr UINT_PTR kTimer = 1;
static HWND g_wnd;
static HANDLE g_thread;
static HANDLE g_stop;   // set on uninit: every wait of the thread also watches it
static ULONG_PTR g_gdiplus;

struct DriveLine { wchar_t letter; double freeGb, totalGb; bool ok; };

static std::vector<DriveLine> MeasureDrives(const std::vector<wchar_t>& letters) {
    std::vector<DriveLine> out;
    for (wchar_t l : letters) {
        wchar_t root[] = {l, L':', L'\\', 0};
        ULARGE_INTEGER avail{}, total{}, freeAll{};
        DriveLine d{l, 0, 0, false};
        if (GetDiskFreeSpaceExW(root, &avail, &total, &freeAll) && total.QuadPart) {
            d.freeGb = avail.QuadPart / 1073741824.0;
            d.totalGb = total.QuadPart / 1073741824.0;
            d.ok = true;
        }
        out.push_back(d);
    }
    return out;
}

// CPU in use since the previous call (GetSystemTimes: kernel time includes idle).
static int CpuPercent() {
    static ULONGLONG lastIdle, lastTotal;
    FILETIME fi, fk, fu;
    if (!GetSystemTimes(&fi, &fk, &fu)) return -1;
    auto q = [](FILETIME f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; };
    ULONGLONG idle = q(fi), total = q(fk) + q(fu);
    ULONGLONG dIdle = idle - lastIdle, dTotal = total - lastTotal;
    bool first = lastTotal == 0;
    lastIdle = idle; lastTotal = total;
    if (first || !dTotal) return -1;
    return (int)std::clamp<LONGLONG>((LONGLONG)(100 - dIdle * 100 / dTotal), 0, 100);
}

static std::wstring Now(bool seconds, bool withDate, std::wstring* dateOut) {
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t t[32];
    if (seconds) swprintf(t, 32, L"%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
    else swprintf(t, 32, L"%02u:%02u", st.wHour, st.wMinute);
    if (withDate) {
        wchar_t d[96] = L"";
        GetDateFormatEx(L"it-IT", 0, &st, L"dddd d MMMM yyyy", d, 96, nullptr);
        *dateOut = d;
    }
    return t;
}

static void Paint() {
    if (!g_wnd) return;
    AcquireSRWLockShared(&g_lock);
    Settings s = g_s;
    ReleaseSRWLockShared(&g_lock);

    UINT dpi = GetDpiForWindow(g_wnd); if (!dpi) dpi = 96;
    float k = dpi / 96.0f * s.scale / 100.0f;
    auto px = [&](float v) { return (int)(v * k + 0.5f); };

    std::wstring date;
    std::wstring time = Now(s.seconds, s.date, &date);
    auto drives = MeasureDrives(s.drives);
    std::wstring sys;
    if (s.cpu) {
        int c = CpuPercent();
        wchar_t t[32]; if (c >= 0) swprintf(t, 32, L"CPU %d%%", c); else swprintf(t, 32, L"CPU --");
        sys = t;
    }
    if (s.ram) {
        MEMORYSTATUSEX ms{sizeof(ms)};
        if (GlobalMemoryStatusEx(&ms)) {
            wchar_t t[64];
            swprintf(t, 64, L"RAM %lu%%  (%.1f di %.0f GB)", ms.dwMemoryLoad,
                     (ms.ullTotalPhys - ms.ullAvailPhys) / 1073741824.0, ms.ullTotalPhys / 1073741824.0);
            if (!sys.empty()) sys += L"     ";
            sys += t;
        }
    }

    Color cTime(255, 0xE8, 0xB8, 0x4A), cText(255, 0xF2, 0xEF, 0xE6), cShadow(150, 0, 0, 0);
    if (s.colors == L"chiaro") { cTime = Color(255, 255, 255, 255); cText = Color(235, 255, 255, 255); }
    else if (s.colors == L"scuro") { cTime = Color(255, 0x1D, 0x1A, 0x14); cText = Color(255, 0x3A, 0x36, 0x2E); cShadow = Color(90, 255, 255, 255); }

    FontFamily famTime(L"Segoe UI Variable Display"), famText(L"Segoe UI");
    FontFamily* ft = famTime.IsAvailable() ? &famTime : &famText;
    Font fTime(ft, (REAL)px(64), FontStyleRegular, UnitPixel);
    Font fDate(&famText, (REAL)px(18), FontStyleRegular, UnitPixel);
    Font fDrive(&famText, (REAL)px(14), FontStyleRegular, UnitPixel);

    // Size: measured on a scratch surface.
    int w = px(360), h = 0;
    {
        Bitmap scratch(1, 1, PixelFormat32bppPARGB);
        Graphics g(&scratch);
        RectF r;
        g.MeasureString(time.c_str(), -1, &fTime, PointF(0, 0), &r); w = std::max(w, (int)r.Width + px(16));
        h += (int)r.Height;
        if (s.date) {
            g.MeasureString(date.c_str(), -1, &fDate, PointF(0, 0), &r);
            w = std::max(w, (int)r.Width + px(16));
            h += (int)r.Height + px(2);
        }
        if (!sys.empty()) {
            g.MeasureString(sys.c_str(), -1, &fDrive, PointF(0, 0), &r);
            w = std::max(w, (int)r.Width + px(16));
            h += (int)r.Height + px(6);
        }
    }
    int rowH = px(34);
    h += px(10) + (int)drives.size() * rowH + px(8);

    // Position on the primary monitor's work area.
    HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{sizeof(mi)}; GetMonitorInfoW(mon, &mi);
    RECT wa = mi.rcWork; int m = px((float)s.margin);
    bool right = s.position == L"altoDestra" || s.position == L"bassoDestra";
    bool bottom = s.position == L"bassoDestra" || s.position == L"bassoSinistra";
    int x = right ? wa.right - m - w : wa.left + m, y = bottom ? wa.bottom - m - h : wa.top + m;
    if (s.position == L"centro") { x = (wa.left + wa.right - w) / 2; y = (wa.top + wa.bottom - h) / 2; }
    StringAlignment align = right ? StringAlignmentFar : (s.position == L"centro" ? StringAlignmentCenter : StringAlignmentNear);

    // Premultiplied 32-bit surface for UpdateLayeredWindow.
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, dib);
    {
        Bitmap surface(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        Graphics g(&surface);
        g.Clear(Color(0, 0, 0, 0));
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        StringFormat sf; sf.SetAlignment(align);
        SolidBrush bShadow(cShadow), bTime(cTime), bText(cText);
        float cy = 0;
        auto text = [&](const std::wstring& str, Font& f, SolidBrush& b) {
            RectF r(0, cy, (REAL)w, (REAL)h);
            RectF sh(r.X + px(1.5f), r.Y + px(1.5f), r.Width, r.Height);
            g.DrawString(str.c_str(), -1, &f, sh, &sf, &bShadow);
            g.DrawString(str.c_str(), -1, &f, r, &sf, &b);
            RectF m; g.MeasureString(str.c_str(), -1, &f, PointF(0, 0), &m);
            cy += m.Height;
        };
        text(time, fTime, bTime);
        if (s.date) { cy -= px(6); text(date, fDate, bText); }
        if (!sys.empty()) { cy += px(6); text(sys, fDrive, bText); }
        cy += px(10);
        int barW = px(220), barH = px(6);
        for (const auto& d : drives) {
            wchar_t line[96];
            if (d.ok) swprintf(line, 96, L"%c:   %.1f GB liberi su %.0f GB", d.letter, d.freeGb, d.totalGb);
            else swprintf(line, 96, L"%c:   non disponibile", d.letter);
            text(line, fDrive, bText);
            if (d.ok) {
                float bx = right ? w - barW : (s.position == L"centro" ? (w - barW) / 2.0f : 0);
                float used = (float)((d.totalGb - d.freeGb) / d.totalGb);
                bool red = d.freeGb * 10 < d.totalGb;   // same rule as the drive icons
                SolidBrush track(Color(200, 0xE6, 0xE6, 0xE6)), fill(red ? Color(255, 0xDA, 0x26, 0x26) : Color(255, 0x26, 0xA0, 0xDA));
                g.FillRectangle(&track, bx, cy + px(2), (REAL)barW, (REAL)barH);
                g.FillRectangle(&fill, bx, cy + px(2), barW * used, (REAL)barH);
                cy += barH + px(10);
            }
        }
    }
    POINT pos{x, y}, src{0, 0}; SIZE size{w, h};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_wnd, screen, &pos, &size, mem, &src, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

// ---------------- staying on the desktop ----------------

// The window right above the desktop (Progman/WorkerW with the icons): we sit just under every other window.
static HWND DesktopHost() {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (progman && FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr)) return progman;
    HWND found = nullptr;
    EnumWindows([](HWND w, LPARAM p) -> BOOL {
        if (FindWindowExW(w, nullptr, L"SHELLDLL_DefView", nullptr)) { *(HWND*)p = w; return FALSE; }
        return TRUE;
    }, (LPARAM)&found);
    return found ? found : progman;
}

static HWND InsertAfter() {
    HWND host = DesktopHost();
    if (!host) return HWND_BOTTOM;
    for (HWND w = GetWindow(host, GW_HWNDPREV); w; w = GetWindow(w, GW_HWNDPREV)) {
        if (w == g_wnd || !IsWindowVisible(w)) continue;
        // 2.0.1.5: at sign-in, with no app open yet, the first one is the taskbar. Going after an always-on-top window
        // makes ours always-on-top too: the clock stayed over apps and games.
        if (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) break;
        return w;
    }
    return HWND_NOTOPMOST;   // nothing else open: just above the desktop
}

static void ScheduleTick() {
    AcquireSRWLockShared(&g_lock);
    bool sec = g_s.seconds;
    bool live = g_s.cpu || g_s.ram;   // CPU and RAM: every 2 seconds
    ReleaseSRWLockShared(&g_lock);
    SYSTEMTIME st; GetLocalTime(&st);
    UINT ms = sec ? 1000 - st.wMilliseconds : live ? 2000 - (st.wSecond % 2) * 1000 - st.wMilliseconds
                                                   : (60 - st.wSecond) * 1000 - st.wMilliseconds;
    SetTimer(g_wnd, kTimer, ms + 15, nullptr);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_TIMER:
            if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) { DestroyWindow(w); return 0; }
            // Whatever made it always-on-top, back to the desktop.
            if (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST)
                SetWindowPos(w, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            Paint();
            ScheduleTick();
            return 0;
        case WM_OGD_RELOAD: LoadSettings(); Paint(); ScheduleTick(); return 0;
        case WM_DISPLAYCHANGE: case WM_DPICHANGED: case WM_SETTINGCHANGE: Paint(); return 0;
        case WM_WINDOWPOSCHANGING: {
            auto* p = (WINDOWPOS*)lp;
            if (!(p->flags & SWP_NOZORDER)) p->hwndInsertAfter = InsertAfter();
            return 0;
        }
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

// Inside explorer.exe (the single-file "OGD Completo" build) only the process that owns the taskbar
// draws the clock; in the tool process this is skipped.
static bool WaitForOwnShell() {
    if (!GetModuleHandleW(L"explorer.exe")) return true;
    for (int i = 0; i < 120; i++) {
        HWND t = FindWindowW(L"Shell_TrayWnd", nullptr);
        DWORD pid = 0;
        if (t) GetWindowThreadProcessId(t, &pid);
        if (t) return pid == GetCurrentProcessId();
        if (WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) return false;
    }
    return false;
}

static DWORD WINAPI UiThread(LPVOID) {
    if (!WaitForOwnShell()) return 0;
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = ThisModule(); wc.lpszClassName = kClass;
    RegisterClassW(&wc);
    g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"OGD Desktop",
                            WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);
    if (!g_wnd) { UnregisterClassW(kClass, wc.hInstance); return 1; }
    // Uninit may have run while the window was being created: it could not post WM_CLOSE to it.
    if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) DestroyWindow(g_wnd);
    Paint();
    SetWindowPos(g_wnd, InsertAfter(), 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    ScheduleTick();
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    g_wnd = nullptr;
    UnregisterClassW(kClass, wc.hInstance);
    return 0;
}

// ---------------- tool mod callbacks ----------------

BOOL WhTool_ModInit() {
    LoadSettings();
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdiplus, &in, nullptr) != Ok) return FALSE;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, UiThread, nullptr, 0, nullptr) : nullptr;
    return g_thread != nullptr;
}

void WhTool_ModSettingsChanged() {
    if (g_wnd) PostMessageW(g_wnd, WM_OGD_RELOAD, 0, 0);
}

void WhTool_ModUninit() {
    if (g_stop) SetEvent(g_stop);
    if (g_wnd) PostMessageW(g_wnd, WM_CLOSE, 0, 0);
    if (g_thread) {
        // The thread must be gone before the DLL is unloaded: its code lives in this DLL.
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_stop) CloseHandle(g_stop);
    GdiplusShutdown(g_gdiplus);
}

////////////////////////////////////////////////////////////////////////////////
// Windhawk tool mod implementation (official template from the Windhawk wiki,
// "Mods as tools: Running mods in a dedicated process", Ramen Software).
// Runs the mod in its own windhawk.exe process.

bool g_isToolModProcessLauncher;
HANDLE g_toolModProcessMutex;

void WINAPI EntryPoint_Hook() {
    Wh_Log(L">");
    ExitThread(0);
}

BOOL Wh_ModInit() {
    DWORD sessionId;
    if (ProcessIdToSessionId(GetCurrentProcessId(), &sessionId) && sessionId == 0) {
        return FALSE;
    }

    bool isExcluded = false;
    bool isToolModProcess = false;
    bool isCurrentToolModProcess = false;
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLine(), &argc);
    if (!argv) {
        Wh_Log(L"CommandLineToArgvW failed");
        return FALSE;
    }
    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"-service") == 0 || wcscmp(argv[i], L"-service-start") == 0 ||
            wcscmp(argv[i], L"-service-stop") == 0) {
            isExcluded = true;
            break;
        }
    }
    for (int i = 1; i < argc - 1; i++) {
        if (wcscmp(argv[i], L"-tool-mod") == 0) {
            isToolModProcess = true;
            if (wcscmp(argv[i + 1], WH_MOD_ID) == 0) {
                isCurrentToolModProcess = true;
            }
            break;
        }
    }
    LocalFree(argv);

    if (isExcluded) {
        return FALSE;
    }

    if (isCurrentToolModProcess) {
        g_toolModProcessMutex = CreateMutex(nullptr, TRUE, L"windhawk-tool-mod_" WH_MOD_ID);
        if (!g_toolModProcessMutex) {
            Wh_Log(L"CreateMutex failed");
            ExitProcess(1);
        }
        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            Wh_Log(L"Tool mod already running (%s)", WH_MOD_ID);
            ExitProcess(1);
        }
        if (!WhTool_ModInit()) {
            ExitProcess(1);
        }
        IMAGE_DOS_HEADER* dosHeader = (IMAGE_DOS_HEADER*)GetModuleHandle(nullptr);
        IMAGE_NT_HEADERS* ntHeaders = (IMAGE_NT_HEADERS*)((BYTE*)dosHeader + dosHeader->e_lfanew);
        DWORD entryPointRVA = ntHeaders->OptionalHeader.AddressOfEntryPoint;
        void* entryPoint = (BYTE*)dosHeader + entryPointRVA;
        Wh_SetFunctionHook(entryPoint, (void*)EntryPoint_Hook, nullptr);
        return TRUE;
    }

    if (isToolModProcess) {
        return FALSE;
    }

    g_isToolModProcessLauncher = true;
    return TRUE;
}

void Wh_ModAfterInit() {
    if (!g_isToolModProcessLauncher) {
        return;
    }

    WCHAR currentProcessPath[MAX_PATH];
    switch (GetModuleFileName(nullptr, currentProcessPath, ARRAYSIZE(currentProcessPath))) {
        case 0:
        case ARRAYSIZE(currentProcessPath):
            Wh_Log(L"GetModuleFileName failed");
            return;
    }

    WCHAR commandLine[MAX_PATH + 2 + (sizeof(L" -tool-mod \"" WH_MOD_ID "\"") / sizeof(WCHAR)) - 1];
    swprintf_s(commandLine, L"\"%s\" -tool-mod \"%s\"", currentProcessPath, WH_MOD_ID);

    HMODULE kernelModule = GetModuleHandle(L"kernelbase.dll");
    if (!kernelModule) {
        kernelModule = GetModuleHandle(L"kernel32.dll");
        if (!kernelModule) {
            Wh_Log(L"No kernelbase.dll/kernel32.dll");
            return;
        }
    }

    using CreateProcessInternalW_t = BOOL(WINAPI*)(
        HANDLE hUserToken, LPCWSTR lpApplicationName, LPWSTR lpCommandLine,
        LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes,
        WINBOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment,
        LPCWSTR lpCurrentDirectory, LPSTARTUPINFOW lpStartupInfo,
        LPPROCESS_INFORMATION lpProcessInformation, PHANDLE hRestrictedUserToken);
    CreateProcessInternalW_t pCreateProcessInternalW =
        (CreateProcessInternalW_t)GetProcAddress(kernelModule, "CreateProcessInternalW");
    if (!pCreateProcessInternalW) {
        Wh_Log(L"No CreateProcessInternalW");
        return;
    }

    STARTUPINFO si{
        .cb = sizeof(STARTUPINFO),
        .dwFlags = STARTF_FORCEOFFFEEDBACK,
    };
    PROCESS_INFORMATION pi;
    if (!pCreateProcessInternalW(nullptr, currentProcessPath, commandLine, nullptr, nullptr, FALSE,
                                 NORMAL_PRIORITY_CLASS, nullptr, nullptr, &si, &pi, nullptr)) {
        Wh_Log(L"CreateProcess failed");
        return;
    }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

void Wh_ModSettingsChanged() {
    if (g_isToolModProcessLauncher) {
        return;
    }
    WhTool_ModSettingsChanged();
}

void Wh_ModUninit() {
    if (g_isToolModProcessLauncher) {
        return;
    }
    WhTool_ModUninit();
    ExitProcess(0);
}
