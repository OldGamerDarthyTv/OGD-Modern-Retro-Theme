// ==WindhawkMod==
// @id              ogd-stile
// @name            OGD Stile
// @description     Motore di stile #OGD: ridisegna la barra di Windows 11 in stile Windows 10, senza altri mod
// @version         1.0.0.8-beta
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -lshell32 -ladvapi32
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
- variante: scuro
  $name: Colori della barra
  $options:
  - scuro: Scuro
  - chiaro: Chiaro
  - ogd: Nero e oro OGD
- startOgd: true
  $name: Il pulsante Start apre OGD Start
  $description: >-
    Con il clic sinistro sul pulsante Start si apre direttamente OGD Start, senza
    passare dallo Start di Windows. Il clic destro (menu Win+X) resta di Windows.
    Se OGD Start non e in esecuzione, il pulsante funziona come sempre. Con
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
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Markup.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>

#include <cstdio>
#include <cwchar>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------- stili #OGD ----------------
// target: a chain of "Type#Name" joined by " > " (each one the direct parent of the next). A short type
// ("Grid") matches the full one ("Windows.UI.Xaml.Controls.Grid"). styles: "Property=Value; ...".
// $fondo and $bordo are the colours of the chosen variant.

struct StyleRule {
    const wchar_t* target;
    const wchar_t* styles;
};

static const StyleRule kTaskbarRules[] = {
    {L"Taskbar.TaskbarFrame > Grid#RootGrid > Taskbar.TaskbarBackground > Grid > Rectangle#BackgroundFill",
     L"Fill=$fondo"},
    {L"Rectangle#BackgroundStroke", L"Fill=$bordo"},
    {L"MenuFlyoutPresenter", L"CornerRadius=0"},
    {L"ToolTip > ContentPresenter#LayoutRoot", L"CornerRadius=0"},
    // Windows 10: the highlight of the taskbar buttons is square and fills the button (names read from the
    // tree of build 26300 with the "albero" option).
    {L"Grid#IconPanel > Border#BackgroundElement", L"CornerRadius=0; Margin=0"},
    {L"Border#BackgroundBorder", L"CornerRadius=0"},
    // Windows 10: the line under open apps is flat, thin and as wide as the button.
    {L"Rectangle#RunningIndicator", L"RadiusX=0; RadiusY=0; Height=2; MinWidth=38; VerticalAlignment=Bottom"},
};

// New elements, added next to the target (in the same panel). $logo is the colour of the variant.
struct InsertRule {
    const wchar_t* target;
    const wchar_t* name;     // x:Name of the new element: it is never added twice
    const wchar_t* markup;
};

// The Windows logo is a Microsoft trademark and is not drawn by #OGD mods. The Start button gets the #OGD
// logo instead, when OGD Modern Retro Theme has put it in %LOCALAPPDATA%\OGD\RetroShell\Stile\ogd-start-logo.png
// (the theme does it); without the file the button keeps its own logo.
static const std::vector<InsertRule> kInserts = {};

static const wchar_t kLogoTarget[] = L"AnimatedVisualPlayer#Icon";

// file:/// URI of the logo, or empty when the file is not there. '#' (as in a user name) and spaces are escaped.
static std::wstring LogoUri() {
    wchar_t path[MAX_PATH];
    if (!ExpandEnvironmentStringsW(L"%LOCALAPPDATA%\\OGD\\RetroShell\\Stile\\ogd-start-logo.png", path, MAX_PATH)) return L"";
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return L"";
    std::wstring uri = L"file:///";
    for (const wchar_t* c = path; *c; c++) {
        switch (*c) {
            case L'\\': uri += L'/'; break;
            case L' ': uri += L"%20"; break;
            case L'#': uri += L"%23"; break;
            case L'%': uri += L"%25"; break;
            case L'\'': uri += L"%27"; break;
            default: uri += *c;
        }
    }
    return uri;
}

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

static std::vector<Rule> g_rules;

struct Insert {
    std::vector<Segment> chain;
    std::wstring name, markup;
};

static std::vector<Insert> g_inserts;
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

