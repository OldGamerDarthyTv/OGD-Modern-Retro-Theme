"""Builds Windhawk/ogd-completo.wh.cpp: the six #OGD mods in one file ("OGD Completo").

Each mod's code goes in its own namespace; its settings become a group (finestre.angoli, dischi.stile, ...)
with an "attivo" switch; a dispatcher runs in each process only the parts that belong there:
  dwm.exe      -> Finestre
  explorer.exe -> Dischi, Barra, Desktop, Volume, Stile (the clock runs in the taskbar's explorer, not as a tool process)
Changing any setting reloads the whole mod (Wh_ModSettingsChanged with bReload), so the switches apply at once.

Usage: python Tools/Windhawk/Unisci-Mod.py   (from anywhere; paths are relative to this file)
"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[2]
MODS = ROOT / 'Windhawk' / 'mods'
OUT = ROOT / 'Windhawk' / 'ogd-completo.wh.cpp'

# (file, namespace, settings group, process, group title)
PARTS = [
    ('ogd-finestre.wh.cpp', 'Finestre', 'finestre', 'dwm', 'Finestre (angoli e bordi, in dwm.exe)'),
    ('ogd-dischi.wh.cpp', 'Dischi', 'dischi', 'explorer', 'Proprieta dei dischi (grafico #OGD)'),
    ('ogd-barra.wh.cpp', 'Barra', 'barra', 'explorer', 'Barra delle applicazioni (CPU, RAM, dischi)'),
    ('ogd-desktop.wh.cpp', 'Desktop', 'desktop', 'explorer', 'Orologio sul desktop'),
    ('ogd-volume.wh.cpp', 'Volume', 'volume', 'explorer', 'Icona del volume nella barra'),
    ('ogd-stile.wh.cpp', 'Stile', 'stile', 'explorer', 'Stile Windows 10 della barra (motore OGD)'),
]


def block(text, name):
    m = re.search(r'// ==%s==\n/\*\n(.*?)\*/\n// ==/%s==' % (name, name), text, re.S)
    if not m:
        raise SystemExit('blocco %s mancante' % name)
    return m.group(1), m.end()


def part_code(text, ns, group):
    _, end = block(text, 'WindhawkModSettings')
    code = text[end:]
    # The tool-mod launcher of ogd-desktop is not needed: in the single file the clock runs in explorer.
    cut = code.find('// Windhawk tool mod implementation')
    if cut >= 0:
        code = code[:code.rfind('\n', 0, code.rfind('////', 0, cut)) + 1]
        code = code.replace('WhTool_ModInit', 'Init').replace('WhTool_ModSettingsChanged', 'SettingsChanged') \
                   .replace('WhTool_ModUninit', 'Uninit')
    code = re.sub(r'^#include .*\n', '', code, flags=re.M)
    code = code.replace('using namespace Gdiplus;\n', '')
    code = re.sub(r'\bBOOL Wh_ModInit\(\)', 'BOOL Init()', code)
    code = re.sub(r'\bvoid Wh_ModAfterInit\(\)', 'void AfterInit()', code)
    code = re.sub(r'\bvoid Wh_ModSettingsChanged\(\)', 'void SettingsChanged()', code)
    code = re.sub(r'\bvoid Wh_ModUninit\(\)', 'void Uninit()', code)
    if re.search(r'\bWh_Mod\w+\(', code):
        raise SystemExit('%s: callback Windhawk non convertito' % ns)
    code = re.sub(r'Wh_Get(Int|String)Setting\(L"', lambda m: 'Wh_Get%sSetting(L"%s.' % (m.group(1), group), code)
    return 'namespace %s {\n%s\n}  // namespace %s\n' % (ns, code.strip('\n'), ns)


def part_settings(text, group, title):
    body, _ = block(text, 'WindhawkModSettings')
    # The taskbar part starts off: on a full taskbar its text would sit on the buttons (CPU and RAM are on the clock).
    on = 'false' if group == 'barra' else 'true'
    lines = ['- %s:' % group, '  - attivo: %s' % on, '    $name: Attiva questa parte']
    lines += ['  ' + l if l.strip() else l for l in body.rstrip('\n').split('\n')]
    lines.append('  $name: %s' % title)
    return '\n'.join(lines)


def main():
    settings, codes, includes = [], [], set()
    has = {}   # namespace -> callbacks it defines
    for f, ns, group, proc, title in PARTS:
        text = (MODS / f).read_text(encoding='utf-8')
        includes.update(re.findall(r'^#include (.*)$', text, re.M))
        settings.append(part_settings(text, group, title))
        codes.append(part_code(text, ns, group))
        has[ns] = {fn for fn in ('AfterInit', 'Uninit') if re.search(r'\bvoid %s\(\)' % fn, codes[-1])}
    includes.discard('<windhawk_utils.h>')
    plain = sorted(i for i in includes if not i.startswith('<winrt/'))
    winrt = sorted(i for i in includes if i.startswith('<winrt/'))
    inc = '#include <windhawk_utils.h>\n\n' + '\n'.join('#include %s' % i for i in plain) + '\n'
    if winrt:   # winbase.h defines GetCurrentTime() as a macro, which breaks the XAML headers
        inc += '\n#undef GetCurrentTime\n' + '\n'.join('#include %s' % i for i in winrt) + '\n'

    def calls(proc, fn):
        return ''.join('        if (On(L"%s")) %s::%s();\n' % (g, ns, fn) for _, ns, g, p, _ in PARTS if p == proc)

    init = []
    for proc in ('dwm', 'explorer'):
        lines = ''
        for _, ns, g, p, _ in PARTS:
            if p == proc:
                lines += ('        if (On(L"%s")) {\n            if (%s::Init()) g_running[%d] = true;\n'
                          '            else Wh_Log(L"%s: non avviata");\n        }\n') % (g, ns, [x[1] for x in PARTS].index(ns), ns)
        init.append(lines)
    after = ''.join('    if (g_running[%d]) %s::AfterInit();\n' % (i, p[1]) for i, p in enumerate(PARTS) if 'AfterInit' in has[p[1]])
    uninit = ''.join('    if (g_running[%d]) %s::Uninit();\n' % (i, p[1]) for i, p in reversed(list(enumerate(PARTS))) if 'Uninit' in has[p[1]])

    out = '''// ==WindhawkMod==
// @id              ogd-completo
// @name            OGD Completo
// @description     Il pacchetto #OGD in un mod solo: finestre, dischi, barra, orologio sul desktop, volume e stile Windows 10
// @version         1.0.0.0-beta
// @author          #OGD Productions
// @github          https://github.com/OldGamerDarthyTv
// @homepage        https://github.com/OldGamerDarthyTv/OGD-RetroShell
// @include         dwm.exe
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -luser32 -lshell32 -lgdiplus -ladvapi32 -lole32 -loleaut32 -lruntimeobject
// @license         GPL-3.0-or-later
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# OGD Completo

Il pacchetto mod #OGD di **OGD RetroShell** in un solo mod. Ogni parte ha il
suo interruttore **Attiva questa parte** nelle impostazioni:

| Parte | Dove lavora | Cosa fa |
|---|---|---|
| Finestre | dwm.exe | Angoli squadrati e bordo oro (o grigio, invisibile, personalizzato) |
| Proprieta dei dischi | explorer.exe | Quadrante #OGD a tacche con la percentuale, colori a semaforo |
| Barra | explorer.exe (solo il processo della barra) | CPU, RAM e spazio dei dischi sulla barra |
| Orologio sul desktop | explorer.exe (solo il processo della barra) | Ora, data in italiano, CPU, RAM, spazio dei dischi |
| Volume | explorer.exe (solo il processo della barra) | Icona del volume a quadrante: rotellina, clic = mixer, clic destro = muto |
| Stile | explorer.exe (solo il processo della barra) | Motore di stile OGD: barra in stile Windows 10, senza altri mod (non usarlo con Windows 11 Taskbar Styler) |

**Finestre** funziona solo se in Windhawk, *Impostazioni > Avanzate*, e attivo
l'inserimento nei processi critici di sistema (dwm.exe e uno di questi).

Prima di attivarlo spegni i mod che fanno le stesse cose: Disk Pie Chart,
Mond Desktop Clock, Taskbar System Info, Invisible Window Borders,
Win10 Colored Borders.

Cambiare un'impostazione ricarica il mod: l'effetto e immediato.

Generato da `Tools/Windhawk/Unisci-Mod.py` partendo dai sei mod singoli in
`Windhawk/mods/`: correggi quelli e rigenera, non questo file.

## Funziona al meglio con OGD RetroShell installato
Questo mod e una parte del tema #OGD: da solo cambia barra, orologio, dischi e
volume, ma il tema completo (icone #OGD, sfondi #OGD, tema piatto, Start ed
Esplora file in stile Windows 10) si ha solo con **tutta l'app OGD RetroShell
installata**, cioe con il suo **setup**. Il setup si scarica dalla pagina
*Releases* del progetto su GitHub:
[github.com/OldGamerDarthyTv/OGD-RetroShell/releases](https://github.com/OldGamerDarthyTv/OGD-RetroShell/releases)

## Link
- Autore: **OldGamerDarthy - #OGD Productions** - [github.com/OldGamerDarthyTv](https://github.com/OldGamerDarthyTv)
- Progetto **OGD RetroShell**: [github.com/OldGamerDarthyTv/OGD-RetroShell](https://github.com/OldGamerDarthyTv/OGD-RetroShell)

## Crediti
Vedi i sei mod singoli: disable-rounded-corners, window-border-customizer
(Lockframe, MIT), Disk Pie Chart (aubymori, MIT), Mond Desktop Clock
(Elmidin Mahmud, MIT), Taskbar System Info (GPL-3.0). Codice #OGD Productions,
GPL-3.0-or-later.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
''' + '\n'.join(settings) + '''
*/
// ==/WindhawkModSettings==

// Generated by Tools/Windhawk/Unisci-Mod.py: edit the single mods in Windhawk/mods and regenerate.

''' + inc + '''
using namespace Gdiplus;

''' + '\n'.join(codes) + '''
// ---------------- dispatcher ----------------

static bool g_running[%d];

static bool On(PCWSTR group) {
    return Wh_GetIntSetting(L"%%s.attivo", group) != 0;
}

static bool IsProcess(PCWSTR exe) {
    WCHAR path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n || n == MAX_PATH) return false;
    PCWSTR name = wcsrchr(path, L'\\\\');
    return _wcsicmp(name ? name + 1 : path, exe) == 0;
}

BOOL Wh_ModInit() {
    if (IsProcess(L"dwm.exe")) {
''' % len(PARTS) + init[0] + '''    } else if (IsProcess(L"explorer.exe")) {
''' + init[1] + '''    }
    return TRUE;
}

void Wh_ModAfterInit() {
''' + after + '''}

// Any change (a switch or an option) reloads the mod, so the parts start and stop cleanly.
BOOL Wh_ModSettingsChanged(BOOL* bReload) {
    *bReload = TRUE;
    return TRUE;
}

void Wh_ModUninit() {
''' + uninit + '''}
'''
    OUT.write_text(out, encoding='utf-8', newline='\n')
    print('scritto %s (%d righe)' % (OUT, out.count('\n')))
    # 2.0.0.0: the app installs OGD Completo in Windhawk by itself (Patch\WindhawkTheme.ps1): the same file goes in the setup.
    (ROOT / 'Patch' / 'Assets' / 'Windhawk' / 'ogd-completo.wh.cpp').write_text(out, encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
