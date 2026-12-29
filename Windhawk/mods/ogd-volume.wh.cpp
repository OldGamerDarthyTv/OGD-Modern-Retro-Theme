// ==WindhawkMod==
// @id              ogd-volume
// @name            OGD Volume
// @description     Icona #OGD del volume nella barra: quadrante a tacche con i colori a semaforo, rotellina per alzare e abbassare
// @version         2.0.1.11-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -lgdiplus -lole32 -ladvapi32
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Volume

Parte del pacchetto mod #OGD di **OGD Modern Retro Theme**.

Un'icona #OGD del volume nell'area delle notifiche, accanto all'orologio:
- un piccolo **quadrante a 10 tacche**, come il grafico dei dischi, che si riempie
  con il volume;
- colori a **semaforo**: verde sotto il 30%, blu fino al 50%, giallo fino al
  65%, giallo scuro fino all'80%, arancio-rosso fino al 90%, rosso oltre;
- **audio muto**: tacche grigie e altoparlante barrato;
- si aggiorna da sola quando il volume cambia, anche dalla tastiera o da un
  altro programma, e quando cambi le casse o le cuffie predefinite.

Uso:
- **rotellina** sopra l'icona: alza e abbassa il volume;
- **clic**: apre il mixer del volume di Windows;
- **clic destro**: menu con audio muto, *Impostazioni audio classiche* (la finestra
  di sempre), *Impostazioni audio moderne* e *Mixer volume*;
- **clic con la rotellina**: audio muto / audio attivo;
- passandoci sopra: *Volume 45%*.

Windows 11 mette le icone nuove nella freccina delle icone nascoste: per
vederla sempre, trascinala sulla barra oppure accendila in *Impostazioni >
Personalizzazione > Barra delle applicazioni > Altre icone*.

L'icona del volume di Windows resta: questa e un'icona in piu, non la
sostituisce.

Entra solo in **explorer.exe**, e lavora solo nel processo della barra: nessun
altro programma e nessun gioco viene toccato.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)

## Crediti
Scritto da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- passo: 2
  $name: Passo della rotellina (%)
  $description: Di quanto cambia il volume a ogni scatto della rotellina.
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <windows.h>
#include <shellapi.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <gdiplus/gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cwchar>

using namespace Gdiplus;

static int g_step = 2;

static void LoadSettings() {
    g_step = std::clamp(Wh_GetIntSetting(L"passo"), 1, 20);
}

// ---- disegno ----
// Same colours as the drive dial (OGD Dischi, "semaforo").
static Color LevelColor(int pct) {
    if (pct < 30) return Color(255, 0x3B, 0xAA, 0x4A);
    if (pct < 50) return Color(255, 0x26, 0xA0, 0xDA);
    if (pct < 65) return Color(255, 0xF0, 0xC4, 0x1B);
    if (pct < 80) return Color(255, 0xD9, 0x96, 0x00);
    if (pct <= 90) return Color(255, 0xE8, 0x5A, 0x24);
    return Color(255, 0xDA, 0x26, 0x26);
}

// 10 segments on 270 degrees (starting bottom left, clockwise) and a speaker in the middle.
static void DrawVolume(Graphics& g, float s, int pct, bool muted, bool lightBar) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    const int n = 10;
    const float start = 135.0f, span = 270.0f, step = span / n, gap = 7.0f;
    float th = std::max(2.0f, s * 0.17f);
    float r = s / 2.0f - th / 2.0f - s * 0.02f;
    Color off = lightBar ? Color(70, 0, 0, 0) : Color(90, 255, 255, 255);
    Color on = muted ? off : LevelColor(pct);
    int lit = muted ? 0 : (int)std::lround(pct * n / 100.0);
    if (!muted && pct > 0 && lit == 0) lit = 1;
    Pen penOn(on, th), penOff(off, th);
    RectF box(s / 2.0f - r, s / 2.0f - r, 2 * r, 2 * r);
    for (int i = 0; i < n; i++)
        g.DrawArc(i < lit ? &penOn : &penOff, box, start + i * step + gap / 2, step - gap);

    // Speaker glyph: muted, or 0-3 waves by level (Segoe Fluent Icons, Segoe MDL2 Assets as fallback).
    PCWSTR glyph = muted ? L"" : pct == 0 ? L"" : pct < 34 ? L"" : pct < 67 ? L"" : L"";
    FontFamily fluent(L"Segoe Fluent Icons"), mdl2(L"Segoe MDL2 Assets");
    FontFamily* fam = fluent.IsAvailable() ? &fluent : &mdl2;
    Font font(fam, s * 0.50f, FontStyleRegular, UnitPixel);
    StringFormat sf;
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    SolidBrush ink(lightBar ? Color(255, 0x1A, 0x1A, 0x1A) : Color(255, 0xFF, 0xFF, 0xFF));
    g.DrawString(glyph, -1, &font, RectF(0, s * 0.02f, s, s), &sf, &ink);
}
// ---- fine disegno ----

