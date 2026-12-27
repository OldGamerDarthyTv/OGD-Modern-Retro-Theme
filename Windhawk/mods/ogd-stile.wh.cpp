// ==WindhawkMod==
// @id              ogd-stile
// @name            OGD Stile
// @description     Motore di stile #OGD: ridisegna la barra di Windows 11 in stile Windows 10, senza altri mod
// @version         2.0.1.10-dev
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -lshell32 -ladvapi32 -lcomctl32
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Stile

Parte del pacchetto mod #OGD di **OGD Modern Retro Theme**.

Il motore di stile #OGD: cambia l'aspetto della barra delle applicazioni di
Windows 11 (colori, bordi, angoli) per avvicinarla a Windows 10, **senza altri
mod**. Gli stili sono scritti da #OGD Productions dentro il mod.

Prima tappa: la barra. Poi verranno lo Start, Impostazioni ed Esplora file.

Come funziona: usa l'interfaccia di diagnostica XAML di Windows (la stessa
degli strumenti per sviluppatori), vede gli elementi della barra man mano che
compaiono e ne cambia le proprieta. Quando il mod si spegne, rimette ogni
proprieta com'era.

Non usarlo insieme a **Windows 11 Taskbar Styler**: cambierebbero le stesse
cose. OGD Modern Retro Theme lo spegne da solo quando applichi il tema.

Entra solo in **explorer.exe**.

## Funziona al meglio con OGD Modern Retro Theme installato
Questo mod e una parte del tema #OGD: da solo cambia barra, orologio, dischi e
volume, ma il tema completo (icone #OGD, sfondi #OGD, tema piatto, Start ed
Esplora file in stile Windows 10) si ha solo con **tutta l'app OGD Modern Retro Theme
installata**, cioe con il suo **setup**. Il setup si scarica dalla pagina
*Releases* del progetto su GitHub:
[github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/releases](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme/releases)

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD Modern Retro Theme**: [github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme](https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme)

## Crediti
Scritto da #OGD Productions, GPL-3.0-or-later.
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
- variante: scuro
  $name: Colori della barra (solo tema Windows 10)
  $options:
  - scuro: Scuro
  - chiaro: Chiaro
  - ogd: Nero e oro OGD
- startOgd: true
  $name: Il pulsante Start apre OGD Start
  $description: >-
    Con il clic sinistro sul pulsante Start si apre direttamente OGD Start, senza
    passare dallo Start di Windows. Il clic destro (menu Win+X) resta di Windows.
    Vale anche per la barra di ExplorerPatcher. Se OGD Start non e in esecuzione,
    il pulsante funziona come sempre. Con
    l'interruttore in fondo a OGD Start si sceglie quale Start aprire; Maiusc+clic
    apre l'altro, una volta.
- albero: false
  $name: Salva la struttura della barra (diagnosi)
  $description: >-
    Scrive in %LOCALAPPDATA%\OGD\RetroShell\Stile l'elenco degli elementi che
    il motore vede. Serve solo per le prove.
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>

#include <windows.h>
#include <commctrl.h>
#include <ocidl.h>
#include <shlobj.h>
#include <xamlom.h>

#undef GetCurrentTime   // winbase.h macro that breaks the XAML headers

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Markup.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>

#include <psapi.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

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

// ---------------- stili #OGD ----------------
// target: a chain of "Type#Name" joined by " > " (each one the direct parent of the next). A short type
// ("Grid") matches the full one ("Windows.UI.Xaml.Controls.Grid"). styles: "Property=Value; ...".
// $fondo and $bordo are the colours of the chosen variant (Windows 10). A brush is one colour or a vertical
// gradient: "grad #RRGGBB@0 #RRGGBB@0.5 #RRGGBB@1".

struct StyleRule {
    const wchar_t* target;
    const wchar_t* styles;
};

#define OGD_BAR L"Taskbar.TaskbarFrame > Grid#RootGrid > Taskbar.TaskbarBackground > Grid > Rectangle#BackgroundFill"
#define OGD_START L"ExperienceToggleButton#LaunchListButton > TaskListButtonPanel#ExperienceToggleButtonRootPanel > Border#BackgroundElement"

