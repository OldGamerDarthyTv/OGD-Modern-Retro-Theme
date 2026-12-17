// ==WindhawkMod==
// @id              ogd-dischi
// @name            OGD Dischi
// @description     Grafico dello spazio nelle proprieta del disco in stile #OGD: anello piatto con percentuale, colori delle barre OGD
// @version         1.0.0
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-RetroShell
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Dischi

Parte del pacchetto mod #OGD di **OGD RetroShell**.

Nelle **Proprieta** di un disco (scheda Generale), il cerchio blu di Windows
diventa un grafico #OGD:
- **Anello #OGD** (predefinito): anello piatto con la percentuale usata al centro.
- **Torta piatta**: torta piena, senza ombre.
- **Torta 3D classica**: quella di Windows XP, disegnata da Windows stesso.

Colori uguali alle barre sulle icone dei dischi di RetroShell: blu (o oro
#OGD), **rosso quando lo spazio libero e sotto il 10%**. Anche i quadratini
della legenda (Spazio utilizzato / Spazio disponibile) usano gli stessi colori.

Entra solo in **explorer.exe** (le proprieta dei dischi sono sue): nessun
altro programma e nessun gioco viene toccato.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD RetroShell**: [github.com/OldGamerDarthyTv/OGD-RetroShell](https://github.com/OldGamerDarthyTv/OGD-RetroShell)

## Crediti
Punti di aggancio di shell32 (`DrawPie`, `_DrvPrshtDrawItem`) e torta 3D di
`wpdshext.dll` studiati dal mod *Disk Pie Chart* di aubymori (MIT).
Codice del grafico #OGD scritto da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- stile: anello
  $name: Stile del grafico
  $options:
  - anello: Anello #OGD con percentuale
  - torta: Torta piatta
  - classico: Torta 3D classica (Windows XP)
- colore: blu
  $name: Colore dello spazio usato
  $options:
  - blu: Blu (come le barre di Windows)
  - oro: Oro #OGD
- percentuale: true
  $name: Percentuale al centro dell'anello
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <cmath>
#include <cwchar>

enum class Style { Ring, Pie, Classic };

static struct {
    Style style = Style::Ring;
    bool gold = false;
    bool percent = true;
} g;

// Control ids of the drive property page (shell32), as in the Windows sources.
constexpr int kIdUsedColor = 0x3840 + 0x03;
constexpr int kIdFreeColor = 0x3840 + 0x04;
constexpr int kIdCacheColor = 697;

constexpr COLORREF kBlue = RGB(0x26, 0xA0, 0xDA);
constexpr COLORREF kGold = RGB(0xE8, 0xB8, 0x4A);
constexpr COLORREF kRed = RGB(0xDA, 0x26, 0x26);
constexpr COLORREF kFree = RGB(0xE6, 0xE6, 0xE6);
constexpr COLORREF kEdge = RGB(0x8C, 0x8C, 0x8C);

// The last value drawn: the legend squares follow it (red when almost full).
static DWORD g_lastPer1000 = 0;

static COLORREF UsedColor(DWORD per1000) {
    if (per1000 > 900) return kRed;   // less than 10% free, like the bars on the drive icons
    return g.gold ? kGold : kBlue;
}

static void LoadSettings() {
    PCWSTR s = Wh_GetStringSetting(L"stile");
    g.style = Style::Ring;
    if (s && wcscmp(s, L"torta") == 0) g.style = Style::Pie;
    else if (s && wcscmp(s, L"classico") == 0) g.style = Style::Classic;
    Wh_FreeStringSetting(s);
    PCWSTR c = Wh_GetStringSetting(L"colore");
    g.gold = c && wcscmp(c, L"oro") == 0;
    Wh_FreeStringSetting(c);
    g.percent = Wh_GetIntSetting(L"percentuale") != 0;
}

// ---- drawing: 4x supersampled, then reduced with HALFTONE (smooth edges with plain GDI) ----
static void Solid(HDC dc, COLORREF fill, COLORREF line) {
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, fill);
    SetDCPenColor(dc, line);
}

// Used slice: from 12 o'clock, clockwise. GDI's Pie goes counter-clockwise from the first radial.
static void UsedSlice(HDC dc, int l, int t, int r, int b, double frac) {
    if (frac <= 0.0005) return;
    if (frac >= 0.9995) { Ellipse(dc, l, t, r, b); return; }
    const double pi = 3.14159265358979323846;
    double cx = (l + r) / 2.0, cy = (t + b) / 2.0, R = (r - l) * 2.0;
    double a0 = pi / 2 - 2 * pi * frac, a1 = pi / 2;
    Pie(dc, l, t, r, b, (int)std::lround(cx + R * std::cos(a0)), (int)std::lround(cy - R * std::sin(a0)),
        (int)std::lround(cx + R * std::cos(a1)), (int)std::lround(cy - R * std::sin(a1)));
}

static void DrawOgdChart(HDC target, const RECT& rc, DWORD per1000, HFONT font) {
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w < 8 || h < 8) return;
    const int k = 4;
    COLORREF back = GetPixel(target, rc.left + 1, rc.top + 1);   // the page's own background
    if (back == CLR_INVALID) back = GetSysColor(COLOR_WINDOW);

    HDC mem = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, w * k, h * k);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    RECT all{0, 0, w * k, h * k};
    SetDCBrushColor(mem, back);
    FillRect(mem, &all, (HBRUSH)GetStockObject(DC_BRUSH));

    int d = (h < w ? h : w) * k - 2 * k;                 // circle diameter
    int l = (w * k - d) / 2, t = (h * k - d) / 2, r = l + d, b = t + d;
    double frac = per1000 / 1000.0;
    COLORREF used = UsedColor(per1000);

    Solid(mem, kFree, kFree);
    Ellipse(mem, l, t, r, b);
    Solid(mem, used, used);
    UsedSlice(mem, l, t, r, b, frac);
    if (g.style == Style::Ring) {
        int th = d * 22 / 100;                           // ring thickness
        Solid(mem, back, back);
        Ellipse(mem, l + th, t + th, r - th, b - th);
    }

    HDC out = CreateCompatibleDC(target);
    HBITMAP outBmp = CreateCompatibleBitmap(target, w, h);
    HGDIOBJ oldOut = SelectObject(out, outBmp);
    SetStretchBltMode(out, HALFTONE);
    SetBrushOrgEx(out, 0, 0, nullptr);
    StretchBlt(out, 0, 0, w, h, mem, 0, 0, w * k, h * k, SRCCOPY);

    if (g.style == Style::Ring && g.percent) {
        wchar_t text[16];
        swprintf(text, 16, L"%u%%", (unsigned)((per1000 + 5) / 10));
        HGDIOBJ oldFont = SelectObject(out, font ? font : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(out, TRANSPARENT);
        SetTextColor(out, per1000 > 900 ? kRed : GetSysColor(COLOR_WINDOWTEXT));
        RECT tr{0, 0, w, h};
        DrawTextW(out, text, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(out, oldFont);
    }
    BitBlt(target, rc.left, rc.top, w, h, out, 0, 0, SRCCOPY);

    SelectObject(out, oldOut);
    DeleteObject(outBmp);
    DeleteDC(out);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// ---- hooks ----

// Windows' 3D pie (wpdshext.dll), used for the classic style.
using DrawPie3D_t = void(__fastcall*)(HDC, LPCRECT, UINT, UINT, const unsigned long*);
static DrawPie3D_t g_drawPie3D;

// shell32 DrawPie: the chart of the General page.
using DrawPie_t = int(__fastcall*)(HDC, LPRECT, DWORD, DWORD);
static DrawPie_t DrawPie_Original;
static int __fastcall DrawPie_Hook(HDC hdc, LPRECT prc, DWORD per1000, DWORD perCache1000) {
    if (per1000 > 1000) per1000 = 1000;
    g_lastPer1000 = per1000;
    HWND wnd = WindowFromDC(hdc);
    HWND parent = wnd ? GetParent(wnd) : nullptr;
    if (!parent) return DrawPie_Original(hdc, prc, per1000, perCache1000);

    HDC pdc = GetDC(parent);
    if (!pdc) return DrawPie_Original(hdc, prc, per1000, perCache1000);
    RECT rc;
    GetWindowRect(wnd, &rc);
    MapWindowPoints(HWND_DESKTOP, parent, (LPPOINT)&rc, 2);
    int dpiX = GetDeviceCaps(pdc, LOGPIXELSX), dpiY = GetDeviceCaps(pdc, LOGPIXELSY);
    // The pie control is narrower than the space it owns on the page (same margins Windows XP used).
    rc.left -= MulDiv(39, dpiX, 96);
    rc.right += MulDiv(26, dpiX, 96);
    rc.bottom += MulDiv(5, dpiY, 96);

    if (g.style == Style::Classic && g_drawPie3D) {
        g_drawPie3D(pdc, &rc, per1000, (rc.bottom - rc.top) / 6, nullptr);
    } else {
        HFONT font = (HFONT)SendMessageW(parent, WM_GETFONT, 0, 0);
        DrawOgdChart(pdc, rc, per1000, font);
    }
    ReleaseDC(parent, pdc);
    // The used/free legend squares are redrawn with the matching colour.
    InvalidateRect(GetDlgItem(parent, kIdUsedColor), nullptr, TRUE);
    return 0;
}

// The legend squares (owner-drawn).
using DrvPrshtDrawItem_t = void(__fastcall*)(void*, LPDRAWITEMSTRUCT);
static DrvPrshtDrawItem_t DrvPrshtDrawItem_Original;
static void __fastcall DrvPrshtDrawItem_Hook(void* page, LPDRAWITEMSTRUCT di) {
    COLORREF c;
    switch (di->CtlID) {
        case kIdUsedColor: case kIdCacheColor: c = UsedColor(g_lastPer1000); break;
        case kIdFreeColor: c = kFree; break;
        default: DrvPrshtDrawItem_Original(page, di); return;
    }
    SetDCBrushColor(di->hDC, c);
    FillRect(di->hDC, &di->rcItem, (HBRUSH)GetStockObject(DC_BRUSH));
    SetDCBrushColor(di->hDC, kEdge);
    FrameRect(di->hDC, &di->rcItem, (HBRUSH)GetStockObject(DC_BRUSH));
}

BOOL Wh_ModInit() {
    LoadSettings();

    // Optional: without it the classic style falls back to the #OGD pie.
    if (HMODULE wpd = LoadLibraryExW(L"wpdshext.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        WindhawkUtils::SYMBOL_HOOK wpdHooks[] = {
            {{LR"(void __cdecl _DrawPie(struct HDC__ *,struct tagRECT const *,unsigned int,unsigned int,unsigned long const *))"},
             (void**)&g_drawPie3D, nullptr, true},
        };
        WindhawkUtils::HookSymbols(wpd, wpdHooks, ARRAYSIZE(wpdHooks));
    }

    HMODULE shell32 = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!shell32) return FALSE;
    WindhawkUtils::SYMBOL_HOOK shellHooks[] = {
        {{LR"(void __cdecl _DrvPrshtDrawItem(struct DRIVEPROPSHEETPAGE const *,struct tagDRAWITEMSTRUCT const *))"},
         (void**)&DrvPrshtDrawItem_Original, (void*)DrvPrshtDrawItem_Hook, false},
        {{L"DrawPie"}, (void**)&DrawPie_Original, (void*)DrawPie_Hook, false},
    };
    if (!WindhawkUtils::HookSymbols(shell32, shellHooks, ARRAYSIZE(shellHooks))) {
        Wh_Log(L"simboli di shell32 non trovati: questa versione di Windows non e supportata");
        return FALSE;
    }
    Wh_Log(L"pronto: stile %d, torta 3D %s", (int)g.style, g_drawPie3D ? L"disponibile" : L"non trovata");
    return TRUE;
}

void Wh_ModSettingsChanged() {
    LoadSettings();
}
