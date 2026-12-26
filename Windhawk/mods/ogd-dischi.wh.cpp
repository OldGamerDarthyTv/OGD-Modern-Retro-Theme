// ==WindhawkMod==
// @id              ogd-dischi
// @name            OGD Dischi
// @description     Grafico dello spazio nelle proprieta del disco in stile #OGD: quadrante a tacche verde, giallo e rosso
// @version         2.0.1.10-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Dischi

Parte del pacchetto mod #OGD di **OGD Modern Retro Theme**.

Nelle **Proprieta** di un disco (scheda Generale), il cerchio blu di Windows
diventa un grafico #OGD:
- **Quadrante #OGD** (predefinito): 24 tacche su tre quarti di cerchio, tacche
  oro ogni 25%, un punto oro dove finisce lo spazio usato e la percentuale al centro.
- **Anello #OGD**: anello piatto con la percentuale usata al centro.
- **Torta piatta**: torta piena, senza ombre.
- **Torta 3D classica**: quella di Windows XP, disegnata da Windows stesso.

Colori a **semaforo** (predefiniti), secondo lo spazio usato: **verde** sotto
il 30%, **blu** fino al 50%, **giallo** fino al 65%, **giallo scuro** fino all'80%, **arancio-rosso**
fino al 90%, **rosso quando lo spazio libero e sotto il 10%**. In alternativa blu o oro #OGD, sempre rossi sotto il 10% libero. Anche i quadratini
della legenda (Spazio utilizzato / Spazio disponibile) usano gli stessi colori.

Entra solo in **explorer.exe** (le proprieta dei dischi sono sue): nessun
altro programma e nessun gioco viene toccato.

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)

## Crediti
Punti di aggancio di shell32 (`DrawPie`, `_DrvPrshtDrawItem`) e torta 3D di
`wpdshext.dll` studiati dal mod *Disk Pie Chart* di aubymori (MIT).
Codice del grafico #OGD scritto da #OGD Productions, GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- stile: quadrante
  $name: Stile del grafico
  $options:
  - quadrante: Quadrante #OGD a tacche
  - anello: Anello #OGD con percentuale
  - torta: Torta piatta
  - classico: Torta 3D classica (Windows XP)
- colore: semaforo
  $name: Colore dello spazio usato
  $options:
  - semaforo: "Semaforo: verde, blu, giallo, giallo scuro, arancio, rosso"
  - blu: Blu (come le barre di Windows)
  - oro: Oro #OGD
- percentuale: true
  $name: Percentuale al centro (anello e quadrante)
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <cmath>
#include <cwchar>

enum class Style { Gauge, Ring, Pie, Classic };

static struct {
    Style style = Style::Gauge;
    bool gold = false;
    bool traffic = true;
    bool percent = true;
} g;

// Control ids of the drive property page (shell32), as in the Windows sources.
constexpr int kIdUsedColor = 0x3840 + 0x03;
constexpr int kIdFreeColor = 0x3840 + 0x04;
constexpr int kIdCacheColor = 697;

constexpr COLORREF kBlue = RGB(0x26, 0xA0, 0xDA);
constexpr COLORREF kGold = RGB(0xE8, 0xB8, 0x4A);
constexpr COLORREF kRed = RGB(0xDA, 0x26, 0x26);
constexpr COLORREF kGreen = RGB(0x3B, 0xAA, 0x4A);
constexpr COLORREF kYellow = RGB(0xF0, 0xC4, 0x1B);
constexpr COLORREF kDarkYellow = RGB(0xD9, 0x96, 0x00);
constexpr COLORREF kOrangeRed = RGB(0xE8, 0x5A, 0x24);
constexpr COLORREF kFree = RGB(0xE6, 0xE6, 0xE6);
constexpr COLORREF kEdge = RGB(0x8C, 0x8C, 0x8C);

// The last value drawn in each properties page (+ 1, 0 = none yet): its legend squares follow it. 2.0.1.3: one per page,
// or two drives open together would take each other's colour.
static constexpr wchar_t kPer1000Prop[] = L"OGD.Dischi.Usato";
static DWORD LastPer1000(HWND page) {
    DWORD v = (DWORD)(UINT_PTR)GetPropW(page, kPer1000Prop);
    return v ? v - 1 : 0;
}