// ---------------- audio ----------------

static const wchar_t kClass[] = L"OGD.RetroShell.Volume";
constexpr UINT WM_OGD_TRAY = WM_APP + 1;
constexpr UINT WM_OGD_UPDATE = WM_APP + 2;
constexpr UINT WM_OGD_REBIND = WM_APP + 3;
constexpr UINT WM_OGD_WHEEL = WM_APP + 4;
constexpr UINT WM_OGD_LEAVE = WM_APP + 5;
constexpr UINT WM_OGD_RELOAD = WM_APP + 6;
constexpr UINT kIconId = 1;

static HWND g_wnd;
static HANDLE g_thread;
static HANDLE g_stop;   // set on uninit: every wait of the thread also watches it
static ULONG_PTR g_gdiplus;
static IMMDeviceEnumerator* g_enum;
static IAudioEndpointVolume* g_vol;
static HICON g_icon;
static bool g_added;
static UINT g_taskbarCreated;
static HHOOK g_hook;
static RECT g_iconRect;

// Volume and device notifications come on audio threads: they only post to our window.
class VolumeCallback : public IAudioEndpointVolumeCallback {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IAudioEndpointVolumeCallback)) { *out = this; return S_OK; }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA) override {
        if (g_wnd) PostMessageW(g_wnd, WM_OGD_UPDATE, 0, 0);
        return S_OK;
    }
};

class DeviceCallback : public IMMNotificationClient {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMMNotificationClient)) { *out = this; return S_OK; }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR) override {
        if (flow == eRender && role == eMultimedia && g_wnd) PostMessageW(g_wnd, WM_OGD_REBIND, 0, 0);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override { return S_OK; }
};

static VolumeCallback g_volumeCallback;
static DeviceCallback g_deviceCallback;

static void Unbind() {
    if (!g_vol) return;
    g_vol->UnregisterControlChangeNotify(&g_volumeCallback);
    g_vol->Release();
    g_vol = nullptr;
}

// The default playback device (it changes when speakers or headphones are switched).
static void Bind() {
    Unbind();
    IMMDevice* dev = nullptr;
    if (!g_enum || FAILED(g_enum->GetDefaultAudioEndpoint(eRender, eMultimedia, &dev))) return;
    if (SUCCEEDED(dev->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**)&g_vol)))
        g_vol->RegisterControlChangeNotify(&g_volumeCallback);
    dev->Release();
}

static bool ReadLevel(int* pct, bool* muted) {
    *pct = 0;
    *muted = true;
    if (!g_vol) return false;
    float v = 0;
    BOOL m = FALSE;
    if (FAILED(g_vol->GetMasterVolumeLevelScalar(&v)) || FAILED(g_vol->GetMute(&m))) return false;
    *pct = std::clamp((int)std::lround(v * 100), 0, 100);
    *muted = m != FALSE;
    return true;
}

// ---------------- icon ----------------

static bool LightTaskbar() {
    DWORD v = 0, size = sizeof(v);
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &size) == ERROR_SUCCESS && v != 0;
}

