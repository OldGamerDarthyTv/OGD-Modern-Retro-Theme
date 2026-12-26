// OGD Modern Retro Theme - Electron main process: the one app (patch + #OGD Retro Debloater), engine in C#.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
'use strict';
const { app, BrowserWindow, ipcMain, shell, Menu, dialog } = require('electron');
const { spawn } = require('child_process');
const path = require('path');
const fs = require('fs');

app.setAppUserModelId('it.ogdproductions.retroshell');
Menu.setApplicationMenu(null);
if (!app.requestSingleInstanceLock()) { app.quit(); }

// Engine: next to the app when packaged (resources\engine), App\engine during development.
function enginePath() {
  const packaged = path.join(process.resourcesPath || '', 'engine', 'OGD-RetroShell-Engine.exe');
  if (app.isPackaged && fs.existsSync(packaged)) return packaged;
  return path.join(__dirname, 'engine', 'OGD-RetroShell-Engine.exe');
}

// Preferences shared with OGD Start: %LOCALAPPDATA%\OGD\RetroShell\launcher.json (Language, AppTheme).
const prefFile = path.join(process.env.LOCALAPPDATA || '', 'OGD', 'RetroShell', 'launcher.json');
function readPrefs() {
  let j = {};
  try { j = JSON.parse(fs.readFileSync(prefFile, 'utf8').replace(/^\uFEFF/, '')); } catch { /* first start */ }
  if (!j.Language) j.Language = (app.getLocale() || 'it').toLowerCase().startsWith('it') ? 'it' : 'en';
  if (!j.AppTheme) j.AppTheme = 'Dark';
  return j;
}
function writePrefs(p) {
  try { fs.mkdirSync(path.dirname(prefFile), { recursive: true }); fs.writeFileSync(prefFile, JSON.stringify({ ...readPrefs(), ...p }, null, 2)); } catch { /* not fatal */ }
}

let win = null, splash = null, working = 0, closeAsked = false;
// 1.7.3.0: the full version text (e.g. "2.0.1.10 DEV") comes from the VERSIONE file through Build-All
// (-c.extraMetadata.ogdVersionText); without it, the numeric version of package.json.
function versionText() {
  try { const t = require('./package.json').ogdVersionText; if (t) return String(t); } catch { /* not fatal */ }
  return app.getVersion();
}
function createWindows() {
  const dark = readPrefs().AppTheme !== 'Light';
  splash = new BrowserWindow({ width: 460, height: 300, frame: false, resizable: false, show: true, alwaysOnTop: true, center: true,
    backgroundColor: dark ? '#000000' : '#f5f2ea', skipTaskbar: true, webPreferences: { sandbox: true } });
  splash.loadFile(path.join(__dirname, 'renderer', 'splash.html'), { query: { v: versionText(), t: dark ? 'dark' : 'light' } });

  win = new BrowserWindow({
    width: 1280, height: 860, minWidth: 1040, minHeight: 680,
    frame: false, backgroundColor: dark ? '#0a0a0a' : '#f5f2ea', show: false,
    title: 'OGD Modern Retro Theme',
    icon: path.join(__dirname, 'renderer', 'assets', 'ogd-volto.png'),
    webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false, sandbox: true },
  });
  win.loadFile(path.join(__dirname, 'renderer', 'index.html'));
  win.once('ready-to-show', () => setTimeout(() => { win.show(); if (splash && !splash.isDestroyed()) splash.close(); splash = null; }, 1400));
  // 2.0.1.3: closing while something is being changed asks first. The engine goes on to its end anyway.
  win.on('close', (e) => {
    if (!working) return;
    e.preventDefault();
    if (closeAsked) return;
    closeAsked = true;
    const it = readPrefs().Language !== 'en';
    dialog.showMessageBox(win, {
      type: 'warning', noLink: true, defaultId: 0, cancelId: 0, title: 'OGD Modern Retro Theme',
      message: it ? 'Il lavoro non è ancora finito.' : 'The work is not finished yet.',
      detail: it ? 'Se chiudi adesso, le modifiche in corso continuano da sole fino alla fine, ma non vedrai se qualcosa non riesce.'
        : 'If you close now, the changes in progress go on by themselves to the end, but you will not see if something fails.',
      buttons: it ? ['Resta aperta', 'Chiudi lo stesso'] : ['Keep it open', 'Close anyway'],
    }).then(({ response }) => { closeAsked = false; if (response === 1 && win && !win.isDestroyed()) win.destroy(); });
  });
  // Links never open inside the app.
  win.webContents.setWindowOpenHandler(({ url }) => { if (/^(https:|ms-windows-store:)/.test(url)) shell.openExternal(url); return { action: 'deny' }; });
  win.webContents.on('will-navigate', (e) => e.preventDefault());
}