static COLORREF UsedColor(DWORD per1000) {
    if (per1000 > 900) return kRed;   // less than 10% free, like the bars on the drive icons
    if (g.traffic) {   // used: under 30% green, 30-50% blue, 50-65% yellow, 65-80% dark yellow, 80-90% orange red, over 90% red
        if (per1000 < 300) return kGreen;
        if (per1000 < 500) return kBlue;
        if (per1000 < 650) return kYellow;
        if (per1000 < 800) return kDarkYellow;
        return kOrangeRed;
    }
    return g.gold ? kGold : kBlue;
}

static void LoadSettings() {
    PCWSTR s = Wh_GetStringSetting(L"stile");
    g.style = Style::Gauge;
    if (s && wcscmp(s, L"anello") == 0) g.style = Style::Ring;
    else if (s && wcscmp(s, L"torta") == 0) g.style = Style::Pie;
    else if (s && wcscmp(s, L"classico") == 0) g.style = Style::Classic;
    Wh_FreeStringSetting(s);
    PCWSTR c = Wh_GetStringSetting(L"colore");
    g.gold = c && wcscmp(c, L"oro") == 0;
    g.traffic = !c || !*c || wcscmp(c, L"semaforo") == 0;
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

// ---- Quadrante #OGD: 270 degrees made of 24 segments, gold reference ticks inside, gold dot where the used space ends ----
// Angles in degrees on screen (y down): 0 = 3 o'clock, growing clockwise; the dial starts at 135 (bottom left).
constexpr int kSegments = 24;
constexpr double kStart = 135.0, kSpan = 270.0;

static POINT OnCircle(double cx, double cy, double R, double deg) {
    double a = deg * 3.14159265358979323846 / 180.0;
    return POINT{(LONG)std::lround(cx + R * std::cos(a)), (LONG)std::lround(cy + R * std::sin(a))};
}

static HPEN GeoPen(int width, COLORREF c, DWORD cap) {
    LOGBRUSH lb{BS_SOLID, c, 0};
    return ExtCreatePen(PS_GEOMETRIC | PS_SOLID | cap | PS_JOIN_ROUND, width < 1 ? 1 : width, &lb, 0, nullptr);
}

static void DrawGauge(HDC dc, double cx, double cy, int d, int k, double frac, COLORREF used, COLORREF back) {
    int th = d * 11 / 100;                                // segment thickness
    int dr = th * 62 / 100;                               // radius of the end dot
    double R = d / 2.0 - dr - 2 * k;                      // centre line of the segments: the dot stays inside
    double step = kSpan / kSegments, gap = 3.0;           // degrees
    int lit = (int)std::lround(frac * kSegments);
    if (frac > 0.0005 && lit == 0) lit = 1;
    SetArcDirection(dc, AD_CLOCKWISE);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    HPEN on = GeoPen(th, used, PS_ENDCAP_FLAT), off = GeoPen(th, kFree, PS_ENDCAP_FLAT);
    HGDIOBJ old = SelectObject(dc, off);
    for (int i = 0; i < kSegments; i++) {
        double a0 = kStart + i * step + gap / 2, a1 = kStart + (i + 1) * step - gap / 2;
        SelectObject(dc, i < lit ? on : off);
        POINT p0 = OnCircle(cx, cy, R, a0), p1 = OnCircle(cx, cy, R, a1);
        Arc(dc, (int)std::lround(cx - R), (int)std::lround(cy - R), (int)std::lround(cx + R), (int)std::lround(cy + R),
            p0.x, p0.y, p1.x, p1.y);
    }
    // Gold ticks every 25%, just inside the dial.
    HPEN tick = GeoPen(th / 5 > 2 * k ? th / 5 : 2 * k, kGold, PS_ENDCAP_ROUND);
    SelectObject(dc, tick);
    double r0 = R - th * 1.05, r1 = R - th * 0.75;
    for (int i = 0; i <= 4; i++) {
        double a = kStart + i * kSpan / 4;
        POINT p0 = OnCircle(cx, cy, r0, a), p1 = OnCircle(cx, cy, r1, a);
        MoveToEx(dc, p0.x, p0.y, nullptr);
        LineTo(dc, p1.x, p1.y);
    }
    // Dot at the end of the used part: white with a gold edge, visible on green, yellow and red alike.
    (void)back;
    HPEN ring = GeoPen(th / 4 > k ? th / 4 : k, kGold, PS_ENDCAP_ROUND);
    SelectObject(dc, ring);
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, RGB(0xFF, 0xFF, 0xFF));
    POINT c = OnCircle(cx, cy, R, kStart + lit * step);
    Ellipse(dc, c.x - dr, c.y - dr, c.x + dr, c.y + dr);
    SelectObject(dc, old);
    DeleteObject(on); DeleteObject(off); DeleteObject(tick); DeleteObject(ring);
}

