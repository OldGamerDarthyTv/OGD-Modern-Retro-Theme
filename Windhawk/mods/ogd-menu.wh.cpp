// ==WindhawkMod==
// @id              ogd-menu
// @name            OGD Menu ed Esplora file
// @description     Menu, finestre e dialoghi di Esplora file piatti come Windows 10; menu contestuale classico e barra multifunzione, senza DLL
// @version         1.0.0.8-beta
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -ldwmapi -lole32 -luser32
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Menu ed Esplora file

Parte del pacchetto mod #OGD di **OGD Modern Retro Theme**. Fa quello che prima faceva
la DLL di OGD RetroShell (`C:\Windows\dxgi.dll`), ma dentro Windhawk: niente
file messi in Windows, e spegnendo il mod tutto torna com'era.

**Finestre piatte** (solo le finestre di explorer.exe):
- angoli **squadrati** e niente effetto **Mica** per Esplora file, i dialoghi
  (Proprieta, Esegui, conferme) e la finestra di copia;
- angoli squadrati anche per **menu**, suggerimenti ed elenchi a discesa;
- a scelta: bordo di 1 pixel nel **colore principale** (come Windows 10),
  finestre che si aprono e si chiudono **senza animazione**, barra del titolo
  della finestra attiva nel colore principale, e le stesse regole per **tutte**
  le altre finestre con barra del titolo di explorer.exe.

**Menu contestuale classico** (a scelta): con il tasto destro si apre subito
il menu completo di Windows 10, senza "Mostra altre opzioni".

**Barra multifunzione** (a scelta): Esplora file usa la barra multifunzione
(ribbon) di Windows 10 al posto della barra dei comandi di Windows 11.

Come funziona: Esplora file usa il menu e la barra vecchi quando quelli nuovi
"non ci sono"; il mod risponde *non registrato* solo a quelle richieste, e solo
quando arrivano da shell32.dll o ExplorerFrame.dll. Le finestre piatte usano gli
attributi documentati di DWM. Il menu classico e la barra multifunzione valgono
per le finestre aperte **dopo** averli accesi: per il desktop riavvia Esplora
risorse.

Entra solo in **explorer.exe**: nessun altro programma e nessun gioco viene toccato.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)

## Crediti
Il comportamento di Esplora file (menu e barra vecchi quando i nuovi non si
possono creare) e documentato dal progetto ExplorerPatcher; qui e scritto da
capo da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- tema: app
  $name: Tema
  $description: >-
    "Quello scelto nell'app" segue la scelta fatta in OGD Modern Retro Theme o in
    OGD Start e cambia al volo, senza ricompilare. Senza una scelta vale Windows 10.
  $options:
  - app: Quello scelto nell'app o in OGD Start
  - win10: Windows 10
  - win8: Windows 8
  - win7: Windows 7
  - winxp: Windows XP
- piatte: true
  $name: Finestre, dialoghi e menu di Esplora file piatti
  $description: >-
    Niente effetto Mica e angoli del tema: squadrati con Windows 10 e 8,
    arrotondati con Windows 7 e XP.
- bordo: true
  $name: Bordo di 1 pixel nel colore del tema
- istantanee: true
  $name: Finestre senza animazione di apertura e chiusura
- titolo: true
  $name: Barra del titolo della finestra attiva nel colore del tema
- ovunque: true
  $name: Anche le altre finestre di explorer.exe con barra del titolo
- menuClassico: false
  $name: Menu contestuale classico (tasto destro) di Windows 10
  $description: >-
    Vale per le finestre aperte dopo averlo acceso; per il desktop riavvia
    Esplora risorse.
- multifunzione: false
  $name: Barra multifunzione (ribbon) di Windows 10 in Esplora file
  $description: Vale per le finestre di Esplora file aperte dopo averla accesa.
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <dwmapi.h>
#include <objbase.h>
#include <windows.h>

#include <cwchar>
#include <iterator>
#include <mutex>
#include <unordered_set>

// ---------------- the theme (same block in ogd-stile and ogd-menu) ----------------
// The choice lives in HKCU\Software\OGD\RetroShell\Skin, value "Skin": the app and OGD Start write it, the mod
// listens to it and changes look at once, with no recompile and no administrator rights.

