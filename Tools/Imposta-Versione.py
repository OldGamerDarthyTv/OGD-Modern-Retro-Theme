# OGD Modern Retro Theme - sets the version everywhere: python -I Tools/Imposta-Versione.py 2.0.1.1 DEV   (or BETA)
# One number for all, since 22/12/2026 (Luis): DEV = development branch, BETA = the public one. The mods get <number>-dev / -beta.
# History (changelogs, "2.0.0.8: ..." comments) is not touched. Afterwards: Unisci-Mod.py, Compila-Mod.ps1, Build-All.ps1.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
import pathlib, re, subprocess, sys

num, kind = sys.argv[1], sys.argv[2].upper()
if not re.fullmatch(r'\d+(\.\d+){3}', num) or kind not in ('DEV', 'BETA'):
    raise SystemExit('uso: Imposta-Versione.py <a.b.c.d> <DEV|BETA>')
root = pathlib.Path(__file__).resolve().parents[1]
old = (root / 'VERSIONE').read_text(encoding='utf-8-sig').strip()
onum = old.split()[0]
skip = ('Docs/', 'Patch/Assets/Windhawk/', 'Windhawk/ogd-completo.wh.cpp', 'Patch/Shell/shell-manifest.json', 'Tools/Imposta-Versione.py', 'Tools/CI/')
files = subprocess.run(['git', '-C', str(root), 'ls-files', '-z'], capture_output=True).stdout.decode('utf-8').split('\0')
done = []
for f in filter(None, files):
    if f.startswith(skip) or not f.endswith(('.ps1', '.cs', '.csproj', '.cpp', '.rc', '.txt', '.md', '.js', '.iss', '.py', '.cmd', 'VERSIONE')):
        continue
    p = root / f
    raw = p.read_bytes()
    try:
        s = raw.decode('utf-8')
    except UnicodeDecodeError:
        continue
    n = s.replace(old, num + ' ' + kind)
    n = re.sub(r'(?m)^(// @version\s+)\S+', lambda m: m.group(1) + num + '-' + kind.lower(), n)
    if f.endswith(('.csproj', '.rc', '.iss', 'CMakeLists.txt')):
        n = '\n'.join(l if re.match(r'\s*(;|//|#)\s*\d', l) else l.replace(onum, num).replace(onum.replace('.', ','), num.replace('.', ',')) for l in n.split('\n'))
    if n != s:
        p.write_bytes(n.encode('utf-8'))
        done.append(f)
print('%s -> %s %s: %d file' % (old, num, kind, len(done)))
print('\n'.join('  ' + d for d in done))