// Windows 10: flat and square. The highlight of the buttons fills the button, the line under open apps is thin and
// as wide as the button (names read from the tree of build 26300 with the "albero" option).
static const StyleRule kRulesWin10[] = {
    {OGD_BAR, L"Fill=$fondo"},
    {L"Rectangle#BackgroundStroke", L"Fill=$bordo"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=0; Margin=0"},
    {L"Border#BackgroundBorder", L"CornerRadius=0"},
    {L"Rectangle#RunningIndicator", L"RadiusX=0; RadiusY=0; Height=2; MinWidth=38; VerticalAlignment=Bottom"},
};

// Windows 8: one full colour, square, white line.
static const StyleRule kRulesWin8[] = {
    {OGD_BAR, L"Fill=#2B867D"},
    {L"Rectangle#BackgroundStroke", L"Fill=#2B867D"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=0; Margin=0"},
    {L"Border#BackgroundBorder", L"CornerRadius=0"},
    {OGD_START, L"CornerRadius=0; Margin=0; Background=#0A4A45"},
    {L"Rectangle#RunningIndicator", L"RadiusX=0; RadiusY=0; Height=3; MinWidth=38; VerticalAlignment=Bottom; Fill=#E8FFFC"},
    {L"TextBlock#TimeInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#DateInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#InnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#LabelControl", L"Foreground=#FFFFFF"},
};

// Windows 7: a glass look drawn with a gradient (light on top, dark in the middle), round Start button.
static const StyleRule kRulesWin7[] = {
    {OGD_BAR, L"Fill=grad #5B89B0@0 #2F5F86@0.45 #1F4666@0.5 #173650@1"},
    {L"Rectangle#BackgroundStroke", L"Fill=#8FB6D6"},
    {L"MenuFlyoutPresenter", L"CornerRadius=4"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=3"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=3; Margin=1,2"},
    {L"Border#BackgroundBorder", L"CornerRadius=3"},
    {OGD_START, L"CornerRadius=20; Width=40; Height=40; HorizontalAlignment=Center; VerticalAlignment=Center; "
                L"BorderThickness=1; BorderBrush=#B9D6EE; Background=grad #7FB2DC@0 #2C6EA6@0.5 #14507F@0.52 #3C8CC8@1"},
    {L"Rectangle#RunningIndicator", L"RadiusX=1; RadiusY=1; Height=3; MinWidth=34; VerticalAlignment=Bottom; Fill=#BFE4FF"},
    {L"TextBlock#TimeInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#DateInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#InnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#LabelControl", L"Foreground=#FFFFFF"},
};

// Windows XP: blue bar, green Start button rounded on the right, light blue clock area.
static const StyleRule kRulesWinXp[] = {
    {OGD_BAR, L"Fill=grad #4A86F0@0 #2F66DA@0.12 #2A5FD4@0.85 #1F50C8@1"},
    {L"Rectangle#BackgroundStroke", L"Fill=#7FAAF7"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=3; Margin=1,4"},
    {L"Border#BackgroundBorder", L"CornerRadius=3"},
    {OGD_START, L"CornerRadius=0,14,14,0; Margin=0; Background=grad #6CC26C@0 #3C9A3C@0.2 #3C9A3C@0.8 #2A7A2A@1"},
    {L"#SystemTrayFrameGrid", L"Background=grad #4FB4F2@0 #1A8FE0@0.15 #1A8FE0@0.85 #1278C4@1"},
    {L"Rectangle#RunningIndicator", L"RadiusX=1; RadiusY=1; Height=3; MinWidth=34; VerticalAlignment=Bottom; Fill=#CFE0F7"},
    {L"TextBlock#TimeInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#DateInnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#InnerTextBlock", L"Foreground=#FFFFFF"},
    {L"TextBlock#LabelControl", L"Foreground=#FFFFFF"},
};

struct RuleTable {
    const StyleRule* rules;
    size_t count;
};

// In the order of Theme.
static const RuleTable kThemeRules[] = {
    {kRulesWin10, std::size(kRulesWin10)},
    {kRulesWin8, std::size(kRulesWin8)},
    {kRulesWin7, std::size(kRulesWin7)},
    {kRulesWinXp, std::size(kRulesWinXp)},
};

// New elements, added next to the target (in the same panel). $logo is the colour of the variant.
struct InsertRule {
    const wchar_t* target;
    const wchar_t* name;     // x:Name of the new element: it is never added twice
    const wchar_t* markup;
};

// 2.0.1.6: the Start button keeps the logo Windows draws; the #OGD logo moved to "Proprietà del computer" in OGD Start.
static const std::vector<InsertRule> kInserts = {};

struct Variant {
    const wchar_t* id;
    const wchar_t* fondo;
    const wchar_t* bordo;
    const wchar_t* logo;
};

static const Variant kVariants[] = {
    {L"scuro", L"#121218", L"#2A2A36", L"#FFFFFF"},
    {L"chiaro", L"#EBE6DA", L"#D9D2C2", L"#1A1A1A"},
    {L"ogd", L"#0B0B0F", L"#E8B84A", L"#E8B84A"},
};

// ---------------- rules, parsed ----------------

namespace wf = winrt::Windows::Foundation;
namespace wux = winrt::Windows::UI::Xaml;

struct Segment {
    std::wstring type, name;
};

struct Setter {
    std::wstring prop, value;
};

struct Rule {
    std::vector<Segment> chain;
    std::vector<Setter> setters;
};


struct Insert {
    std::vector<Segment> chain;
    std::wstring name, markup;
};

// The parsed rules of the theme in use. Replaced as a whole when the theme changes: whoever is using the old set keeps
// it alive until done.
struct RuleSet {
    std::vector<Rule> rules;
    std::vector<Insert> inserts;
};

static std::shared_ptr<const RuleSet> g_set;            // under g_treeLock
static std::vector<std::vector<Segment>> g_allChains;   // targets of every theme: the elements worth remembering
static bool g_dumpTree;
static bool g_startOgd;

static std::wstring Trim(std::wstring s) {
    size_t a = s.find_first_not_of(L" \t"), b = s.find_last_not_of(L" \t");
    return a == std::wstring::npos ? std::wstring() : s.substr(a, b - a + 1);
}

static std::vector<std::wstring> Split(const std::wstring& s, const std::wstring& sep) {
    std::vector<std::wstring> out;
    size_t pos = 0;
    for (;;) {
        size_t next = s.find(sep, pos);
        out.push_back(Trim(s.substr(pos, next == std::wstring::npos ? std::wstring::npos : next - pos)));
        if (next == std::wstring::npos) break;
        pos = next + sep.size();
    }
    return out;
}

static std::wstring Expand(std::wstring v, const Variant& var) {
    struct { const wchar_t* key; const wchar_t* val; } tokens[] = {{L"$fondo", var.fondo}, {L"$bordo", var.bordo}, {L"$logo", var.logo}};
    for (auto& t : tokens)
        for (size_t p; (p = v.find(t.key)) != std::wstring::npos;) v.replace(p, wcslen(t.key), t.val);
    return v;
}

static std::vector<Segment> ParseChain(const wchar_t* target) {
    std::vector<Segment> chain;
    for (auto& seg : Split(target, L">")) {
        size_t hash = seg.find(L'#');
        chain.push_back(hash == std::wstring::npos ? Segment{seg, L""}
                                                   : Segment{seg.substr(0, hash), seg.substr(hash + 1)});
    }
    return chain;
}

static std::shared_ptr<const RuleSet> BuildRules(Theme theme) {
    PCWSTR id = Wh_GetStringSetting(L"variante");
    const Variant* var = &kVariants[0];
    for (auto& v : kVariants)
        if (id && wcscmp(id, v.id) == 0) var = &v;
    Wh_FreeStringSetting(id);

    auto set = std::make_shared<RuleSet>();
    for (auto& ins : kInserts) set->inserts.push_back({ParseChain(ins.target), ins.name, Expand(ins.markup, *var)});
    const RuleTable& table = kThemeRules[theme];
    for (size_t i = 0; i < table.count; i++) {
        Rule rule;
        rule.chain = ParseChain(table.rules[i].target);
        for (auto& st : Split(table.rules[i].styles, L";")) {
            size_t eq = st.find(L'=');
            if (eq != std::wstring::npos)
                rule.setters.push_back({Trim(st.substr(0, eq)), Expand(Trim(st.substr(eq + 1)), *var)});
        }
        set->rules.push_back(std::move(rule));
    }
    return set;
}

static void LoadSettings() {
    g_dumpTree = Wh_GetIntSetting(L"albero") != 0;
    g_startOgd = Wh_GetIntSetting(L"startOgd") != 0;
    g_theme = ReadTheme();
    g_set = BuildRules(g_theme);
    g_allChains.clear();
    for (auto& table : kThemeRules)
        for (size_t i = 0; i < table.count; i++) g_allChains.push_back(ParseChain(table.rules[i].target));
}

// ---------------- the tree the engine has seen ----------------

struct Node {
    InstanceHandle parent;
    std::wstring type, name;
};

static std::mutex g_treeLock;
static std::unordered_map<InstanceHandle, Node> g_tree;

static bool TypeMatches(const std::wstring& want, const std::wstring& full) {
    if (want.empty() || want == full) return true;
    return full.size() > want.size() && full[full.size() - want.size() - 1] == L'.' &&
           full.compare(full.size() - want.size(), want.size(), want) == 0;
}

static bool SegmentMatches(const Segment& s, const Node& n) {
    return TypeMatches(s.type, n.type) && (s.name.empty() || s.name == n.name);
}

// Called with g_treeLock held: the last segment is the element, each earlier one its direct parent.
static bool ChainMatches(const std::vector<Segment>& chain, InstanceHandle handle) {
    InstanceHandle h = handle;
    for (size_t i = chain.size(); i-- > 0;) {
        auto it = g_tree.find(h);
        if (it == g_tree.end() || !SegmentMatches(chain[i], it->second)) return false;
        h = it->second.parent;
    }
    return true;
}

static bool RuleMatches(const Rule& r, InstanceHandle handle) { return ChainMatches(r.chain, handle); }

// ---------------- properties ----------------

enum class Kind { Brush, Corner, Thickness, Number, Visibility, HAlign, VAlign };

static wux::DependencyProperty FindProperty(const wux::DependencyObject& o, const std::wstring& p, Kind& k) {
    using namespace wux::Controls;
    namespace sh = wux::Shapes;
    if (p == L"Fill" || p == L"Stroke") {
        k = Kind::Brush;
        if (o.try_as<sh::Shape>()) return p == L"Fill" ? sh::Shape::FillProperty() : sh::Shape::StrokeProperty();
        return nullptr;
    }
    if (p == L"Background" || p == L"BorderBrush" || p == L"Foreground") {
        k = Kind::Brush;
        bool bg = p == L"Background", bb = p == L"BorderBrush";
        if (o.try_as<Control>())
            return bg ? Control::BackgroundProperty() : bb ? Control::BorderBrushProperty() : Control::ForegroundProperty();
        if (o.try_as<ContentPresenter>())
            return bg ? ContentPresenter::BackgroundProperty()
                      : bb ? ContentPresenter::BorderBrushProperty() : ContentPresenter::ForegroundProperty();
        if (!bg && !bb && o.try_as<TextBlock>()) return TextBlock::ForegroundProperty();
        if (o.try_as<Border>()) return bg ? Border::BackgroundProperty() : bb ? Border::BorderBrushProperty() : nullptr;
        if (o.try_as<Grid>()) return bg ? Panel::BackgroundProperty() : bb ? Grid::BorderBrushProperty() : nullptr;
        if (bg && o.try_as<Panel>()) return Panel::BackgroundProperty();
        return nullptr;
    }
    if (p == L"CornerRadius" || p == L"BorderThickness" || p == L"Padding") {
        bool cr = p == L"CornerRadius", bt = p == L"BorderThickness";
        k = cr ? Kind::Corner : Kind::Thickness;
        if (o.try_as<Control>())
            return cr ? Control::CornerRadiusProperty() : bt ? Control::BorderThicknessProperty() : Control::PaddingProperty();
        if (o.try_as<ContentPresenter>())
            return cr ? ContentPresenter::CornerRadiusProperty()
                      : bt ? ContentPresenter::BorderThicknessProperty() : ContentPresenter::PaddingProperty();
        if (o.try_as<Border>())
            return cr ? Border::CornerRadiusProperty() : bt ? Border::BorderThicknessProperty() : Border::PaddingProperty();
        if (o.try_as<Grid>())
            return cr ? Grid::CornerRadiusProperty() : bt ? Grid::BorderThicknessProperty() : Grid::PaddingProperty();
        if (!cr && !bt && o.try_as<TextBlock>()) return TextBlock::PaddingProperty();
        return nullptr;
    }
    if (p == L"Margin") { k = Kind::Thickness; return wux::FrameworkElement::MarginProperty(); }
    if (p == L"Width") { k = Kind::Number; return wux::FrameworkElement::WidthProperty(); }
    if (p == L"Height") { k = Kind::Number; return wux::FrameworkElement::HeightProperty(); }
    if (p == L"MinWidth") { k = Kind::Number; return wux::FrameworkElement::MinWidthProperty(); }
    if (p == L"MinHeight") { k = Kind::Number; return wux::FrameworkElement::MinHeightProperty(); }
    if (p == L"MaxWidth") { k = Kind::Number; return wux::FrameworkElement::MaxWidthProperty(); }
    if (p == L"Opacity") { k = Kind::Number; return wux::UIElement::OpacityProperty(); }
    if (p == L"Visibility") { k = Kind::Visibility; return wux::UIElement::VisibilityProperty(); }
    if (p == L"HorizontalAlignment") { k = Kind::HAlign; return wux::FrameworkElement::HorizontalAlignmentProperty(); }
    if (p == L"VerticalAlignment") { k = Kind::VAlign; return wux::FrameworkElement::VerticalAlignmentProperty(); }
    if (p == L"RadiusX" || p == L"RadiusY") {
        k = Kind::Number;
        if (o.try_as<sh::Rectangle>()) return p == L"RadiusX" ? sh::Rectangle::RadiusXProperty() : sh::Rectangle::RadiusYProperty();
        return nullptr;
    }
    if (p == L"FontSize") {
        k = Kind::Number;
        if (o.try_as<Control>()) return Control::FontSizeProperty();
        if (o.try_as<TextBlock>()) return TextBlock::FontSizeProperty();
        return nullptr;
    }
    return nullptr;
}

static std::vector<double> Numbers(const std::wstring& v) {
    std::vector<double> out;
    for (auto& part : Split(v, L",")) out.push_back(_wtof(part.c_str()));
    return out;
}

// #RRGGBB or #AARRGGBB.
static bool ParseColor(const std::wstring& v, winrt::Windows::UI::Color& c) {
    if ((v.size() != 7 && v.size() != 9) || v[0] != L'#') return false;
    unsigned long x = wcstoul(v.c_str() + 1, nullptr, 16);
    c.A = v.size() == 9 ? (uint8_t)(x >> 24) : 255;
    c.R = (uint8_t)(x >> 16);
    c.G = (uint8_t)(x >> 8);
    c.B = (uint8_t)x;
    return true;
}

static wf::IInspectable MakeValue(Kind k, const std::wstring& v) {
    switch (k) {
        case Kind::Brush: {
            winrt::Windows::UI::Color c{0, 0, 0, 0};
            if (v.rfind(L"grad ", 0) == 0) {
                wux::Media::LinearGradientBrush brush;
                brush.StartPoint({0, 0});
                brush.EndPoint({0, 1});
                for (auto& part : Split(v.substr(5), L" ")) {
                    size_t at = part.find(L'@');
                    if (at == std::wstring::npos || !ParseColor(part.substr(0, at), c)) return nullptr;
                    wux::Media::GradientStop stop;
                    stop.Color(c);
                    stop.Offset(_wtof(part.c_str() + at + 1));
                    brush.GradientStops().Append(stop);
                }
                return brush;
            }
            if (v != L"Transparent" && !ParseColor(v, c)) return nullptr;
            return wux::Media::SolidColorBrush(c);
        }
        case Kind::Corner: {
            auto n = Numbers(v);
            if (n.size() == 1) return winrt::box_value(wux::CornerRadius{n[0], n[0], n[0], n[0]});
            if (n.size() == 4) return winrt::box_value(wux::CornerRadius{n[0], n[1], n[2], n[3]});
            return nullptr;
        }
        case Kind::Thickness: {
            auto n = Numbers(v);
            if (n.size() == 1) return winrt::box_value(wux::Thickness{n[0], n[0], n[0], n[0]});
            if (n.size() == 2) return winrt::box_value(wux::Thickness{n[0], n[1], n[0], n[1]});
            if (n.size() == 4) return winrt::box_value(wux::Thickness{n[0], n[1], n[2], n[3]});
            return nullptr;
        }
        case Kind::Number: return winrt::box_value(_wtof(v.c_str()));
        case Kind::Visibility:
            return winrt::box_value(v == L"Collapsed" ? wux::Visibility::Collapsed : wux::Visibility::Visible);
        case Kind::HAlign:
            return winrt::box_value(v == L"Left" ? wux::HorizontalAlignment::Left
                                    : v == L"Right" ? wux::HorizontalAlignment::Right
                                    : v == L"Center" ? wux::HorizontalAlignment::Center
                                                     : wux::HorizontalAlignment::Stretch);
        case Kind::VAlign:
            return winrt::box_value(v == L"Top" ? wux::VerticalAlignment::Top
                                    : v == L"Bottom" ? wux::VerticalAlignment::Bottom
                                    : v == L"Center" ? wux::VerticalAlignment::Center
                                                     : wux::VerticalAlignment::Stretch);
    }
    return nullptr;
}

// Every value we set, with the one it replaced: Uninit puts them back.
struct Applied {
    winrt::weak_ref<wux::DependencyObject> element;
    wux::DependencyProperty property{nullptr};
    wf::IInspectable previous;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::mutex g_appliedLock;
// False once the mod is stopping: a job that a busy taskbar runs late must not style anything, nor call Windhawk.
static std::atomic<bool> g_live{false};
static int g_appliedCount;
static std::vector<Applied> g_applied;

// Menus, tooltips and closed taskbar buttons are gone for good: their values are dropped, or the list grows for as long as
// explorer.exe runs. The dropped ones are destroyed after the lock is released. Called when the list has doubled.
static size_t g_appliedSweep = 512;   // under g_appliedLock
static void SweepApplied() {
    std::vector<Applied> gone;
    std::vector<wux::DependencyObject> held;   // if ours is the last reference, the element must not die inside the lock
    std::lock_guard<std::mutex> lock(g_appliedLock);
    if (g_applied.size() < g_appliedSweep) return;
    auto alive = std::stable_partition(g_applied.begin(), g_applied.end(), [&held](const Applied& a) {
        try {
            if (!a.dispatcher || !a.dispatcher.HasThreadAccess()) return true;   // of another thread: its own turn
            auto o = a.element.get();
            if (!o) return false;
            held.push_back(std::move(o));
        } catch (...) {
        }
        return true;
    });
    gone.assign(std::make_move_iterator(alive), std::make_move_iterator(g_applied.end()));
    g_applied.erase(alive, g_applied.end());
    g_appliedSweep = std::max<size_t>(512, g_applied.size() * 2);
}

static void ApplySetters(const wux::DependencyObject& o, const Rule& r) {
    SweepApplied();
    for (auto& s : r.setters) {
        Kind k;
        wux::DependencyProperty dp{nullptr};
        try {
            dp = FindProperty(o, s.prop, k);
        } catch (...) {
        }
        if (!dp) {
            Wh_Log(L"proprieta %s non supportata qui", s.prop.c_str());
            continue;
        }
        try {
            auto value = MakeValue(k, s.value);
            if (!value) { Wh_Log(L"valore non valido: %s=%s", s.prop.c_str(), s.value.c_str()); continue; }
            Applied a;
            a.element = winrt::make_weak(o);
            a.property = dp;
            a.previous = o.ReadLocalValue(dp);
            a.dispatcher = o.Dispatcher();
            o.SetValue(dp, value);
            std::lock_guard<std::mutex> lock(g_appliedLock);
            g_applied.push_back(std::move(a));
            g_appliedCount++;
        } catch (winrt::hresult_error const& e) {
            Wh_Log(L"%s non impostata: %08X", s.prop.c_str(), (unsigned)e.code());
        } catch (...) {
        }
    }
}

// Elements we added: Uninit takes them out again.
struct Added {
    winrt::weak_ref<wux::Controls::Panel> panel;
    wux::UIElement element{nullptr};
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::vector<Added> g_added;   // under g_appliedLock

static void InsertNextTo(const wux::DependencyObject& target, const Insert& ins) {
    try {
        auto panel = wux::Media::VisualTreeHelper::GetParent(target).try_as<wux::Controls::Panel>();
        if (!panel) { Wh_Log(L"%s: il genitore non e un pannello", ins.name.c_str()); return; }
        for (auto const& child : panel.Children()) {
            auto fe = child.try_as<wux::FrameworkElement>();
            if (fe && fe.Name() == ins.name) return;   // already there
        }
        auto element = wux::Markup::XamlReader::Load(ins.markup).as<wux::UIElement>();
        panel.Children().Append(element);
        std::lock_guard<std::mutex> lock(g_appliedLock);
        g_added.push_back({winrt::make_weak(panel), element, panel.Dispatcher()});
        g_appliedCount++;
    } catch (winrt::hresult_error const& e) {
        Wh_Log(L"%s non aggiunto: %08X", ins.name.c_str(), (unsigned)e.code());
    } catch (...) {
    }
}

static void RemoveAdded() {
    std::vector<Added> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_added);
    }
    for (auto& a : list) {
        if (!a.dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            a.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [a, done] {
                try {
                    if (auto panel = a.panel.get()) {
                        uint32_t i;
                        if (panel.Children().IndexOf(a.element, i)) panel.Children().RemoveAt(i);
                    }
                } catch (...) {
                }
                SetEvent(done.get());
            });
            WaitForSingleObject(done.get(), 5000);
        } catch (...) {
        }
    }
}

// ---- the #OGD volume icon, larger ---------------------------------------------------------------------
// The taskbar draws every notification icon 16 pixels wide, whatever the picture: too small for a dial with a speaker
// inside. Only ours (OGD Volume, recognised by its tooltip) becomes 24; its place in the taskbar is already 32 wide.

struct Grown {
    winrt::weak_ref<wux::FrameworkElement> image;
    wf::IInspectable width, height;   // the values before
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::vector<Grown> g_grown;   // under g_appliedLock
constexpr double kVolumeSize = 24;

static bool IsOurVolume(const wux::DependencyObject& image) {
    auto o = image;
    for (int i = 0; o && i < 10; i++) {
        std::wstring name(wux::Automation::AutomationProperties::GetName(o));
        if (name.rfind(L"Volume", 0) == 0 && (name.find(L'%') != std::wstring::npos || name.find(L"nessun dispositivo") != std::wstring::npos)) return true;
        o = wux::Media::VisualTreeHelper::GetParent(o);
    }
    return false;
}

static void DumpSizes(const wux::DependencyObject& o);

static void GrowIfOurs(const wux::FrameworkElement& image) {
    if (!g_live || !image || !IsOurVolume(image)) return;
    Grown g{winrt::make_weak(image), image.ReadLocalValue(wux::FrameworkElement::WidthProperty()),
            image.ReadLocalValue(wux::FrameworkElement::HeightProperty()), image.Dispatcher()};
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        for (auto& x : g_grown)
            if (x.image.get() == image) return;
        std::erase_if(g_grown, [](const Grown& x) { return !x.image.get(); });
        g_grown.push_back(std::move(g));
    }
    image.Width(kVolumeSize);
    image.Height(kVolumeSize);
    DumpSizes(image);
}

// Looked at a moment later, when the taskbar has filled in the tooltip.
static void GrowSoon(const wux::FrameworkElement& el) {
    el.Dispatcher().RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Low, [weak = winrt::make_weak(el)] {
        try {
            GrowIfOurs(weak.get());
        } catch (...) {
        }
    });
}

// The taskbar builds the inside of an icon apart and hangs it in its place later: the picture is looked at now and again
// when it is loaded. The handler does nothing once the mod is stopped (the DLL stays in memory, see TapFactory).
static void GrowVolume(const wux::DependencyObject& o) {
    auto el = o.try_as<wux::FrameworkElement>();
    if (!el) return;
    el.Loaded([](wf::IInspectable const& sender, wux::RoutedEventArgs const&) {
        try {
            if (auto image = sender.try_as<wux::FrameworkElement>(); image && g_live) GrowSoon(image);
        } catch (...) {
        }
    });
    GrowSoon(el);
}

static void ShrinkVolume() {
    std::vector<Grown> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_grown);
    }
    for (auto& g : list) {
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            g.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [g, done] {
                try {
                    if (auto image = g.image.get()) {
                        auto back = [&](wux::DependencyProperty const& dp, wf::IInspectable const& v) {
                            if (v == wux::DependencyProperty::UnsetValue()) image.ClearValue(dp); else image.SetValue(dp, v);
                        };
                        back(wux::FrameworkElement::WidthProperty(), g.width);
                        back(wux::FrameworkElement::HeightProperty(), g.height);
                    }
                } catch (...) {
                }
                SetEvent(done.get());
            });
            WaitForSingleObject(done.get(), 5000);
        } catch (...) {
        }
    }
}