static HICON MakeIcon(int size, int pct, bool muted, bool lightBar) {
    Bitmap bmp(size, size, PixelFormat32bppARGB);
    {
        Graphics g(&bmp);
        g.Clear(Color(0, 0, 0, 0));
        DrawVolume(g, (float)size, pct, muted, lightBar);
    }
    HICON icon = nullptr;
    bmp.GetHICON(&icon);
    return icon;
}

static void UpdateIcon(bool add) {
    if (!g_wnd) return;
    int pct;
    bool muted;
    bool ok = ReadLevel(&pct, &muted);
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    UINT dpi = tray ? GetDpiForWindow(tray) : 96;
    if (!dpi) dpi = 96;
    // 27/12/2026: one and a half times the usual size; OGD Stile gives it that room in the taskbar (GrowVolume).
    HICON icon = MakeIcon(GetSystemMetricsForDpi(SM_CXSMICON, dpi) * 3 / 2, pct, muted, LightTaskbar());

    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_wnd;
    nid.uID = kIconId;
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP;
    nid.uCallbackMessage = WM_OGD_TRAY;
    nid.hIcon = icon;
    if (!ok) swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"Volume: nessun dispositivo audio");
    else if (muted) swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"Volume %d%% (audio muto)", pct);
    else swprintf(nid.szTip, ARRAYSIZE(nid.szTip), L"Volume %d%%", pct);

    if (add || !g_added) {
        Shell_NotifyIconW(NIM_DELETE, &nid);   // a copy left by a previous load of the mod
        if (Shell_NotifyIconW(NIM_ADD, &nid)) {
            nid.uVersion = NOTIFYICON_VERSION_4;
            Shell_NotifyIconW(NIM_SETVERSION, &nid);
            g_added = true;
        }
    } else {
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
    if (g_icon) DestroyIcon(g_icon);
    g_icon = icon;
}

static void RemoveIcon() {
    if (!g_added) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_wnd;
    nid.uID = kIconId;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_added = false;
}

// ---------------- mouse wheel over the icon ----------------
// Notification icons get no wheel messages: while the mouse is over ours, a low-level mouse hook catches
// the wheel. It is set when the icon reports the mouse and removed as soon as the mouse leaves the icon.

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

static LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        auto* m = (MSLLHOOKSTRUCT*)lp;
        bool inside = PtInRect(&g_iconRect, m->pt) != FALSE;
        if (wp == WM_MOUSEWHEEL && inside) {
            PostMessageW(g_wnd, WM_OGD_WHEEL, (WPARAM)(SHORT)HIWORD(m->mouseData), 0);
            return 1;   // the wheel is ours: nothing under the icon scrolls
        }
        if (wp == WM_MOUSEMOVE && !inside) PostMessageW(g_wnd, WM_OGD_LEAVE, 0, 0);
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

static void StartHook() {
    NOTIFYICONIDENTIFIER id{};
    id.cbSize = sizeof(id);
    id.hWnd = g_wnd;
    id.uID = kIconId;
    if (FAILED(Shell_NotifyIconGetRect(&id, &g_iconRect))) return;
    if (!g_hook) g_hook = SetWindowsHookExW(WH_MOUSE_LL, MouseHook, ThisModule(), 0);
}

static void StopHook() {
    if (g_hook) UnhookWindowsHookEx(g_hook);
    g_hook = nullptr;
}

static void Wheel(int delta) {
    if (!g_vol) return;
    float v = 0;
    if (FAILED(g_vol->GetMasterVolumeLevelScalar(&v))) return;
    v = std::clamp(v + delta / (float)WHEEL_DELTA * g_step / 100.0f, 0.0f, 1.0f);
    v = std::round(v * 100.0f) / 100.0f;
    g_vol->SetMasterVolumeLevelScalar(v, nullptr);
    BOOL m = FALSE;
    if (delta > 0 && SUCCEEDED(g_vol->GetMute(&m)) && m) g_vol->SetMute(FALSE, nullptr);
}

static void ToggleMute() {
    BOOL m = FALSE;
    if (g_vol && SUCCEEDED(g_vol->GetMute(&m))) g_vol->SetMute(!m, nullptr);
}