enum Theme { kWin10, kWin8, kWin7, kWinXp };

static constexpr wchar_t kThemeKey[] = L"Software\\OGD\\RetroShell\\Skin";
static constexpr wchar_t kThemeSetting[] = L"tema";   // in the single file this setting belongs to no group

static Theme ReadTheme() {
    static const wchar_t* const ids[] = {L"win10", L"win8", L"win7", L"winxp"};
    PCWSTR set = Wh_GetStringSetting(kThemeSetting);
    wchar_t id[16] = {};
    if (set && *set && wcscmp(set, L"app") != 0) {
        wcsncpy(id, set, 15);
    } else {
        DWORD size = sizeof(id);
        if (RegGetValueW(HKEY_CURRENT_USER, kThemeKey, L"Skin", RRF_RT_REG_SZ, nullptr, id, &size) != ERROR_SUCCESS) id[0] = 0;
    }
    Wh_FreeStringSetting(set);
    for (int i = 0; i < 4; i++)
        if (_wcsicmp(id, ids[i]) == 0) return (Theme)i;
    return kWin10;
}

static Theme g_theme;
static HANDLE g_themeStop, g_themeThread;
static void OnThemeChanged();

static DWORD WINAPI ThemeThread(LPVOID) {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kThemeKey, 0, nullptr, 0, KEY_NOTIFY | KEY_QUERY_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return 0;
    HANDLE changed = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE waits[] = {g_themeStop, changed};
    while (changed && RegNotifyChangeKeyValue(key, FALSE, REG_NOTIFY_CHANGE_LAST_SET, changed, TRUE) == ERROR_SUCCESS) {
        // Asked for the notification first, then read: a change in between is never lost.
        Theme now = ReadTheme();
        if (now != g_theme) {
            g_theme = now;
            OnThemeChanged();
        }
        if (WaitForMultipleObjects(2, waits, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) break;
    }
    if (changed) CloseHandle(changed);
    RegCloseKey(key);
    return 0;
}

static void StartThemeWatch() {
    g_themeStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_themeThread = g_themeStop ? CreateThread(nullptr, 0, ThemeThread, nullptr, 0, nullptr) : nullptr;
}

static void StopThemeWatch() {
    if (g_themeStop) SetEvent(g_themeStop);
    if (g_themeThread) {
        WaitForSingleObject(g_themeThread, INFINITE);
        CloseHandle(g_themeThread);
    }
    if (g_themeStop) CloseHandle(g_themeStop);
    g_themeStop = g_themeThread = nullptr;
}

// ---------------- settings ----------------

static bool g_flat, g_border, g_instant, g_title, g_everywhere, g_classicMenu, g_ribbon;

static void LoadSettings() {
    g_theme = ReadTheme();
    g_flat = Wh_GetIntSetting(L"piatte") != 0;
    g_border = Wh_GetIntSetting(L"bordo") != 0;
    g_instant = Wh_GetIntSetting(L"istantanee") != 0;
    g_title = Wh_GetIntSetting(L"titolo") != 0;
    g_everywhere = Wh_GetIntSetting(L"ovunque") != 0;
    g_classicMenu = Wh_GetIntSetting(L"menuClassico") != 0;
    g_ribbon = Wh_GetIntSetting(L"multifunzione") != 0;
}

// ---------------- flat windows (documented DWM attributes, only windows of this process) ----------------

// Values from dwmapi.h (Windows 11 SDK), repeated so older headers build too.
constexpr DWORD kAttrCornerPreference = 33;  // DWMWA_WINDOW_CORNER_PREFERENCE
constexpr DWORD kAttrBorderColor = 34;       // DWMWA_BORDER_COLOR
constexpr DWORD kAttrCaptionColor = 35;      // DWMWA_CAPTION_COLOR
constexpr DWORD kAttrTextColor = 36;         // DWMWA_TEXT_COLOR
constexpr DWORD kAttrSystemBackdrop = 38;    // DWMWA_SYSTEMBACKDROP_TYPE
constexpr DWORD kAttrTransitionsOff = 3;     // DWMWA_TRANSITIONS_FORCEDISABLED
constexpr DWORD kColorDefault = 0xFFFFFFFF;  // DWMWA_COLOR_DEFAULT
constexpr int kCornerDefault = 0, kCornerDoNotRound = 1, kCornerRound = 2, kCornerRoundSmall = 3;
constexpr int kBackdropAuto = 0, kBackdropNone = 1;

enum class Kind { Ignore, Frame, Popup };

struct ClassRule {
    const wchar_t* name;
    Kind kind;
};

// Frame: File Explorer windows and dialogs (corners, no Mica, optional border). Popup: menus and tooltips (corners).
static const ClassRule kRules[] = {
    {L"CabinetWClass", Kind::Frame},          // File Explorer
    {L"ExploreWClass", Kind::Frame},          // File Explorer (legacy class)
    {L"#32770", Kind::Frame},                 // dialogs: properties, run, confirmations
    {L"OperationStatusWindow", Kind::Frame},  // copy/move progress
    {L"#32768", Kind::Popup},                 // Win32 menus (classic context menu included)
    {L"tooltips_class32", Kind::Popup},       // tooltips
    {L"DropDown", Kind::Popup},               // address bar / search drop-downs
    {L"ComboLBox", Kind::Popup},              // lists of combo boxes in dialogs
    {L"Auto-Suggest Dropdown", Kind::Popup},  // address bar auto-complete
};

// Never touched: shell surfaces and XAML/composition hosts.
static const wchar_t* const kDenyExact[] = {
    L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Progman", L"WorkerW", L"NotifyIconOverflowWindow",
    L"TaskListThumbnailWnd", L"MultitaskingViewFrame", L"ForegroundStaging", L"Shell_InputSwitchTopLevelWindow",
    L"ApplicationFrameWindow", L"TopLevelWindowForOverflowXamlIsland", L"XamlExplorerHostIslandWindow",
};
static const wchar_t* const kDenyContains[] = {L"Xaml", L"Windows.UI.", L"DesktopWindowContentBridge", L"CoreWindow", L"OGD."};

static std::mutex g_lock;
static std::unordered_set<HWND> g_touched;   // windows we changed: put back when the mod stops
static HWND g_accented = nullptr;
static HANDLE g_flatThread = nullptr;
static DWORD g_flatThreadId = 0;

// Windows 10 drew a 1 px border in the accent colour. DwmGetColorizationColor gives 0xAARRGGBB, DWM wants COLORREF.
static DWORD AccentAsColorRef() {
    DWORD argb = 0;
    BOOL opaque = FALSE;
    if (FAILED(DwmGetColorizationColor(&argb, &opaque))) return kColorDefault;
    return RGB((argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF);
}

// How each theme draws the windows (in the order of Theme). kAccent = the user's accent colour, as Windows 10 did.
constexpr DWORD kAccent = 0xFFFFFFFE;
struct WindowLook {
    int corner, popupCorner;
    DWORD border, caption;
};
static const WindowLook kLooks[] = {
    {kCornerDoNotRound, kCornerDoNotRound, kAccent, kAccent},
    {kCornerDoNotRound, kCornerDoNotRound, RGB(0x4F, 0xB3, 0xA9), RGB(0x4F, 0xB3, 0xA9)},
    {kCornerRound, kCornerRoundSmall, RGB(0x7F, 0xA9, 0xCC), RGB(0xA9, 0xCB, 0xE8)},
    {kCornerRound, kCornerDoNotRound, RGB(0x1C, 0x55, 0xD6), RGB(0x1C, 0x55, 0xD6)},
};
static DWORD ThemeColor(DWORD c) { return c == kAccent ? AccentAsColorRef() : c; }

static bool IsDenied(const wchar_t* name) {
    for (const wchar_t* d : kDenyExact)
        if (wcscmp(name, d) == 0) return true;
    for (const wchar_t* d : kDenyContains)
        if (wcsstr(name, d)) return true;
    return false;
}

static Kind ClassifyWindow(HWND w) {
    wchar_t name[128] = {};
    if (!GetClassNameW(w, name, (int)std::size(name)) || IsDenied(name)) return Kind::Ignore;
    for (const ClassRule& r : kRules)
        if (wcscmp(name, r.name) == 0) return r.kind;
    if (g_everywhere) {
        // Any other real window of explorer.exe: full title bar, not a composition surface.
        LONG_PTR style = GetWindowLongPtrW(w, GWL_STYLE), ex = GetWindowLongPtrW(w, GWL_EXSTYLE);
        if ((style & WS_CAPTION) == WS_CAPTION && !(style & WS_CHILD) && !(ex & WS_EX_NOREDIRECTIONBITMAP)) return Kind::Frame;
    }
    return Kind::Ignore;
}

static bool IsOurTopLevel(HWND w) {
    if (!w || !IsWindow(w) || GetAncestor(w, GA_ROOT) != w) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();   // DWM accepts these attributes only from the window's own process
}

// Title bar of the active window in the accent colour; text black or white, whichever reads better.
static void SetTitleColors(HWND w, bool accent) {
    DWORD caption = kColorDefault, text = kColorDefault;
    if (accent) {
        caption = ThemeColor(kLooks[g_theme].caption);
        if (caption != kColorDefault) {
            double luma = 0.299 * GetRValue(caption) + 0.587 * GetGValue(caption) + 0.114 * GetBValue(caption);
            text = luma > 150.0 ? RGB(0, 0, 0) : RGB(255, 255, 255);
        }
    }
    DwmSetWindowAttribute(w, kAttrCaptionColor, &caption, sizeof(caption));
    DwmSetWindowAttribute(w, kAttrTextColor, &text, sizeof(text));
}

static void OnForeground(HWND w) {
    if (!g_title) return;
    if (g_accented && g_accented != w && IsWindow(g_accented)) SetTitleColors(g_accented, false);
    g_accented = nullptr;
    if (IsOurTopLevel(w) && ClassifyWindow(w) == Kind::Frame) {
        SetTitleColors(w, true);
        g_accented = w;
    }
}

static void ApplyFlat(HWND w) {
    if (!IsOurTopLevel(w)) return;
    Kind kind = ClassifyWindow(w);
    if (kind == Kind::Ignore) return;
    int corner = kind == Kind::Popup ? kLooks[g_theme].popupCorner : kLooks[g_theme].corner;
    DwmSetWindowAttribute(w, kAttrCornerPreference, &corner, sizeof(corner));
    if (kind == Kind::Frame) {
        int backdrop = kBackdropNone;
        DwmSetWindowAttribute(w, kAttrSystemBackdrop, &backdrop, sizeof(backdrop));
        if (g_border) {
            DWORD border = ThemeColor(kLooks[g_theme].border);
            DwmSetWindowAttribute(w, kAttrBorderColor, &border, sizeof(border));
        }
        if (g_instant) {
            BOOL off = TRUE;   // open/close/minimise without animation
            DwmSetWindowAttribute(w, kAttrTransitionsOff, &off, sizeof(off));
        }
        if (g_title && w == GetForegroundWindow()) {
            SetTitleColors(w, true);
            g_accented = w;
        }
    }
    std::lock_guard<std::mutex> lock(g_lock);
    g_touched.insert(w);
}

// Puts back the Windows defaults on every window we changed (the mod is being turned off).
static void RestoreFlat() {
    std::lock_guard<std::mutex> lock(g_lock);
    for (HWND w : g_touched) {
        if (!IsWindow(w)) continue;
        int corner = kCornerDefault, backdrop = kBackdropAuto;
        DWORD color = kColorDefault;
        BOOL on = FALSE;
        DwmSetWindowAttribute(w, kAttrCornerPreference, &corner, sizeof(corner));
        if (ClassifyWindow(w) == Kind::Frame) {
            DwmSetWindowAttribute(w, kAttrSystemBackdrop, &backdrop, sizeof(backdrop));
            DwmSetWindowAttribute(w, kAttrBorderColor, &color, sizeof(color));
            DwmSetWindowAttribute(w, kAttrTransitionsOff, &on, sizeof(on));
            DwmSetWindowAttribute(w, kAttrCaptionColor, &color, sizeof(color));
            DwmSetWindowAttribute(w, kAttrTextColor, &color, sizeof(color));
        }
    }
    g_touched.clear();
    g_accented = nullptr;
}

static void CALLBACK OnWinEvent(HWINEVENTHOOK, DWORD event, HWND w, LONG obj, LONG child, DWORD, DWORD) {
    if (obj != OBJID_WINDOW || child != CHILDID_SELF) return;
    if (event == EVENT_OBJECT_CREATE || event == EVENT_OBJECT_SHOW) ApplyFlat(w);
    else if (event == EVENT_SYSTEM_FOREGROUND) OnForeground(w);
    else if (event == EVENT_OBJECT_DESTROY) {
        std::lock_guard<std::mutex> lock(g_lock);
        g_touched.erase(w);
        if (g_accented == w) g_accented = nullptr;
    }
}

static constexpr UINT kMsgTheme = WM_APP + 1;

// On the theme thread: the windows belong to the flat-windows thread, so the work is handed to it.
static void OnThemeChanged() {
    if (g_flatThread) PostThreadMessageW(g_flatThreadId, kMsgTheme, 0, 0);
}

static BOOL CALLBACK OnExistingWindow(HWND w, LPARAM) {
    ApplyFlat(w);
    return TRUE;
}

static DWORD WINAPI FlatThread(LPVOID) {
    // Out-of-context hook limited to this process: the callbacks arrive on this thread's queue.
    HWINEVENTHOOK hook = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_SHOW, nullptr, OnWinEvent,
                                         GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT);
    if (!hook) {
        Wh_Log(L"Finestre piatte: SetWinEventHook non riuscito (%lu)", GetLastError());
        return 0;
    }
    // Foreground changes come from any process (another app taking the focus turns ours back to inactive colours).
    HWINEVENTHOOK fg = g_title ? SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnWinEvent,
                                                 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNTHREAD)
                               : nullptr;
    EnumWindows(OnExistingWindow, 0);   // windows that were there before the hook
    Wh_Log(L"Finestre piatte attive (bordo=%d, istantanee=%d, titolo=%d, ovunque=%d)", g_border, g_instant, g_title, g_everywhere);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!m.hwnd && m.message == kMsgTheme) {
            EnumWindows(OnExistingWindow, 0);
            OnForeground(GetForegroundWindow());
            continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (fg) UnhookWinEvent(fg);
    UnhookWinEvent(hook);
    return 0;
}