// ---- Start button -> OGD Start ----------------------------------------------------------------------
// OGD Start waits on a named event and shows itself when it is set. The left click on the Start button is
// taken before the button sees it (handlers on its inner panel run first, and a handled press never reaches
// the button), so the Windows Start menu does not open at all.

static const wchar_t kOgdStartShow[] = L"Local\\OGD.RetroShell.Start.Show";

struct StartHook {
    winrt::weak_ref<wux::UIElement> element;
    winrt::event_token pressed, released;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::vector<StartHook> g_startHooks;   // under g_appliedLock
static bool g_ogdStartWasOpen;
static bool g_takeClick;   // this press is ours: the release opens OGD Start

// The choice made with the switch in OGD Start (1 = the Windows Start menu). Shift inverts it for one click.
static bool WantOgdStart() {
    DWORD v = 0, size = sizeof(v);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\OGD\\RetroShell\\Start", L"StartWindows", RRF_RT_REG_DWORD, nullptr, &v, &size);
    bool ogd = v != 1;
    if (GetKeyState(VK_SHIFT) & 0x8000) ogd = !ogd;
    return ogd;
}

static bool OgdStartRunning() {
    HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, kOgdStartShow);
    if (!ev) return false;
    CloseHandle(ev);
    return true;
}

// Is the menu on screen right now? By title too: the settings and "Proprietà del computer" are the same program.
static bool OgdStartOpen() {
    struct Ctx { bool open; } ctx{false};
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        wchar_t title[16];
        if (!IsWindowVisible(h) || !GetWindowTextW(h, title, 16) || wcscmp(title, L"OGD Start") != 0) return TRUE;
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!proc) return TRUE;
        wchar_t path[MAX_PATH];
        DWORD len = MAX_PATH;
        bool ours = QueryFullProcessImageNameW(proc, 0, path, &len) &&
                    _wcsicmp(wcsrchr(path, L'\\') ? wcsrchr(path, L'\\') + 1 : path, L"OGD-Start.exe") == 0;
        CloseHandle(proc);
        RECT r;
        if (ours && GetWindowRect(h, &r) && r.right - r.left > 200 && r.bottom - r.top > 200) {
            reinterpret_cast<Ctx*>(lp)->open = true;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    return ctx.open;
}

