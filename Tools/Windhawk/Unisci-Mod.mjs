// Builds Windhawk/ogd-completo.wh.cpp: the #OGD mods in one file ("OGD Modern Retro Theme", id ogd-completo).
// 2.0.1.3: Node instead of Python (Node is needed by the app anyway). The fixed text is in ogd-completo.modello.cpp.
//
// Each mod's code goes in its own namespace; its settings become a group (finestre.angoli, dischi.stile, ...)
// with an "attivo" switch; a dispatcher runs in each process only the parts that belong there:
//   dwm.exe      -> Finestre
//   explorer.exe -> Dischi, Barra, Desktop, Volume, Stile, Menu, Spazio
// Changing any setting reloads the whole mod (Wh_ModSettingsChanged with bReload), so the switches apply at once.
//
// Usage: node Tools/Windhawk/Unisci-Mod.mjs   (from anywhere)
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(HERE, '..', '..');
const read = (f) => fs.readFileSync(f, 'utf8').replace(/\r\n/g, '\n');

// [file, namespace, settings group, process, group title]
const PARTS = [
  ['ogd-finestre.wh.cpp', 'Finestre', 'finestre', 'dwm', 'Finestre (angoli e bordi, in dwm.exe)'],
  ['ogd-dischi.wh.cpp', 'Dischi', 'dischi', 'explorer', 'Proprieta dei dischi (grafico #OGD)'],
  ['ogd-barra.wh.cpp', 'Barra', 'barra', 'explorer', 'Barra delle applicazioni (CPU, RAM, dischi)'],
  ['ogd-desktop.wh.cpp', 'Desktop', 'desktop', 'explorer', 'Orologio sul desktop'],
  ['ogd-volume.wh.cpp', 'Volume', 'volume', 'explorer', 'Icona del volume nella barra'],
  ['ogd-stile.wh.cpp', 'Stile', 'stile', 'explorer', 'Stile della barra nel tema scelto (motore OGD)'],
  // 2.0.0.8: what the old OGD Modern Retro Theme DLL (C:\Windows\dxgi.dll) did, now without a DLL in Windows.
  ['ogd-menu.wh.cpp', 'Menu', 'menu', 'explorer', 'Menu ed Esplora file (finestre piatte, menu classico, barra multifunzione)'],
  ['ogd-spazio.wh.cpp', 'Spazio', 'spazio', 'explorer', 'Spazio del disco nelle finestre di Esplora file (in basso a destra)'],
];

function block(text, name) {
  const m = new RegExp(`// ==${name}==\\n/\\*\\n([\\s\\S]*?)\\*/\\n// ==/${name}==`).exec(text);
  if (!m) throw new Error(`blocco ${name} mancante`);
  return { body: m[1], end: m.index + m[0].length };
}