// ---------------- classic context menu and ribbon (File Explorer falls back to them) ----------------

// Windows-internal COM identifiers (facts about the OS, not code).
static constexpr CLSID kXamlIslandViewAdapter = {0x6480100B, 0x5A83, 0x4D1E, {0x9F, 0x69, 0x8A, 0xE5, 0xA8, 0x8E, 0x9A, 0x33}};
static constexpr CLSID kFileExplorerFolderView = {0x2AA9162E, 0xC906, 0x4DD9, {0xAD, 0x0B, 0x3D, 0x24, 0xA8, 0xEE, 0xF5, 0xA0}};
static constexpr CLSID kContextMenuPresenterLegacy = {0x86CA1AA0, 0x34AA, 0x4E8B, {0xA5, 0x09, 0x50, 0xC9, 0x05, 0xBA, 0xE2, 0xA2}};
static constexpr CLSID kContextMenuPresenter = {0x51668040, 0x5E31, 0x4023, {0xBB, 0xE3, 0x14, 0x91, 0x63, 0xBD, 0x80, 0xF1}};
static constexpr GUID kSidContextMenuPresenter = {0xB306C5B1, 0xB4F2, 0x473C, {0xB6, 0xFF, 0x70, 0x1B, 0x24, 0x6C, 0xE2, 0xD2}};
// Accelerator table ExplorerFrame loads for the Windows 11 address bar: with the ribbon it steals Alt+D.
static constexpr UINT kModernNavigationAccelerators = 262;