// Runs our code inside a XAML event: no error may get out of it. No Wh_Log here: a handler can still be called for a
// moment after the mod has stopped.
template <class F>
static void NoThrow(F&& f) noexcept {
    try {
        f();
    } catch (...) {
    }
}

static void HookStartButton(const wux::DependencyObject& o) {
    auto el = o.try_as<wux::UIElement>();
    if (!el) return;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        for (auto& h : g_startHooks)
            if (h.element.get() == el) return;
    }
    StartHook h;
    h.element = winrt::make_weak(el);
    h.dispatcher = el.Dispatcher();
    // 27/12/2026: an error that leaves one of these handlers reaches XAML, which closes explorer.exe on purpose
    // (0xc000027b in Windows.UI.Xaml.dll). NoThrow stops it here: at worst that click stays with Windows.
    h.pressed = el.PointerPressed([](wf::IInspectable const& sender, wux::Input::PointerRoutedEventArgs const& e) { NoThrow([&] {
        if (!g_startOgd || !OgdStartRunning()) return;
        auto ui = sender.try_as<wux::UIElement>();
        g_takeClick = false;
        if (!ui || !e.GetCurrentPoint(ui).Properties().IsLeftButtonPressed() || !WantOgdStart()) return;
        g_ogdStartWasOpen = OgdStartOpen();
        e.Handled(true);
        g_takeClick = true;   // last: only a press that Windows did not get
    }); });
    h.released = el.PointerReleased([](wf::IInspectable const& sender, wux::Input::PointerRoutedEventArgs const& e) { NoThrow([&] {
        if (!g_startOgd || !g_takeClick || !OgdStartRunning()) return;
        g_takeClick = false;
        auto ui = sender.try_as<wux::UIElement>();
        if (!ui || e.GetCurrentPoint(ui).Properties().PointerUpdateKind() !=
                       winrt::Windows::UI::Input::PointerUpdateKind::LeftButtonReleased)
            return;
        e.Handled(true);
        if (g_ogdStartWasOpen) return;   // it was open: this click closes it (it hides itself on deactivation)
        if (HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, kOgdStartShow)) {
            SetEvent(ev);
            CloseHandle(ev);
        }
    }); });
    std::lock_guard<std::mutex> lock(g_appliedLock);
    g_startHooks.push_back(std::move(h));
    g_appliedCount++;
}