static void LoadSettings() {
    PCWSTR id = Wh_GetStringSetting(L"variante");
    const Variant* var = &kVariants[0];
    for (auto& v : kVariants)
        if (id && wcscmp(id, v.id) == 0) var = &v;
    Wh_FreeStringSetting(id);
    g_dumpTree = Wh_GetIntSetting(L"albero") != 0;
    g_startOgd = Wh_GetIntSetting(L"startOgd") != 0;

    auto parseChain = [](const wchar_t* target) {
        std::vector<Segment> chain;
        for (auto& seg : Split(target, L">")) {
            size_t hash = seg.find(L'#');
            chain.push_back(hash == std::wstring::npos ? Segment{seg, L""}
                                                       : Segment{seg.substr(0, hash), seg.substr(hash + 1)});
        }
        return chain;
    };
    g_inserts.clear();
    for (auto& ins : kInserts) g_inserts.push_back({parseChain(ins.target), ins.name, Expand(ins.markup, *var)});
    g_rules.clear();
    std::wstring logo = LogoUri();
    if (!logo.empty()) {
        g_inserts.push_back({parseChain(kLogoTarget), L"OGDStartLogo",
                             L"<Image xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' Name='OGDStartLogo'"
                             L" Width='26' Height='26' Stretch='Uniform' HorizontalAlignment='Center' VerticalAlignment='Center'"
                             L" IsHitTestVisible='False' Source='" + logo + L"'/>"});
        Rule hide;
        hide.chain = parseChain(kLogoTarget);
        hide.setters.push_back({L"Visibility", L"Collapsed"});
        g_rules.push_back(std::move(hide));
    }
    for (auto& r : kTaskbarRules) {
        Rule rule;
        rule.chain = parseChain(r.target);
        for (auto& st : Split(r.styles, L";")) {
            size_t eq = st.find(L'=');
            if (eq != std::wstring::npos)
                rule.setters.push_back({Trim(st.substr(0, eq)), Expand(Trim(st.substr(eq + 1)), *var)});
        }
        g_rules.push_back(std::move(rule));
    }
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

static wf::IInspectable MakeValue(Kind k, const std::wstring& v) {
    switch (k) {
        case Kind::Brush: {
            winrt::Windows::UI::Color c{0, 0, 0, 0};
            if (v.size() == 7 || v.size() == 9) {
                unsigned long x = wcstoul(v.c_str() + 1, nullptr, 16);
                c.A = v.size() == 9 ? (uint8_t)(x >> 24) : 255;
                c.R = (uint8_t)(x >> 16);
                c.G = (uint8_t)(x >> 8);
                c.B = (uint8_t)x;
            } else if (v != L"Transparent") {
                return nullptr;
            }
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
static int g_appliedCount;
static std::vector<Applied> g_applied;

static void ApplySetters(const wux::DependencyObject& o, const Rule& r) {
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
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        try {
            a.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [&a, done] {
                try {
                    if (auto panel = a.panel.get()) {
                        uint32_t i;
                        if (panel.Children().IndexOf(a.element, i)) panel.Children().RemoveAt(i);
                    }
                } catch (...) {
                }
                SetEvent(done);
            });
            WaitForSingleObject(done, 5000);
        } catch (...) {
        }
        CloseHandle(done);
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

// Is a visible window of OGD-Start.exe on screen right now?
static bool OgdStartOpen() {
    struct Ctx { bool open; } ctx{false};
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        if (!IsWindowVisible(h)) return TRUE;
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
    h.pressed = el.PointerPressed([](wf::IInspectable const& sender, wux::Input::PointerRoutedEventArgs const& e) {
        if (!g_startOgd || !OgdStartRunning()) return;
        auto ui = sender.try_as<wux::UIElement>();
        g_takeClick = false;
        if (!ui || !e.GetCurrentPoint(ui).Properties().IsLeftButtonPressed() || !WantOgdStart()) return;
        g_takeClick = true;
        g_ogdStartWasOpen = OgdStartOpen();
        e.Handled(true);
    });
    h.released = el.PointerReleased([](wf::IInspectable const& sender, wux::Input::PointerRoutedEventArgs const& e) {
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
    });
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
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        try {
            h.dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [&h, done] {
                try {
                    if (auto el = h.element.get()) {
                        el.PointerPressed(h.pressed);
                        el.PointerReleased(h.released);
                    }
                } catch (...) {
                }
                SetEvent(done);
            });
            WaitForSingleObject(done, 5000);
        } catch (...) {
        }
        CloseHandle(done);
    }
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

static void RestoreAll() {
    UnhookStartButtons();
    RemoveAdded();
    std::vector<Applied> list;
    {
        std::lock_guard<std::mutex> lock(g_appliedLock);
        list.swap(g_applied);
    }
    // Each element is restored on its own UI thread; we wait for every thread before the DLL goes away.
    while (!list.empty()) {
        auto dispatcher = list.back().dispatcher;
        std::vector<Applied> batch, rest;
        for (auto& a : list) (a.dispatcher == dispatcher ? batch : rest).push_back(std::move(a));
        list.swap(rest);
        if (!dispatcher) continue;
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        try {
            auto op = dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [&batch, done] {
                for (size_t i = batch.size(); i-- > 0;) {
                    try {
                        auto o = batch[i].element.get();
                        if (!o) continue;
                        if (batch[i].previous == wux::DependencyProperty::UnsetValue())
                            o.ClearValue(batch[i].property);
                        else
                            o.SetValue(batch[i].property, batch[i].previous);
                    } catch (...) {
                    }
                }
                SetEvent(done);
            });
            if (WaitForSingleObject(done, 5000) != WAIT_OBJECT_0) Wh_Log(L"ripristino: thread dell'interfaccia occupato");
        } catch (...) {
        }
        CloseHandle(done);
    }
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

// ---------------- XAML diagnostics ----------------

static winrt::com_ptr<IXamlDiagnostics> g_diag;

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
        try {
            if (mutation == Remove) {
                std::lock_guard<std::mutex> lock(g_treeLock);
                g_tree.erase(element.Handle);
                return S_OK;
            }
            Node n{relation.Parent, element.Type ? element.Type : L"", element.Name ? element.Name : L""};
            std::vector<const Rule*> hits;
            std::vector<const Insert*> inserts;
            bool startPanel = false;
            {
                std::lock_guard<std::mutex> lock(g_treeLock);
                g_tree[element.Handle] = n;
                if (g_dumpTree) DumpLine(element.Handle, n);
                for (auto& r : g_rules)
                    if (RuleMatches(r, element.Handle)) hits.push_back(&r);
                for (auto& ins : g_inserts)
                    if (ChainMatches(ins.chain, element.Handle)) inserts.push_back(&ins);
                startPanel = IsStartPanel(element.Handle, n);
            }
            if ((hits.empty() && inserts.empty() && !startPanel) || !g_diag) return S_OK;
            winrt::com_ptr<IInspectable> insp;
            if (FAILED(g_diag->GetIInspectableFromHandle(element.Handle, insp.put()))) return S_OK;
            auto o = insp.try_as<wux::DependencyObject>();
            if (!o) return S_OK;
            for (auto* r : hits) ApplySetters(o, *r);
            for (auto* ins : inserts) InsertNextTo(o, *ins);
            if (startPanel) HookStartButton(o);
        } catch (...) {
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) override {
        return S_OK;
    }
};

static TreeWatcher g_watcher;
static bool g_advised;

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
        // A new connection (the mod reloaded in the same explorer): the old advise goes first.
        if (g_diag && g_advised) {
            winrt::com_ptr<IVisualTreeService3> old;
            if (SUCCEEDED(g_diag->QueryInterface(__uuidof(IVisualTreeService3), old.put_void())))
                old->UnadviseVisualTreeChange(&g_watcher);
            g_advised = false;
        }
        g_diag = nullptr;
        if (!site) return S_OK;
        // Loading the TAP took a reference on this DLL and it is kept on purpose: XAML holds on to our objects
        // after the mod stops, and calling them in an unloaded DLL crashed explorer (17/12/2026, 0xc000027b in
        // Windows.UI.Xaml.dll at a recompile). The old copy stays in memory, idle, until explorer restarts.
        if (FAILED(site->QueryInterface(__uuidof(IXamlDiagnostics), g_diag.put_void()))) return S_OK;
        // Advising from this thread can hang the UI thread: it is done from a thread of its own.
        HANDLE t = CreateThread(nullptr, 0, [](LPVOID) -> DWORD {
            winrt::com_ptr<IVisualTreeService3> svc;
            if (g_diag && SUCCEEDED(g_diag->QueryInterface(__uuidof(IVisualTreeService3), svc.put_void()))) {
                HRESULT hr = svc->AdviseVisualTreeChange(&g_watcher);
                g_advised = SUCCEEDED(hr);
                Wh_Log(L"AdviseVisualTreeChange: %08X", (unsigned)hr);
                // The existing tree has been sent by now: write down how it went.
                std::lock_guard<std::mutex> lock(g_treeLock);
                DumpNote(L"AdviseVisualTreeChange", (unsigned)hr);
                DumpNote(L"elementi visti", (unsigned)g_tree.size());
                DumpNote(L"valori impostati", (unsigned)g_appliedCount);
            }
            return 0;
        }, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID riid, void** out) override {
        if (!g_diag) { *out = nullptr; return E_FAIL; }
        return g_diag->QueryInterface(riid, out);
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
#pragma clang diagnostic pop

using InitXamlDiagEx = HRESULT(WINAPI*)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, CLSID, LPCWSTR);

static bool Connect() {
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

static HANDLE g_stop;
static HANDLE g_thread;

// The taskbar's XAML may not be loaded yet when explorer starts: wait for it (up to two minutes).
static DWORD WINAPI ConnectThread(LPVOID) {
    for (int i = 0; i < 240; i++) {
        if (GetModuleHandleW(L"Windows.UI.Xaml.dll") && FindWindowW(L"Shell_TrayWnd", nullptr)) {
            DWORD pid = 0;
            GetWindowThreadProcessId(FindWindowW(L"Shell_TrayWnd", nullptr), &pid);
            if (pid != GetCurrentProcessId()) return 0;   // another explorer owns the taskbar
            Connect();
            return 0;
        }
        if (WaitForSingleObject(g_stop, 500) == WAIT_OBJECT_0) return 0;
    }
    return 0;
}

BOOL Wh_ModInit() {
    LoadSettings();
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = g_stop ? CreateThread(nullptr, 0, ConnectThread, nullptr, 0, nullptr) : nullptr;
    return g_thread != nullptr;
}

void Wh_ModUninit() {
    if (g_stop) SetEvent(g_stop);
    if (g_thread) {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_diag && g_advised) {
        winrt::com_ptr<IVisualTreeService3> svc;
        if (SUCCEEDED(g_diag->QueryInterface(__uuidof(IVisualTreeService3), svc.put_void())))
            svc->UnadviseVisualTreeChange(&g_watcher);
        g_advised = false;
    }
    RestoreAll();
    g_diag = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_treeLock);
        g_tree.clear();
        CloseDump();
    }
    if (g_stop) CloseHandle(g_stop);
}