enum class Caller { Other, Shell32, ExplorerFrame };

// Which module made the call: the refusals apply only to shell32.dll and ExplorerFrame.dll, as in the old DLL.
static Caller CallerOf(void* returnAddress) {
    HMODULE m = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR)returnAddress, &m) || !m)
        return Caller::Other;
    if (m == GetModuleHandleW(L"shell32.dll")) return Caller::Shell32;
    if (m == GetModuleHandleW(L"ExplorerFrame.dll")) return Caller::ExplorerFrame;
    return Caller::Other;
}

static bool IsContextMenuPresenter(REFCLSID c) {
    return IsEqualCLSID(c, kContextMenuPresenterLegacy) || IsEqualCLSID(c, kContextMenuPresenter);
}

using CoCreateInstance_t = HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
using QueryService_t = HRESULT(WINAPI*)(IUnknown*, REFGUID, REFIID, void**);
using LoadAcceleratorsW_t = HACCEL(WINAPI*)(HINSTANCE, LPCWSTR);
static CoCreateInstance_t CoCreateInstance_Original;
static QueryService_t QueryService_Original;
static LoadAcceleratorsW_t LoadAcceleratorsW_Original;

static HRESULT WINAPI CoCreateInstance_Hook(REFCLSID clsid, LPUNKNOWN outer, DWORD ctx, REFIID iid, LPVOID* ppv) {
    // Cheap check first: only the four objects below are ever refused.
    bool menu = g_classicMenu && IsContextMenuPresenter(clsid);
    bool ribbonFrame = g_ribbon && IsEqualCLSID(clsid, kXamlIslandViewAdapter);
    bool ribbonView = g_ribbon && IsEqualCLSID(clsid, kFileExplorerFolderView);
    if (menu || ribbonFrame || ribbonView) {
        Caller who = CallerOf(__builtin_return_address(0));
        if ((menu && who != Caller::Other) || (ribbonFrame && who == Caller::ExplorerFrame) || (ribbonView && who == Caller::Shell32)) {
            if (ppv) *ppv = nullptr;
            return REGDB_E_CLASSNOTREG;   // File Explorer then uses the Windows 10 menu / ribbon
        }
    }
    return CoCreateInstance_Original(clsid, outer, ctx, iid, ppv);
}