static void UnhookStartButtons() {
    std::vector<StartHook> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_startHooks);
    }
    for (auto& h : list) {
        if (!h.dispatcher) continue;
        // The job owns its data, as in RestoreLook: if the taskbar is busy and we stop waiting, it still runs later
        // (27/12/2026: it used a list and an event already gone).
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            h.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [h, done] {
                try {
                    if (auto el = h.element.get()) {
                        el.PointerPressed(h.pressed);
                        el.PointerReleased(h.released);
                    }
                } catch (...) {
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"pulsante Start: thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
}

// 2.0.1.6: the Windows 10 taskbar of ExplorerPatcher has no XAML: its Start button is a plain window of class "Start".
// Same rule as above: the press is ours only if OGD Start is running and chosen; the right click is never touched.
static std::vector<HWND> g_classicStarts;   // our thread only, then the uninit when the thread is gone
static bool g_takeClassic;

static bool ClassicPress() {
    g_takeClassic = g_startOgd && OgdStartRunning() && WantOgdStart();
    if (g_takeClassic) g_ogdStartWasOpen = OgdStartOpen();
    return g_takeClassic;
}

static bool ClassicRelease() {
    if (!g_takeClassic) return false;
    g_takeClassic = false;
    if (g_ogdStartWasOpen) return true;   // it was open: this click closes it
    if (HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, kOgdStartShow)) {
        SetEvent(ev);
        CloseHandle(ev);
    }
    return true;
}

static LRESULT CALLBACK ClassicStartProc(HWND w, UINT msg, WPARAM wp, LPARAM lp, DWORD_PTR) {
    switch (msg) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
            if (ClassicPress()) return 0;
            break;
        case WM_POINTERDOWN:   // touch, or the mouse where Windows sends it as a pointer
            if (IS_POINTER_FIRSTBUTTON_WPARAM(wp) && ClassicPress()) return 0;
            break;
        case WM_LBUTTONUP: case WM_POINTERUP:
            if (ClassicRelease()) return 0;
            break;
    }
    return DefSubclassProc(w, msg, wp, lp);
}

static void HookClassicStart(HWND bar) {
    DWORD pid = 0;
    GetWindowThreadProcessId(bar, &pid);
    HWND start = pid == GetCurrentProcessId() ? FindWindowExW(bar, nullptr, L"Start", nullptr) : nullptr;
    // The Windows 11 taskbar may keep the old button too, but hidden.
    if (!start || !IsWindowVisible(start)) return;
    if (std::find(g_classicStarts.begin(), g_classicStarts.end(), start) != g_classicStarts.end()) return;
    if (WindhawkUtils::SetWindowSubclassFromAnyThread(start, ClassicStartProc, 0)) g_classicStarts.push_back(start);
}

static void HookClassicStarts() {
    std::erase_if(g_classicStarts, [](HWND w) { return !IsWindow(w); });
    if (HWND bar = FindWindowW(L"Shell_TrayWnd", nullptr)) HookClassicStart(bar);
    for (HWND bar = nullptr; (bar = FindWindowExW(nullptr, bar, L"Shell_SecondaryTrayWnd", nullptr));) HookClassicStart(bar);
}

static void UnhookClassicStarts() {
    for (HWND w : g_classicStarts)
        if (IsWindow(w)) WindhawkUtils::RemoveWindowSubclassFromAnyThread(w, ClassicStartProc);
    g_classicStarts.clear();
}

static bool IsStartPanel(InstanceHandle handle, const Node& n) {
    if (!TypeMatches(L"TaskListButtonPanel", n.type) || n.name != L"ExperienceToggleButtonRootPanel") return false;
    // An ancestor must be the Start button (LaunchListButton); the search stops after a few levels.
    InstanceHandle h = n.parent;
    for (int depth = 0; depth < 6 && h; depth++) {
        auto it = g_tree.find(h);
        if (it == g_tree.end()) return false;
        if (it->second.name == L"LaunchListButton") return true;
        h = it->second.parent;
    }
    return false;
}

// The picture of a notification icon (the ones of Windows itself are characters of a font, not pictures), or a picture
// not hung in the taskbar yet, which may become one.
static bool IsTrayImage(const Node& n) {
    if (!TypeMatches(L"Image", n.type)) return false;
    InstanceHandle h = n.parent;
    for (int depth = 0; depth < 4 && h; depth++) {
        auto it = g_tree.find(h);
        if (it == g_tree.end()) return true;
        if (TypeMatches(L"ImageIconContent", it->second.type)) return true;
        h = it->second.parent;
    }
    return !h;
}