// Runs the engine; every JSON line it prints goes to the page as an event; resolves with { code, out, err }.
function runEngine(args, forward) {
  return new Promise((resolve) => {
    let out = '', err = '', buf = '';
    let p;
    try { p = spawn(enginePath(), args, { windowsHide: true }); }
    catch (e) { resolve({ code: -1, out: '', err: String(e) }); return; }
    p.stdout.setEncoding('utf8');
    p.stdout.on('data', (d) => {
      out += d; buf += d;
      let i;
      while ((i = buf.indexOf('\n')) >= 0) {
        const line = buf.slice(0, i).trim(); buf = buf.slice(i + 1);
        if (forward && line.startsWith('{') && win && !win.isDestroyed()) { try { win.webContents.send('engine:event', JSON.parse(line)); } catch { /* not JSON */ } }
      }
    });
    p.stderr.on('data', (d) => { err += d; });
    p.on('error', (e) => resolve({ code: -1, out, err: String(e) }));
    p.on('close', (code) => resolve({ code, out, err }));
    // 22/12/2026: 'close' waits for everyone who holds the output pipe, children left running included. The engine has
    // finished when it exits: two seconds are plenty for its last lines.
    p.on('exit', (code) => setTimeout(() => resolve({ code, out, err }), 2000));
  });
}
const lastEvent = (out, type) => out.split(/\r?\n/).filter((l) => l.startsWith('{')).map((l) => { try { return JSON.parse(l); } catch { return null; } }).filter((e) => e && e.type === type).pop();

ipcMain.handle('app:info', () => ({ version: app.getVersion(), versionText: versionText(), engine: fs.existsSync(enginePath()), prefs: readPrefs() }));
ipcMain.handle('prefs:set', (_e, p) => {
  writePrefs(p);
  if (p.AppTheme && win && !win.isDestroyed()) win.setBackgroundColor(p.AppTheme === 'Light' ? '#f5f2ea' : '#0a0a0a');
  return readPrefs();
});
// Generic engine call with live events (patch, debloater, measure...).
ipcMain.handle('engine:run', async (_e, args) => {
  // Reading the state of the PC changes nothing: closing is free meanwhile.
  const changes = !['patch-stato', 'stato'].includes(args[0]);
  if (changes) working++;
  try { const r = await runEngine(args, true); return { code: r.code, err: r.err.slice(0, 4000) }; } finally { if (changes) working--; }
});
// Engine call that returns one result event (state of the debloater, disclaimer, label...).
ipcMain.handle('engine:get', async (_e, args, type) => {
  const r = await runEngine(args, false);
  if (type === 'json') { try { return { ok: true, data: JSON.parse(r.out) }; } catch { return { ok: false, error: (r.err || r.out || 'motore non avviato').slice(0, 2000) }; } }
  const ev = lastEvent(r.out, type);
  return ev ? { ok: true, data: ev } : { ok: false, error: (r.err || r.out || 'motore non avviato').slice(0, 2000) };
});
// 2.0.1.3: the PowerShell limits are not lifted any more (every module is started with its own Bypass). Only the leftovers
// of an older version closed badly are put right.
ipcMain.handle('policy:check', async () => (await runEngine(['policy-controlla'], true)).code === 0);
ipcMain.handle('open:external', (_e, url) => { if (/^(https:|ms-windows-store:)/.test(url)) shell.openExternal(url); });
ipcMain.handle('open:path', (_e, which, p) => {
  const map = { debloater: path.join(process.env.ProgramData || 'C:\\ProgramData', 'OGD', 'RetroShell', 'Debloater') };
  const target = map[which] || p;
  if (target && fs.existsSync(target)) return shell.openPath(target);
  return 'not found';
});
// 2.0.1.7: the ticked debloater items, saved to a file and read back (on this PC or another one).
const choicesFilter = [{ name: 'OGD Retro Debloater', extensions: ['json'] }];
ipcMain.handle('choices:save', async (_e, text) => {
  const r = await dialog.showSaveDialog(win, { defaultPath: path.join(app.getPath('documents'), 'OGD-Debloater-scelte.json'), filters: choicesFilter });
  if (r.canceled || !r.filePath) return { canceled: true };
  try { fs.writeFileSync(r.filePath, String(text), 'utf8'); return { ok: true, file: r.filePath }; } catch (e) { return { ok: false, error: String(e.message || e) }; }
});
ipcMain.handle('choices:load', async () => {
  const r = await dialog.showOpenDialog(win, { properties: ['openFile'], filters: choicesFilter });
  if (r.canceled || !r.filePaths[0]) return { canceled: true };
  try {
    if (fs.statSync(r.filePaths[0]).size > 1024 * 1024) return { ok: false, error: 'file > 1 MB' };
    return { ok: true, text: fs.readFileSync(r.filePaths[0], 'utf8') };
  } catch (e) { return { ok: false, error: String(e.message || e) }; }
});
ipcMain.handle('win:ctl', (_e, what) => {
  if (!win) return;
  if (what === 'min') win.minimize();
  else if (what === 'max') { if (win.isMaximized()) win.unmaximize(); else win.maximize(); }
  else if (what === 'close') win.close();
  else if (what === 'quit') app.quit();
});

app.whenReady().then(createWindows);
app.on('second-instance', () => { if (win) { if (win.isMinimized()) win.restore(); win.focus(); } });
app.on('window-all-closed', () => app.quit());
