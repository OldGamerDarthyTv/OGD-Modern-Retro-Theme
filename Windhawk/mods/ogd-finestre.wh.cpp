// ==WindhawkMod==
// @id              ogd-finestre
// @name            OGD Finestre
// @description     Angoli e bordi di tutte le finestre in stile #OGD, decisi da DWM: nessun programma e nessun gioco viene toccato
// @version         1.0.0
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-RetroShell
// @include         dwm.exe
// @architecture    x86-64
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Finestre

Parte del pacchetto mod #OGD di **OGD RetroShell**.

Angoli e bordi delle finestre di **tutti** i programmi, cambiati nel punto in cui
Windows li disegna: **dwm.exe**. Nessun altro processo viene toccato, quindi
giochi, anticheat e programmi restano come sono.

## Prima di usarlo
Windhawk normalmente non entra in dwm.exe. Apri **Windhawk > Impostazioni >
Impostazioni avanzate** e aggiungi `dwm.exe` alla lista dei processi inclusi,
poi riavvia il PC (o esci e rientra).

## Impostazioni
- **Angoli**: come Windows, oppure squadrati (stile Windows 10 / #OGD).
- **Bordo**: come Windows, invisibile, oro #OGD, grigio #OGD o un colore tuo
  (`#AARRGGBB`, es. `#FFE8B84A`).
- Le finestre massimizzate restano senza bordo, come fa Windows.

Disattivando il mod tutto torna come prima.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD RetroShell**: [github.com/OldGamerDarthyTv/OGD-RetroShell](https://github.com/OldGamerDarthyTv/OGD-RetroShell)

## Crediti
Idea e simboli di DWM studiati dai mod di Windhawk:
- *Disable rounded corners* (ramensoftware/windhawk-mods, MIT)
- *Window Border Customizer* di Lockframe (MIT)
- *Invisible Window Borders* di Bo0ii (MIT), *Windows 10 Colorization Tweaks*
  di aubymori (MIT): sostituiti da questo mod, che non entra in ogni processo.
Codice scritto da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- angoli: squadrati
  $name: Angoli delle finestre
  $options:
  - windows: Come Windows (arrotondati)
  - squadrati: Squadrati (#OGD)
- bordo: oro
  $name: Bordo delle finestre
  $options:
  - windows: Come Windows
  - invisibile: Invisibile
  - oro: Oro #OGD
  - grigio: Grigio #OGD
  - personalizzato: Colore personalizzato
- colore: "#FFE8B84A"
  $name: Colore personalizzato
  $description: Formato #AARRGGBB (AA = opacità). Usato solo con "Colore personalizzato".
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <atomic>
#include <cwchar>

// DWM's colour (D3DCOLORVALUE): floats 0..1.
struct OgdColor {
    float r, g, b, a;
};

enum class Corners { Windows, Square };
enum class Border { Windows, Invisible, Gold, Grey, Custom };

static std::atomic<int> g_corners{(int)Corners::Square};
static std::atomic<int> g_border{(int)Border::Gold};
static OgdColor g_custom{0.909f, 0.722f, 0.290f, 1.0f};
static SRWLOCK g_lock = SRWLOCK_INIT;

static bool ParseArgb(const wchar_t* text, OgdColor* out) {
    if (!text || text[0] != L'#') return false;
    size_t n = wcslen(text + 1);
    if (n != 6 && n != 8) return false;
    unsigned long v = wcstoul(text + 1, nullptr, 16);
    unsigned a = n == 8 ? (v >> 24) & 0xFF : 0xFF;
    out->a = a / 255.0f;
    out->r = ((v >> 16) & 0xFF) / 255.0f;
    out->g = ((v >> 8) & 0xFF) / 255.0f;
    out->b = (v & 0xFF) / 255.0f;
    return true;
}

static void LoadSettings() {
    PCWSTR c = Wh_GetStringSetting(L"angoli");
    g_corners = (c && wcscmp(c, L"windows") == 0) ? (int)Corners::Windows : (int)Corners::Square;
    Wh_FreeStringSetting(c);

    PCWSTR b = Wh_GetStringSetting(L"bordo");
    Border border = Border::Gold;
    if (b) {
        if (wcscmp(b, L"windows") == 0) border = Border::Windows;
        else if (wcscmp(b, L"invisibile") == 0) border = Border::Invisible;
        else if (wcscmp(b, L"grigio") == 0) border = Border::Grey;
        else if (wcscmp(b, L"personalizzato") == 0) border = Border::Custom;
    }
    Wh_FreeStringSetting(b);

    PCWSTR hex = Wh_GetStringSetting(L"colore");
    OgdColor parsed;
    AcquireSRWLockExclusive(&g_lock);
    if (ParseArgb(hex, &parsed)) g_custom = parsed;
    ReleaseSRWLockExclusive(&g_lock);
    Wh_FreeStringSetting(hex);
    g_border = (int)border;
    Wh_Log(L"angoli=%d bordo=%d", g_corners.load(), g_border.load());
}

// ---- corners: CTopLevelWindow::GetEffectiveCornerStyle ----
// 0 = not rounded (the value "Disable rounded corners" returns).
using GetEffectiveCornerStyle_t = int(WINAPI*)(void* pThis);
static GetEffectiveCornerStyle_t GetEffectiveCornerStyle_Original;
static int WINAPI GetEffectiveCornerStyle_Hook(void* pThis) {
    if (g_corners == (int)Corners::Square) return 0;
    return GetEffectiveCornerStyle_Original(pThis);
}

// ---- border colour: CWindowBorder::SetBorderParameters ----
using SetBorderParameters_t = long(WINAPI*)(void* pThis, const RECT& rect, float radius, int dpi,
                                            const OgdColor& color, int borderStyle, int shadowStyle);
static SetBorderParameters_t SetBorderParameters_Original;
static long WINAPI SetBorderParameters_Hook(void* pThis, const RECT& rect, float radius, int dpi,
                                            const OgdColor& color, int borderStyle, int shadowStyle) {
    int mode = g_border;
    // Windows' own colour, and maximized windows (DWM passes a transparent border): untouched.
    if (mode == (int)Border::Windows || color.a <= 0.001f) {
        return SetBorderParameters_Original(pThis, rect, radius, dpi, color, borderStyle, shadowStyle);
    }
    OgdColor c;
    switch (mode) {
        case (int)Border::Invisible: c = {0.0f, 0.0f, 0.0f, 0.0f}; break;
        case (int)Border::Grey: c = {0x2A / 255.0f, 0x2A / 255.0f, 0x36 / 255.0f, 1.0f}; break;   // #2A2A36
        case (int)Border::Custom:
            AcquireSRWLockShared(&g_lock);
            c = g_custom;
            ReleaseSRWLockShared(&g_lock);
            break;
        default: c = {0xE8 / 255.0f, 0xB8 / 255.0f, 0x4A / 255.0f, 1.0f}; break;                   // #E8B84A
    }
    return SetBorderParameters_Original(pThis, rect, radius, dpi, c, borderStyle, shadowStyle);
}

// Translucent/invisible colours need DWM to stop forcing an opaque edge.
using EdgeBorderMustBeOpaque_t = int(WINAPI*)(void* pThis);
static EdgeBorderMustBeOpaque_t EdgeBorderMustBeOpaque_Original;
static int WINAPI EdgeBorderMustBeOpaque_Hook(void* pThis) {
    if (g_border == (int)Border::Windows) return EdgeBorderMustBeOpaque_Original(pThis);
    return 0;
}

// Every window redraws its frame (colour change notice), so a new setting shows at once.
static void Redraw() {
    PostMessageW(HWND_BROADCAST, WM_DWMCOLORIZATIONCOLORCHANGED, 0, 0);
}

BOOL Wh_ModInit() {
    LoadSettings();
    HMODULE udwm = LoadLibraryW(L"uDWM.dll");
    if (!udwm) {
        Wh_Log(L"uDWM.dll non caricata: questo mod va incluso solo in dwm.exe");
        return FALSE;
    }
    WindhawkUtils::SYMBOL_HOOK hooks[] = {
        {{LR"(private: enum CORNER_STYLE __cdecl CTopLevelWindow::GetEffectiveCornerStyle(void))"},
         (void**)&GetEffectiveCornerStyle_Original, (void*)GetEffectiveCornerStyle_Hook, true},
        {{LR"(public: long __cdecl CWindowBorder::SetBorderParameters(struct tagRECT const &,float,int,struct _D3DCOLORVALUE const &,enum CWindowBorder::BorderStyle,enum CWindowBorder::ShadowStyle))"},
         (void**)&SetBorderParameters_Original, (void*)SetBorderParameters_Hook, true},
        {{LR"(private: int __cdecl CTopLevelWindow::EdgeBorderMustBeOpaque(void))",
          LR"(private: int __cdecl CTopLevelWindow::EdgeBorderMustBeOpaque(void)const )"},
         (void**)&EdgeBorderMustBeOpaque_Original, (void*)EdgeBorderMustBeOpaque_Hook, true},
    };
    if (!WindhawkUtils::HookSymbols(udwm, hooks, ARRAYSIZE(hooks))) {
        Wh_Log(L"simboli di uDWM non trovati: questa versione di Windows non e supportata");
        return FALSE;
    }
    Wh_Log(L"angoli %s, bordo %s", GetEffectiveCornerStyle_Original ? L"ok" : L"NON agganciati",
           SetBorderParameters_Original ? L"ok" : L"NON agganciato");
    return TRUE;
}

void Wh_ModAfterInit() {
    Redraw();
}

void Wh_ModSettingsChanged() {
    LoadSettings();
    Redraw();
}

void Wh_ModUninit() {
    Redraw();
}