static HRESULT WINAPI QueryService_Hook(IUnknown* site, REFGUID service, REFIID iid, void** ppv) {
    if (g_classicMenu && IsEqualGUID(service, kSidContextMenuPresenter) && CallerOf(__builtin_return_address(0)) == Caller::Shell32) {
        if (ppv) *ppv = nullptr;
        return E_FAIL;   // folder view (desktop and folders)
    }
    return QueryService_Original(site, service, iid, ppv);
}

static HACCEL WINAPI LoadAcceleratorsW_Hook(HINSTANCE inst, LPCWSTR table) {
    if (g_ribbon && IS_INTRESOURCE(table) && (UINT)(UINT_PTR)table == kModernNavigationAccelerators &&
        CallerOf(__builtin_return_address(0)) == Caller::ExplorerFrame)
        return nullptr;
    return LoadAcceleratorsW_Original(inst, table);
}

static bool HookExport(const wchar_t* dll, const char* name, void* hook, void** original) {
    HMODULE m = GetModuleHandleW(dll);
    if (!m) m = LoadLibraryExW(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    void* target = m ? (void*)GetProcAddress(m, name) : nullptr;
    if (!target || !Wh_SetFunctionHook(target, hook, original)) {
        Wh_Log(L"Menu: aggancio di %S non riuscito", name);
        return false;
    }
    return true;
}

// ---------------- mod callbacks ----------------

BOOL Wh_ModInit() {
    LoadSettings();
    if (g_classicMenu || g_ribbon) {
        HookExport(L"combase.dll", "CoCreateInstance", (void*)CoCreateInstance_Hook, (void**)&CoCreateInstance_Original);
        if (g_classicMenu) HookExport(L"shcore.dll", "IUnknown_QueryService", (void*)QueryService_Hook, (void**)&QueryService_Original);
        if (g_ribbon) HookExport(L"user32.dll", "LoadAcceleratorsW", (void*)LoadAcceleratorsW_Hook, (void**)&LoadAcceleratorsW_Original);
        Wh_Log(L"Menu classico=%d, barra multifunzione=%d", g_classicMenu, g_ribbon);
    }
    if (g_flat) {
        g_flatThread = CreateThread(nullptr, 0, FlatThread, nullptr, 0, &g_flatThreadId);
        if (!g_flatThread) Wh_Log(L"Finestre piatte: thread non avviato (%lu)", GetLastError());
        StartThemeWatch();
    }
    return TRUE;
}

void Wh_ModUninit() {
    StopThemeWatch();
    if (g_flatThread) {
        PostThreadMessageW(g_flatThreadId, WM_QUIT, 0, 0);
        WaitForSingleObject(g_flatThread, 5000);
        CloseHandle(g_flatThread);
        g_flatThread = nullptr;
    }
    RestoreFlat();
}
