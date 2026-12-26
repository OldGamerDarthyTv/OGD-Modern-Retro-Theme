// OGD Modern Retro Theme - sets the version everywhere: node Tools/Imposta-Versione.mjs 2.0.1.3 DEV   (or BETA)
// One number for all, since 22/12/2026 (Luis): DEV = development branch, BETA = the public one. The mods get <number>-dev / -beta.
// History (changelogs, "2.0.0.8: ..." comments) is not touched. Afterwards: Unisci-Mod.mjs, Compila-Mod.ps1, Build-All.ps1.
// 2.0.1.3: Node instead of Python, and it works in a folder without Git too.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const num = process.argv[2] || '', kind = (process.argv[3] || '').toUpperCase();
if (!/^\d+(\.\d+){3}$/.test(num) || !['DEV', 'BETA'].includes(kind)) { console.error('uso: Imposta-Versione.mjs <a.b.c.d> <DEV|BETA>'); process.exit(1); }
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const old = fs.readFileSync(path.join(root, 'VERSIONE'), 'utf8').replace(/^\uFEFF/, '').trim();
const onum = old.split(/\s+/)[0];
const skip = ['Docs/', 'Patch/Assets/Windhawk/', 'Windhawk/ogd-completo.wh.cpp', 'Patch/Shell/shell-manifest.json', 'Tools/Imposta-Versione.mjs', 'Tools/CI/'];
// Build output and dependencies are not sources.
const skipDir = /^(\.git|node_modules|bin|obj|Rilasci|ci-out)$|^(App\/(dist|engine)|Patch\/(App|Start)|Shell\/build|Installer\/Output)$/;
const ext = /(\.(ps1|cs|csproj|cpp|rc|txt|md|js|mjs|iss|py|cmd)|VERSIONE)$/;
const files = [];
(function walk(d) {
  for (const e of fs.readdirSync(path.join(root, d), { withFileTypes: true })) {
    const rel = d ? d + '/' + e.name : e.name;
    if (e.isDirectory()) { if (!skipDir.test(e.name) && !skipDir.test(rel)) walk(rel); }
    else if (e.isFile() && ext.test(e.name) && !skip.some((s) => rel.startsWith(s))) files.push(rel);
  }
})('');
const done = [];
const strict = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true });
for (const f of files) {
  let s;
  try { s = strict.decode(fs.readFileSync(path.join(root, f))); } catch { continue; }   // not UTF-8
  let n = s.replaceAll(old, `${num} ${kind}`).replace(/^(\/\/ @version\s+)\S+/gm, (_, a) => `${a}${num}-${kind.toLowerCase()}`);
  if (/(\.(csproj|rc|iss)|CMakeLists\.txt)$/.test(f))
    n = n.split('\n').map((l) => (/^\s*(;|\/\/|#)\s*\d/.test(l) ? l : l.replaceAll(onum, num).replaceAll(onum.replaceAll('.', ','), num.replaceAll('.', ',')))).join('\n');
  if (n !== s) { fs.writeFileSync(path.join(root, f), n); done.push(f); }
}
console.log(`${old} -> ${num} ${kind}: ${done.length} file\n${done.map((d) => '  ' + d).join('\n')}`);