// Text drawn after the reduction, at screen size: ClearType stays sharp.
static void GaugeText(HDC dc, int w, int h, int dOut, DWORD per1000, HFONT font, bool gauge) {
    LOGFONTW lf{};
    if (!GetObjectW(font ? font : GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf)) return;
    lf.lfQuality = CLEARTYPE_QUALITY;
    LOGFONTW big = lf;
    big.lfHeight = -(dOut * (gauge ? 24 : 18) / 100);
    big.lfWeight = FW_SEMIBOLD;
    big.lfWidth = 0;
    HFONT fBig = CreateFontIndirectW(&big);
    wchar_t text[16];
    swprintf(text, 16, L"%u%%", (unsigned)((per1000 + 5) / 10));
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ old = SelectObject(dc, fBig);
    SetTextColor(dc, per1000 > 900 ? kRed : GetSysColor(COLOR_WINDOWTEXT));
    RECT tr{0, 0, w, h};
    if (gauge) tr.top -= dOut * 4 / 100, tr.bottom -= dOut * 4 / 100;
    DrawTextW(dc, text, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (gauge) {
        LOGFONTW small = lf;
        small.lfHeight = -(dOut * 9 / 100 > 10 ? dOut * 9 / 100 : 10);
        small.lfWidth = 0;
        HFONT fSmall = CreateFontIndirectW(&small);
        SelectObject(dc, fSmall);
        SetTextColor(dc, GetSysColor(COLOR_GRAYTEXT));
        RECT ur{0, h / 2 + dOut * 12 / 100, w, h / 2 + dOut * 26 / 100};
        DrawTextW(dc, L"usato", -1, &ur, DT_CENTER | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, old);
        DeleteObject(fSmall);
    }
    SelectObject(dc, old);
    DeleteObject(fBig);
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

    if (g.style == Style::Gauge) {
        DrawGauge(mem, (l + r) / 2.0, (t + b) / 2.0, d, k, frac, used, back);
    } else {
        Solid(mem, kFree, kFree);
        Ellipse(mem, l, t, r, b);
        Solid(mem, used, used);
        UsedSlice(mem, l, t, r, b, frac);
    }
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

    if ((g.style == Style::Ring || g.style == Style::Gauge) && g.percent)
        GaugeText(out, w, h, d / k, per1000, font, g.style == Style::Gauge);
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
    HWND wnd = WindowFromDC(hdc);
    HWND parent = wnd ? GetParent(wnd) : nullptr;
    if (!parent) return DrawPie_Original(hdc, prc, per1000, perCache1000);
    SetPropW(parent, kPer1000Prop, (HANDLE)(UINT_PTR)(per1000 + 1));   // a number, nothing to free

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
        case kIdUsedColor: case kIdCacheColor: c = UsedColor(LastPer1000(GetParent(di->hwndItem))); break;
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
        WindhawkUtils::SYMBOL_HOOK wpdshextDllHooks[] = {
            {{LR"(void __cdecl _DrawPie(struct HDC__ *,struct tagRECT const *,unsigned int,unsigned int,unsigned long const *))"},
             (void**)&g_drawPie3D, nullptr, true},
        };
        WindhawkUtils::HookSymbols(wpd, wpdshextDllHooks, ARRAYSIZE(wpdshextDllHooks));
    }

    HMODULE shell32 = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!shell32) return FALSE;
    WindhawkUtils::SYMBOL_HOOK shell32DllHooks[] = {
        {{LR"(void __cdecl _DrvPrshtDrawItem(struct DRIVEPROPSHEETPAGE const *,struct tagDRAWITEMSTRUCT const *))"},
         (void**)&DrvPrshtDrawItem_Original, (void*)DrvPrshtDrawItem_Hook, false},
        {{L"DrawPie"}, (void**)&DrawPie_Original, (void*)DrawPie_Hook, false},
    };
    if (!WindhawkUtils::HookSymbols(shell32, shell32DllHooks, ARRAYSIZE(shell32DllHooks))) {
        Wh_Log(L"simboli di shell32 non trovati: questa versione di Windows non e supportata");
        return FALSE;
    }
    Wh_Log(L"pronto: stile %d, torta 3D %s", (int)g.style, g_drawPie3D ? L"disponibile" : L"non trovata");
    return TRUE;
}

void Wh_ModSettingsChanged() {
    LoadSettings();
}