// Puts back every value and element of ours (the click on the Start button is not part of the look: it stays).
static void RestoreLook() {
    RemoveAdded();
    std::vector<Applied> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_applied);
    }
    // Each element is restored on its own UI thread; we wait for every thread before the DLL goes away.
    while (!list.empty()) {
        auto dispatcher = list.back().dispatcher;
        // The job owns its list: if the thread is busy and we stop waiting, it still works on valid data.
        auto batch = std::make_shared<std::vector<Applied>>();
        std::vector<Applied> rest;
        for (auto& a : list) (a.dispatcher == dispatcher ? *batch : rest).push_back(std::move(a));
        list.swap(rest);
        if (!dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [batch, done] {
                for (size_t i = batch->size(); i-- > 0;) {
                    auto& a = (*batch)[i];
                    try {
                        auto o = a.element.get();
                        if (!o) continue;
                        if (a.previous == wux::DependencyProperty::UnsetValue())
                            o.ClearValue(a.property);
                        else
                            o.SetValue(a.property, a.previous);
                    } catch (...) {
                    }
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"ripristino: thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
}

static void RestoreAll() {
    UnhookClassicStarts();
    UnhookStartButtons();
    ShrinkVolume();
    RestoreLook();
}

// ---------------- theme change on the fly ----------------

// The elements that some theme styles, remembered when XAML shows them: a new theme is applied to these.
struct Known {
    winrt::weak_ref<wux::DependencyObject> element;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
};

static std::unordered_map<InstanceHandle, Known> g_known;   // under g_treeLock

// Rules and inserts of the theme in use for one element. Called with g_treeLock held.
static void FindHits(const RuleSet& set, InstanceHandle handle, std::vector<const Rule*>& hits, std::vector<const Insert*>& inserts) {
    for (auto& r : set.rules)
        if (RuleMatches(r, handle)) hits.push_back(&r);
    for (auto& ins : set.inserts)
        if (ChainMatches(ins.chain, handle)) inserts.push_back(&ins);
}

// On the theme thread. The new rules go in first: elements born from here on already get them.
static void OnThemeChanged() {
    auto set = BuildRules(g_theme);
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_set = set;
    }
    RestoreLook();
    std::vector<std::pair<InstanceHandle, Known>> list;
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        for (auto& k : g_known) list.push_back(k);
    }
    // One job for each UI thread. The job owns all it uses: it is safe even if we stop waiting for it.
    while (!list.empty()) {
        auto dispatcher = list.back().second.dispatcher;
        auto batch = std::make_shared<std::vector<std::pair<InstanceHandle, Known>>>();
        std::vector<std::pair<InstanceHandle, Known>> rest;
        for (auto& k : list) (k.second.dispatcher == dispatcher ? *batch : rest).push_back(k);
        list.swap(rest);
        if (!dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [batch, set, done] {
                for (auto& [handle, known] : *batch) {
                    if (!g_live) break;
                    try {
                        auto o = known.element.get();
                        if (!o) continue;
                        std::vector<const Rule*> hits;
                        std::vector<const Insert*> inserts;
                        {
                            std::lock_guard<std::mutex> lock(g_treeLock);
                            FindHits(*set, handle, hits, inserts);
                        }
                        for (auto* r : hits) ApplySetters(o, *r);
                        for (auto* ins : inserts) InsertNextTo(o, *ins);
                    } catch (...) {
                    }
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"tema: thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
    Wh_Log(L"tema applicato: %d", (int)g_theme);
}

// ---------------- diagnosis: the tree, written to a file ----------------

// Plain Win32 writes in UTF-8: the CRT wide-text mode wrote nothing inside explorer.
static HANDLE g_dump = INVALID_HANDLE_VALUE;

static bool OpenDump() {
    if (g_dump == INVALID_HANDLE_VALUE) {
        WCHAR dir[MAX_PATH];
        if (!ExpandEnvironmentStringsW(L"%LOCALAPPDATA%\\OGD\\RetroShell\\Stile", dir, MAX_PATH)) return false;
        SHCreateDirectoryExW(nullptr, dir, nullptr);
        WCHAR path[MAX_PATH];
        swprintf(path, MAX_PATH, L"%s\\albero-explorer-%lu.txt", dir, GetCurrentProcessId());
        g_dump = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    return g_dump != INVALID_HANDLE_VALUE;
}

static void DumpWrite(const std::wstring& line) {
    int n = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return;
    std::string utf8(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), utf8.data(), n, nullptr, nullptr);
    DWORD written;
    WriteFile(g_dump, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
}

static void CloseDump() {
    if (g_dump != INVALID_HANDLE_VALUE) CloseHandle(g_dump);
    g_dump = INVALID_HANDLE_VALUE;
}

// A "#" line in the diagnosis file (called with g_treeLock held).
static void DumpNote(PCWSTR text, unsigned code) {
    if (!g_dumpTree || !OpenDump()) return;
    WCHAR buf[160];
    swprintf(buf, 160, L"# %s: %08X\r\n", text, code);
    DumpWrite(buf);
}

static void DumpLine(InstanceHandle handle, const Node& n) {
    if (!OpenDump()) return;
    int depth = 0;
    for (InstanceHandle h = n.parent; depth < 200; depth++) {
        auto it = g_tree.find(h);
        if (it == g_tree.end()) break;
        h = it->second.parent;
    }
    std::wstring line(depth * 2, L' ');
    line += n.type;
    if (!n.name.empty()) line += L"#" + n.name;
    line += L"\r\n";
    DumpWrite(line);
    (void)handle;
}

// Sizes from an element up, for the diagnosis file.
static void DumpSizes(const wux::DependencyObject& o) {
    if (!g_dumpTree) return;
    if (auto el = o.try_as<wux::FrameworkElement>()) el.UpdateLayout();
    std::lock_guard<std::mutex> lock(g_treeLock);
    if (!OpenDump()) return;
    auto x = o;
    for (int i = 0; x && i < 10; i++, x = wux::Media::VisualTreeHelper::GetParent(x)) {
        auto el = x.try_as<wux::FrameworkElement>();
        if (!el) continue;
        WCHAR size[64];
        swprintf(size, 64, L": %d x %d\r\n", (int)el.ActualWidth(), (int)el.ActualHeight());
        DumpWrite(L"# misura " + std::wstring(winrt::get_class_name(x)) + size);
    }
}

// ---------------- XAML diagnostics ----------------

// One connection to XAML for each explorer.exe, shared by every copy of the mod loaded in it (22/12/2026).
// Asking XAML a second time to describe the tree it already has (AdviseVisualTreeChange) can end explorer.exe: XAML
// stops the process on purpose (0xc000027b, E_INVALIDARG) when one of its roots is no longer valid. It happened at the
// updates of the mod. So the first copy that connects is the HOST: its DLL stays in memory, it keeps receiving the
// changes and keeps the list of the elements. A copy that comes later (update, options changed) takes that connection
// over instead of opening another one.
// The host part runs even after its own mod was stopped: it must never call a Wh_* function.

struct HostNode {
    InstanceHandle parent;
    std::wstring type, name;
    DWORD thread;
};

// The client: where the changes go. Plain types only, two different builds of the mod talk through this.
using HostClient = void(__cdecl*)(InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, int removed);
using HostVisit = void(__cdecl*)(void* ctx, InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, void* dispatcherAbi);

struct HostApi {
    DWORD size;
    DWORD version;   // 1: change it when a field or a signature changes
    IXamlDiagnostics* diag;
    BOOL(__cdecl* setClient)(HostClient client);
    void(__cdecl* visit)(HostVisit visit, void* ctx);
};

static winrt::com_ptr<IXamlDiagnostics> g_hostDiag;
static std::mutex g_hostLock;
static std::unordered_map<InstanceHandle, HostNode> g_hostNodes;                              // under g_hostLock
static std::unordered_map<DWORD, winrt::Windows::UI::Core::CoreDispatcher> g_hostDispatchers;   // under g_hostLock
static std::atomic<HostClient> g_hostClient{nullptr};
static std::atomic<int> g_hostCalls{0};

// Returns once no call to the previous client is running any more (FALSE: still running after 5 seconds).
static BOOL __cdecl HostSetClient(HostClient client) {
    g_hostClient = client;
    if (client) return TRUE;
    for (int i = 0; i < 500 && g_hostCalls; i++) Sleep(10);
    return g_hostCalls == 0;
}

static void __cdecl HostVisitAll(HostVisit visit, void* ctx) {
    std::lock_guard<std::mutex> lock(g_hostLock);
    for (auto& [handle, n] : g_hostNodes) {
        auto d = g_hostDispatchers.find(n.thread);
        visit(ctx, n.parent, handle, n.type.c_str(), n.name.c_str(), d == g_hostDispatchers.end() ? nullptr : winrt::get_abi(d->second));
    }
}

static HostApi g_hostApi;

class TreeWatcher final : public IVisualTreeServiceCallback2 {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IVisualTreeServiceCallback) ||
            riid == __uuidof(IVisualTreeServiceCallback2)) {
            *out = static_cast<IVisualTreeServiceCallback2*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation relation, VisualElement element,
                                                 VisualMutationType mutation) override {
        PCWSTR type = element.Type ? element.Type : L"", name = element.Name ? element.Name : L"";
        try {
            DWORD thread = GetCurrentThreadId();
            bool newThread = false;
            {
                std::lock_guard<std::mutex> lock(g_hostLock);
                if (mutation == Remove) {
                    g_hostNodes.erase(element.Handle);
                } else {
                    g_hostNodes[element.Handle] = {relation.Parent, type, name, thread};
                    newThread = !g_hostDispatchers.count(thread);
                }
            }
            if (newThread && g_hostDiag) {
                winrt::com_ptr<IInspectable> insp;
                if (SUCCEEDED(g_hostDiag->GetIInspectableFromHandle(element.Handle, insp.put()))) {
                    if (auto o = insp.try_as<wux::DependencyObject>()) {
                        auto d = o.Dispatcher();
                        std::lock_guard<std::mutex> lock(g_hostLock);
                        if (d) g_hostDispatchers.insert_or_assign(thread, d);
                    }
                }
            }
        } catch (...) {
        }
        g_hostCalls++;   // before reading the client: HostSetClient(nullptr) waits for this to go back to zero
        try {
            if (HostClient client = g_hostClient) client(relation.Parent, element.Handle, type, name, mutation == Remove);
        } catch (...) {
        }
        g_hostCalls--;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) override {
        return S_OK;
    }
};

static TreeWatcher g_watcher;

// The client side: this copy of the mod, whoever holds the connection.
static winrt::com_ptr<IXamlDiagnostics> g_diag;
static const HostApi* g_host;

// Runs on the UI thread of the element.
static void Process(InstanceHandle handle, const Node& n) {
    std::vector<const Rule*> hits;
    std::vector<const Insert*> inserts;
    bool startPanel = false, known = false, tray = false;
    std::shared_ptr<const RuleSet> set;   // keeps hits and inserts valid
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        set = g_set;
        if (set) FindHits(*set, handle, hits, inserts);
        for (auto& chain : g_allChains)
            if (ChainMatches(chain, handle)) { known = true; break; }
        startPanel = IsStartPanel(handle, n);
        tray = IsTrayImage(n);
    }
    auto diag = g_diag;
    if ((hits.empty() && inserts.empty() && !startPanel && !known && !tray) || !diag) return;
    winrt::com_ptr<IInspectable> insp;
    if (FAILED(diag->GetIInspectableFromHandle(handle, insp.put()))) return;
    auto o = insp.try_as<wux::DependencyObject>();
    if (!o) return;
    if (known) {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_known[handle] = {winrt::make_weak(o), o.Dispatcher()};
    }
    for (auto* r : hits) ApplySetters(o, *r);
    for (auto* ins : inserts) InsertNextTo(o, *ins);
    if (startPanel) HookStartButton(o);
    if (tray) GrowVolume(o);
}

static void __cdecl OnTreeChange(InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, int removed) {
    try {
        if (removed) {
            std::lock_guard<std::mutex> lock(g_treeLock);
            g_tree.erase(handle);
            g_known.erase(handle);
            return;
        }
        Node n{parent, type, name};
        {
            std::lock_guard<std::mutex> lock(g_treeLock);
            g_tree[handle] = n;
            if (g_dumpTree) DumpLine(handle, n);
        }
        Process(handle, n);
    } catch (...) {
    }
}

static unsigned DistinctApplied();

// Takes over the connection of the copy that was here before: the changes from now on, and the elements already there.
static bool TakeOver(const HostApi* host) {
    struct Item { InstanceHandle handle; Node node; winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr}; };
    std::vector<Item> items;
    g_host = host;
    g_diag.copy_from(host->diag);
    host->setClient(OnTreeChange);
    host->visit([](void* ctx, InstanceHandle parent, InstanceHandle handle, PCWSTR type, PCWSTR name, void* dispatcher) {
        Item it{handle, {parent, type, name}};
        if (dispatcher) winrt::copy_from_abi(it.dispatcher, dispatcher);
        static_cast<std::vector<Item>*>(ctx)->push_back(std::move(it));
    }, &items);
    {
        // All in place before the first rule: a rule looks at the parents too.
        std::lock_guard<std::mutex> lock(g_treeLock);
        for (auto& it : items) g_tree.emplace(it.handle, it.node);
        DumpNote(L"collegamento ripreso, elementi", (unsigned)items.size());
        if (g_dumpTree) for (auto& it : items) DumpLine(it.handle, it.node);
    }
    while (!items.empty()) {
        auto dispatcher = items.back().dispatcher;
        auto batch = std::make_shared<std::vector<Item>>();
        std::vector<Item> rest;
        for (auto& it : items) (it.dispatcher == dispatcher ? *batch : rest).push_back(std::move(it));
        items.swap(rest);
        if (!dispatcher) continue;
        std::shared_ptr<void> done(CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle);
        try {
            dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [batch, done] {
                for (auto& it : *batch) {
                    if (!g_live) break;
                    try {
                        Process(it.handle, it.node);
                    } catch (...) {
                    }
                }
                SetEvent(done.get());
            });
            if (WaitForSingleObject(done.get(), 5000) != WAIT_OBJECT_0) Wh_Log(L"thread dell'interfaccia occupato");
        } catch (...) {
        }
    }
    std::lock_guard<std::mutex> lock(g_treeLock);
    DumpNote(L"valori impostati", (unsigned)g_appliedCount);
    DumpNote(L"valori diversi", DistinctApplied());
    return true;
}

static HANDLE g_stop;   // set when the mod stops

// For the diagnosis file: how many different values are in place now (the plain count also has the repeated ones).
static unsigned DistinctApplied() {
    std::lock_guard<std::mutex> lock(g_appliedLock);
    std::vector<std::pair<void*, void*>> seen;
    for (auto& a : g_applied)
        if (auto o = a.element.get()) seen.push_back({winrt::get_abi(o), winrt::get_abi(a.property)});
    std::sort(seen.begin(), seen.end());
    return (unsigned)(std::unique(seen.begin(), seen.end()) - seen.begin());
}

static HMODULE ThisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&ThisModule, &m);
    return m;
}