// ---------------- menu ----------------
// 2.0.1.11: the classic sound window first, the page of the Settings app and the mixer one click away.
static void Open(PCWSTR file, PCWSTR args) { ShellExecuteW(nullptr, L"open", file, args, nullptr, SW_SHOWNORMAL); }

static void ShowMenu(POINT at) {
    static bool open;   // the menu runs its own message loop: a second right click must not start another
    if (open) return;
    HMENU m = CreatePopupMenu();
    if (!m) return;
    int pct;
    bool muted;
    bool ok = ReadLevel(&pct, &muted);
    bool it = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ITALIAN;
    AppendMenuW(m, MF_STRING | (ok ? 0 : MF_GRAYED) | (ok && muted ? MF_CHECKED : 0), 1, it ? L"Audio muto" : L"Mute");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 2, it ? L"Impostazioni audio classiche" : L"Classic sound settings");
    AppendMenuW(m, MF_STRING, 3, it ? L"Impostazioni audio moderne" : L"Modern sound settings");
    AppendMenuW(m, MF_STRING, 4, it ? L"Mixer volume" : L"Volume mixer");
    SetMenuDefaultItem(m, 2, FALSE);
    open = true;
    StopHook();
    SetForegroundWindow(g_wnd);   // otherwise a click elsewhere does not close it
    int cmd = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, at.x, at.y, g_wnd, nullptr);
    open = false;
    DestroyMenu(m);
    switch (cmd) {
        case 1: ToggleMute(); break;
        case 2: Open(L"control.exe", L"mmsys.cpl"); break;
        case 3: Open(L"ms-settings:sound", nullptr); break;
        case 4: Open(L"ms-settings:apps-volume", nullptr); break;
    }
}

// ---------------- window ----------------

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_OGD_TRAY:
            switch (LOWORD(lp)) {
                case WM_MOUSEMOVE: StartHook(); break;
                case NIN_SELECT: case NIN_KEYSELECT:
                    Open(L"ms-settings:apps-volume", nullptr);
                    break;
                case WM_CONTEXTMENU: ShowMenu({(short)LOWORD(wp), (short)HIWORD(wp)}); break;
                case WM_MBUTTONUP: ToggleMute(); break;
            }
            return 0;
        case WM_OGD_UPDATE: UpdateIcon(false); return 0;
        case WM_OGD_REBIND: Bind(); UpdateIcon(false); return 0;
        case WM_OGD_WHEEL: Wheel((int)(SHORT)wp); return 0;
        case WM_OGD_LEAVE: StopHook(); return 0;
        case WM_OGD_RELOAD: LoadSettings(); return 0;
        case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE: UpdateIcon(false); return 0;   // light/dark taskbar, DPI
        case WM_CLOSE: DestroyWindow(w); return 0;
        case WM_DESTROY: StopHook(); RemoveIcon(); PostQuitMessage(0); return 0;
    }
    if (msg == g_taskbarCreated && g_taskbarCreated) {   // the taskbar was recreated: the icon must be added again
        g_added = false;
        UpdateIcon(true);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

// Only the explorer.exe that owns the taskbar shows the icon (other explorer windows may run in their own process).
static bool WaitForOwnShell() {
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
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                                   (void**)&g_enum)))
        g_enum->RegisterEndpointNotificationCallback(&g_deviceCallback);
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = ThisModule();
    wc.lpszClassName = kClass;
    RegisterClassW(&wc);
    g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW, kClass, L"OGD Volume", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
                            wc.hInstance, nullptr);
    if (g_wnd) {
        // Uninit may have run while the window was being created: it could not post WM_CLOSE to it.
        if (WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0) {
            DestroyWindow(g_wnd);
        } else {
            Bind();
            UpdateIcon(true);
        }
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    g_wnd = nullptr;
    Unbind();
    if (g_enum) {
        g_enum->UnregisterEndpointNotificationCallback(&g_deviceCallback);
        g_enum->Release();
        g_enum = nullptr;
    }
    if (g_icon) DestroyIcon(g_icon);
    g_icon = nullptr;
    UnregisterClassW(kClass, wc.hInstance);
    CoUninitialize();
    return 0;
}

// ---------------- mod callbacks ----------------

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
}

void Wh_ModUninit() {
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