function partCode(text, ns, group) {
  let code = text.slice(block(text, 'WindhawkModSettings').end);
  // The tool-mod launcher of ogd-desktop is not needed: in the single file the clock runs in explorer.
  const cut = code.indexOf('// Windhawk tool mod implementation');
  if (cut >= 0) {
    const bar = code.slice(0, cut).lastIndexOf('////');
    code = code.slice(0, code.slice(0, bar).lastIndexOf('\n') + 1);
    code = code.replaceAll('WhTool_ModInit', 'Init').replaceAll('WhTool_ModSettingsChanged', 'SettingsChanged').replaceAll('WhTool_ModUninit', 'Uninit');
  }
  code = code.replace(/^#include .*\n/gm, '').replaceAll('using namespace Gdiplus;\n', '')
    .replace(/\bBOOL Wh_ModInit\(\)/g, 'BOOL Init()').replace(/\bvoid Wh_ModAfterInit\(\)/g, 'void AfterInit()')
    .replace(/\bvoid Wh_ModSettingsChanged\(\)/g, 'void SettingsChanged()').replace(/\bvoid Wh_ModUninit\(\)/g, 'void Uninit()');
  if (/\bWh_Mod\w+\(/.test(code)) throw new Error(`${ns}: callback Windhawk non convertito`);
  code = code.replace(/Wh_Get(Int|String)Setting\(L"/g, (_, k) => `Wh_Get${k}Setting(L"${group}.`);
  return `namespace ${ns} {\n${code.replace(/^\n+|\n+$/g, '')}\n}  // namespace ${ns}\n`;
}

// The "tema" setting is the same in every part that has it: in the single file it is one, on top, outside the groups
// (the code reads it through kThemeSetting, which gets no group prefix).
const TEMA = /^- tema:[\s\S]*?(?=^- )/m;

function partSettings(text, group, title) {
  const body = block(text, 'WindhawkModSettings').body.replace(TEMA, '');
  // The taskbar part starts off: on a full taskbar its text would sit on the buttons (CPU and RAM are on the clock).
  const on = group === 'barra' ? 'false' : 'true';
  return [`- ${group}:`, `  - attivo: ${on}`, '    $name: Attiva questa parte',
    ...body.replace(/\n+$/, '').split('\n').map((l) => (l.trim() ? '  ' + l : l)), `  $name: ${title}`].join('\n');
}

const texts = PARTS.map(([f]) => read(path.join(ROOT, 'Windhawk', 'mods', f)));
const temas = new Set(texts.map((t) => TEMA.exec(block(t, 'WindhawkModSettings').body)?.[0]).filter(Boolean));
if (temas.size !== 1) throw new Error('l\'impostazione "tema" deve essere uguale nelle parti che la usano');
const settings = [[...temas][0].replace(/\n+$/, '')], codes = [], has = [], includes = new Set();
PARTS.forEach(([, ns, group, , title], i) => {
  for (const m of texts[i].matchAll(/^#include (.*)$/gm)) includes.add(m[1]);
  settings.push(partSettings(texts[i], group, title));
  codes.push(partCode(texts[i], ns, group));
  has.push({ AfterInit: /\bvoid AfterInit\(\)/.test(codes[i]), Uninit: /\bvoid Uninit\(\)/.test(codes[i]) });
});
includes.delete('<windhawk_utils.h>');
const sorted = [...includes].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
const inc1 = sorted.filter((i) => !i.startsWith('<winrt/')), inc2 = sorted.filter((i) => i.startsWith('<winrt/'));
let inc = '#include <windhawk_utils.h>\n\n' + inc1.map((i) => `#include ${i}`).join('\n') + '\n';
// winbase.h defines GetCurrentTime() as a macro, which breaks the XAML headers
if (inc2.length) inc += '\n#undef GetCurrentTime\n' + inc2.map((i) => `#include ${i}`).join('\n') + '\n';

const init = (proc) => PARTS.map(([, ns, g, p], i) => (p !== proc ? '' :
  `        if (On(L"${g}")) {\n            if (${ns}::Init()) g_running[${i}] = true;\n            else Wh_Log(L"${ns}: non avviata");\n        }\n`)).join('');
const call = (fn, list) => list.map((i) => (has[i][fn] ? `    if (g_running[${i}]) ${PARTS[i][1]}::${fn}();\n` : '')).join('');
const order = PARTS.map((_, i) => i);
const fill = { SETTINGS: settings.join('\n'), INCLUDES: inc, CODES: codes.join('\n'), COUNT: String(PARTS.length), INIT_DWM: init('dwm'),
  INIT_EXPLORER: init('explorer'), AFTER: call('AfterInit', order), UNINIT: call('Uninit', [...order].reverse()) };
const out = read(path.join(HERE, 'ogd-completo.modello.cpp')).replace(/\{\{([A-Z_]+)\}\}/g, (_, k) => {
  if (!(k in fill)) throw new Error('segnaposto sconosciuto: ' + k);
  return fill[k];
});
// 22/12/2026: a version change once turned "#5B89B0@0" into "#5B89B02.0.1.0": every colour of a gradient needs @<0..1>.
for (const m of out.matchAll(/=grad ([^;"]+)/g))
  for (const part of m[1].trim().split(/\s+/)) if (!/^#[0-9A-F]{6}@(0(\.\d+)?|1)$/.test(part)) throw new Error('sfumatura non valida: ' + m[1]);
// 2.0.0.0: the app installs the mod in Windhawk by itself (Patch\WindhawkTheme.ps1): the same file goes in the setup.
for (const f of [path.join(ROOT, 'Windhawk', 'ogd-completo.wh.cpp'), path.join(ROOT, 'Patch', 'Assets', 'Windhawk', 'ogd-completo.wh.cpp')]) fs.writeFileSync(f, out);
console.log(`scritto ogd-completo.wh.cpp (${out.split('\n').length - 1} righe, ${PARTS.length} parti)`);