// XAML loads our DLL as its "TAP" and gives the diagnostics object to SetSite.
class Tap final : public IObjectWithSite {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IObjectWithSite)) {
            *out = static_cast<IObjectWithSite*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site) override {
        if (!site) return S_OK;
        if (g_hostDiag) return S_OK;   // one connection only
        // Loading the TAP took a reference on this DLL and it is kept on purpose: XAML holds on to our objects
        // after the mod stops, and calling them in an unloaded DLL crashed explorer (17/12/2026). The first copy
        // stays in memory, as the host, until explorer restarts.
        if (FAILED(site->QueryInterface(__uuidof(IXamlDiagnostics), g_hostDiag.put_void()))) return S_OK;
        g_hostApi = {sizeof(HostApi), 1, g_hostDiag.get(), HostSetClient, HostVisitAll};
        g_diag = g_hostDiag;
        g_host = &g_hostApi;
        // Advising from this thread can hang the UI thread: it is done from a thread of its own.
        HANDLE t = CreateThread(nullptr, 0, [](LPVOID) -> DWORD {
            winrt::com_ptr<IVisualTreeService3> svc;
            if (SUCCEEDED(g_hostDiag->QueryInterface(__uuidof(IVisualTreeService3), svc.put_void()))) {
                HRESULT hr = svc->AdviseVisualTreeChange(&g_watcher);
                // The existing tree has been sent by now: write down how it went.
                std::lock_guard<std::mutex> lock(g_treeLock);
                if (g_hostClient != OnTreeChange) return 0;   // the mod was stopped in the meantime
                DumpNote(L"AdviseVisualTreeChange", (unsigned)hr);
                DumpNote(L"elementi visti", (unsigned)g_tree.size());
                DumpNote(L"valori impostati", (unsigned)g_appliedCount);
                DumpNote(L"valori diversi", DistinctApplied());
            }
            return 0;
        }, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID riid, void** out) override {
        if (!g_hostDiag) { *out = nullptr; return E_FAIL; }
        return g_hostDiag->QueryInterface(riid, out);
    }
};

static Tap g_tap;

class TapFactory final : public IClassFactory {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IClassFactory)) {
            *out = static_cast<IClassFactory*>(this);
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID riid, void** out) override {
        if (outer) { *out = nullptr; return CLASS_E_NOAGGREGATION; }
        return g_tap.QueryInterface(riid, out);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) override { return S_OK; }
};

static TapFactory g_factory;

// {6F2D9A41-0B7E-4C3A-9E15-7D0A4B2C8E31}: the class XAML asks this DLL for.
static constexpr CLSID kTapClsid = {0x6f2d9a41, 0x0b7e, 0x4c3a, {0x9e, 0x15, 0x7d, 0x0a, 0x4b, 0x2c, 0x8e, 0x31}};

// XAML finds these two by name, so they are exported explicitly (the automatic export leaves out Dll* names).
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdll-attribute-on-redeclaration"
__declspec(dllexport) STDAPI DllGetClassObject(REFCLSID clsid, REFIID riid, LPVOID* out) {
    if (clsid != kTapClsid) { *out = nullptr; return CLASS_E_CLASSNOTAVAILABLE; }
    return g_factory.QueryInterface(riid, out);
}

__declspec(dllexport) STDAPI DllCanUnloadNow() {
    return S_FALSE;   // Windhawk unloads the mod, not COM
}

// The connection this DLL holds, or nullptr. Looked up by name by the copies of the mod that come later.
extern "C" __declspec(dllexport) const void* __cdecl OgdXamlHost() {
    return g_hostDiag && g_hostApi.diag ? &g_hostApi : nullptr;
}
#pragma clang diagnostic pop

using InitXamlDiagEx = HRESULT(WINAPI*)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, CLSID, LPCWSTR);

// The other copies of the mod in this process. *old: one from before the shared connection (up to 1.0.1.0), still in
// memory because it was connected.
static const HostApi* FindHost(bool* old) {
    *old = false;
    HMODULE mods[2048];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &bytes)) return nullptr;
    const HostApi* found = nullptr;
    for (DWORD i = 0; i < bytes / sizeof(HMODULE) && i < 2048; i++) {
        WCHAR path[MAX_PATH];
        DWORD n = GetModuleFileNameW(mods[i], path, MAX_PATH);
        PCWSTR file = n && n < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
        if (!file || _wcsnicmp(file + 1, L"local@ogd-", 10) != 0) continue;
        if (auto get = (const void*(__cdecl*)())GetProcAddress(mods[i], "OgdXamlHost")) {
            auto api = static_cast<const HostApi*>(get());
            if (api && api->version == 1 && api->size >= sizeof(HostApi)) found = api;
            else if (api) *old = true;   // a connection we cannot talk to
        } else if (mods[i] != ThisModule() && GetProcAddress(mods[i], "DllGetClassObject")) {
            *old = true;
        }
    }
    return found;
}

static bool Connect() {
    // Whatever happens next, this DLL has given XAML code of its own (handlers, jobs): it stays in memory.
    HMODULE pin;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)&ThisModule, &pin);
    bool old = false;
    for (int i = 0; i < 20; i++) {
        if (auto host = FindHost(&old)) return TakeOver(host);
        if (!old || WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) break;   // an old copy that is just leaving goes away
    }
    if (old) {
        Wh_Log(L"una versione precedente e ancora collegata: lo stile torna al prossimo avvio di Esplora risorse");
        std::lock_guard<std::mutex> lock(g_treeLock);
        DumpNote(L"versione precedente ancora collegata", 0);
        return false;
    }
    HostSetClient(OnTreeChange);
    HMODULE wux = GetModuleHandleW(L"Windows.UI.Xaml.dll");
    if (!wux) return false;
    auto init = (InitXamlDiagEx)GetProcAddress(wux, "InitializeXamlDiagnosticsEx");
    WCHAR self[MAX_PATH];
    DWORD n = GetModuleFileNameW(ThisModule(), self, MAX_PATH);
    if (!init || !n || n == MAX_PATH) return false;
    // XAML has one connection name per UI thread: try them in order until one is there.
    HRESULT hr = E_FAIL;
    for (int i = 1; i <= 10000; i++) {
        WCHAR name[64];
        swprintf(name, 64, L"VisualDiagConnection%d", i);
        hr = init(name, GetCurrentProcessId(), L"", self, kTapClsid, nullptr);
        if (hr != HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) break;
    }
    Wh_Log(L"InitializeXamlDiagnosticsEx: %08X", (unsigned)hr);
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        DumpNote(L"InitializeXamlDiagnosticsEx", (unsigned)hr);
    }
    return SUCCEEDED(hr);
}

// ---------------- mod callbacks ----------------

static HANDLE g_thread;

// The taskbar may not be there yet when explorer starts, and its XAML even later (never, with ExplorerPatcher's
// taskbar): the XAML one is waited for up to two minutes. The classic buttons are looked for all the time, slowly:
// a new screen brings a new taskbar.
static DWORD WINAPI ConnectThread(LPVOID) {
    bool connected = false;
    for (int i = 0;; i++) {
        if (HWND bar = FindWindowW(L"Shell_TrayWnd", nullptr)) {
            DWORD pid = 0;
            GetWindowThreadProcessId(bar, &pid);
            if (pid != GetCurrentProcessId()) return 0;   // another explorer owns the taskbar
            if (!connected && i < 240 && GetModuleHandleW(L"Windows.UI.Xaml.dll")) {
                connected = true;
                Connect();
            }
            HookClassicStarts();
        }
        if (i >= 240 && !FindWindowW(L"Shell_TrayWnd", nullptr)) return 0;
        if (WaitForSingleObject(g_stop, i < 240 && !connected ? 500 : 3000) == WAIT_OBJECT_0) return 0;
    }
}

BOOL Wh_ModInit() {
    g_appliedCount = 0;
    g_live = true;
    LoadSettings();
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, ConnectThread, nullptr, 0, nullptr) : nullptr;
    StartThemeWatch();
    return g_thread != nullptr;
}

void Wh_ModUninit() {
    g_live = false;
    StopThemeWatch();
    if (g_stop) SetEvent(g_stop);
    if (g_thread) {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    // The connection stays open for the copy that comes next: we only stop listening.
    (g_host ? g_host->setClient : HostSetClient)(nullptr);
    RestoreAll();
    g_host = nullptr;
    g_diag = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_tree.clear();
        g_known.clear();
        g_set = nullptr;
        CloseDump();
    }
    if (g_stop) CloseHandle(g_stop);
}
