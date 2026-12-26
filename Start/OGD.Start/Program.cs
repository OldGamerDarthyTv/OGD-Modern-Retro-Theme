// OGD RetroShell - OGD Start: entry point.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
//   OGD-Start.exe                 resident Start menu (one instance; a second start just opens the menu)
//   OGD-Start.exe --mostra        open the menu now (starts the resident instance if needed)
//   OGD-Start.exe --impostazioni  open the "Impostazioni OGD" panel
//   OGD-Start.exe --proprieta     open "Proprietà del computer" (ComputerWindow.cs)
//   OGD-Start.exe --exit          close the resident instance (used by the patch's Rollback)
//   OGD-Start.exe --selftest <f>  headless check for CI: writes a JSON report to <f>
//   OGD-Start.exe --barre-dischi[-stop|-ripristina|-prova <dir>]  space bar on the drive icons (DriveBars.cs)
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Threading;
using System.Windows;

namespace OGD.Start
{
    internal static class Program
    {
        const string MutexName = @"Local\OGD.RetroShell.Start";
        const string ShowEvent = @"Local\OGD.RetroShell.Start.Show";
        const string ExitEvent = @"Local\OGD.RetroShell.Start.Exit";

        [STAThread]
        static int Main(string[] args)
        {
            L.Load();
            string a0 = args.Length > 0 ? args[0].ToLowerInvariant() : "";

            if (a0.StartsWith("--barre-dischi")) return DriveBars.Command(a0, args);
            if (a0 == "--selftest") return SelfTest(args.Length > 1 ? args[1] : Path.Combine(Path.GetTempPath(), "ogd-start-selftest.json"));

            if (a0 == "--exit")
            {
                if (EventWaitHandle.TryOpenExisting(ExitEvent, out var ev)) { ev.Set(); ev.Dispose(); }
                return 0;
            }

            if (a0 == "--proprieta" || a0 == "--properties")
            {
                var app = new Application { ShutdownMode = ShutdownMode.OnMainWindowClose };
                return app.Run(new ComputerWindow());
            }

            if (a0 == "--impostazioni" || a0 == "--settings")
            {
                var app = new Application { ShutdownMode = ShutdownMode.OnMainWindowClose };
                var w = new SettingsWindow();
                return app.Run(w);
            }

            // Resident Start menu: a single instance per user session.
            using var mutex = new Mutex(true, MutexName, out bool first);
            if (!first)
            {
                if (EventWaitHandle.TryOpenExisting(ShowEvent, out var ev)) { ev.Set(); ev.Dispose(); }
                return 0;
            }
            return RunResident(a0 == "--mostra" || a0 == "--show");
        }

        static int RunResident(bool showNow)
        {
            Log.Write("OGD Start avviato");
            var app = new Application { ShutdownMode = ShutdownMode.OnExplicitShutdown };
            StartWindow win = null;
            KeyboardHook hook = null;
            var show = new EventWaitHandle(false, EventResetMode.AutoReset, ShowEvent);
            var exit = new EventWaitHandle(false, EventResetMode.AutoReset, ExitEvent);

            void Toggle() => Prepare().Toggle();
            void Button() => Prepare().ToggleFromButton();
            StartWindow Prepare()
            {
                // A new window when the skin or the light/dark choice changed: simpler and safer than restyling in place.
                if (win != null && !win.IsCurrent) { win.Close(); win = null; }
                if (win == null) { win = new StartWindow(); if (AppCatalog.Apps.Count > 0) win.AppsLoaded(); }
                return win;
            }

            app.Startup += (_, _) =>
            {
                win = new StartWindow();
                StartWindow.SkinPicked += () => { if (win != null && win.IsVisible) win.Hide(); Toggle(); };
                AppCatalog.Refresh(() => app.Dispatcher.BeginInvoke(new Action(() => win?.AppsLoaded())));
                hook = new KeyboardHook(app.Dispatcher, Toggle, Button);
                if (showNow) Toggle();

                // Waits for "--mostra"/second start and "--exit" without polling.
                var waiter = new Thread(() =>
                {
                    var handles = new WaitHandle[] { show, exit };
                    while (true)
                    {
                        int i = WaitHandle.WaitAny(handles);
                        if (i == 0) app.Dispatcher.BeginInvoke(new Action(() => { if (win == null || !win.IsVisible) Button(); else win.Activate(); }));
                        else { app.Dispatcher.BeginInvoke(new Action(app.Shutdown)); return; }
                    }
                }) { IsBackground = true };
                waiter.Start();

                // New programs installed: refresh the list every time Windows changes the Start menu folders.
                WatchStartMenu(() => AppCatalog.Refresh(() => app.Dispatcher.BeginInvoke(new Action(() => win?.AppsLoaded()))));
            };
            app.Exit += (_, _) => { hook?.Dispose(); Log.Write("OGD Start chiuso"); };
            app.DispatcherUnhandledException += (_, e) => { Log.Write("errore: " + e.Exception); e.Handled = true; };
            return app.Run();
        }

        static readonly List<FileSystemWatcher> watchers = new();
        static Timer debounce;

        static void WatchStartMenu(Action changed)
        {
            foreach (var dir in new[]
            {
                Environment.GetFolderPath(Environment.SpecialFolder.StartMenu),
                Environment.GetFolderPath(Environment.SpecialFolder.CommonStartMenu),
                Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),
            })
            {
                try
                {
                    if (!Directory.Exists(dir)) continue;
                    var w = new FileSystemWatcher(dir, "*.lnk") { IncludeSubdirectories = true, EnableRaisingEvents = true };
                    FileSystemEventHandler h = (_, _) => { debounce?.Dispose(); debounce = new Timer(_ => changed(), null, 3000, Timeout.Infinite); };
                    w.Created += h; w.Deleted += h; w.Renamed += (s, e) => h(s, e);
                    watchers.Add(w);
                }
                catch (Exception ex) { Log.Write("cartella Start non osservata " + dir + ": " + ex.Message); }
            }
        }

        /// <summary>The menu closes at a click outside, and that same click on the Start button does not bring it back.
        /// With OGD_START_LIVE=1 (CI only) the click is a real one, on the real desktop.</summary>
        static bool ClosesOnClick(out string how)
        {
            static void Pump(int ms) { var f = new System.Windows.Threading.DispatcherFrame(); var t = new System.Windows.Threading.DispatcherTimer { Interval = TimeSpan.FromMilliseconds(ms) }; t.Tick += (_, _) => { t.Stop(); f.Continue = false; }; t.Start(); System.Windows.Threading.Dispatcher.PushFrame(f); }
            bool live = Environment.GetEnvironmentVariable("OGD_START_LIVE") == "1";
            if (!live)
            {
                ClickWatcher.Begin(System.Windows.Threading.Dispatcher.CurrentDispatcher, () => { });
                ClickWatcher.Pressed(true); bool inside = ClickWatcher.SameClickAsClose; ClickWatcher.Released();
                ClickWatcher.Pressed(false); ClickWatcher.Released(); bool same = ClickWatcher.SameClickAsClose;
                ClickWatcher.Pressed(true); bool next = ClickWatcher.SameClickAsClose; ClickWatcher.Released();
                ClickWatcher.End(); Pump(1300);
                how = $"dentro={inside} stesso clic={same} clic dopo={next}";
                return !inside && same && !next;
            }
            var w = new StartWindow(Theme.For(Skin.Win10)); w.AppsLoaded(); w.ShowNear(); Pump(800);
            bool shown = w.IsVisible;
            w.TypeForTest("a"); Pump(300);
            var inner = (FrameworkElement)w.Content; bool full = Math.Abs(inner.ActualHeight - w.ActualHeight) < 4 && Math.Abs(inner.ActualWidth - w.ActualWidth) < 4;
            string before = ClickWatcher.State;
            bool moved = SetCursorPos((int)w.Left + 60, (int)w.Top - 20)   /* above the menu: on the small CI screen it covers nearly everything */;
            mouse_event(2, 0, 0, 0, IntPtr.Zero); mouse_event(4, 0, 0, 0, IntPtr.Zero); Pump(300);
            string after = $"schermo={SystemParameters.PrimaryScreenWidth}x{SystemParameters.PrimaryScreenHeight} finestra={w.Left},{w.Top},{w.Width}x{w.Height} mouse spostato={moved} prima[{before}] dopo[{ClickWatcher.State}]";
            bool closed = !w.IsVisible;
            w.ToggleFromButton(); bool stays = !w.IsVisible;   // the Start button asks to open during the same click
            Pump(1200); w.ToggleFromButton(); Pump(300); bool again = w.IsVisible;
            w.ToggleFromButton(); bool closedAgain = !w.IsVisible;
            how = $"aperto={shown} riempie la finestra={full} chiuso dal clic={closed} resta chiuso={stays} si riapre={again} si richiude={closedAgain} | {after}";
            w.Close();
            return shown && full && closed && stays && again && closedAgain;
        }
        [System.Runtime.InteropServices.DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
        [System.Runtime.InteropServices.DllImport("user32.dll")] static extern void mouse_event(uint f, uint x, uint y, uint d, IntPtr e);

        /// <summary>Headless check for CI: catalog, categories, settings links, windows build.</summary>
        static int SelfTest(string outFile)
        {
            var r = new Dictionary<string, object>();
            int fails = 0;
            void Check(string name, bool ok, object detail = null) { r[name] = new { ok, detail }; if (!ok) fails++; }

            // Categories: whole-word rules.
            Check("cat_word", Categories.Guess("Microsoft Word", "Microsoft.Office.WINWORD.EXE.15") == "Produttivita", Categories.Guess("Microsoft Word", ""));
            Check("cat_password_not_word", Categories.Guess("Password Manager", "x") != "Produttivita", Categories.Guess("Password Manager", "x"));
            Check("cat_steam", Categories.Guess("Steam", "Valve.Steam") == "Giochi", Categories.Guess("Steam", "Valve.Steam"));
            Check("cat_vscode", Categories.Guess("Visual Studio Code", "Microsoft.VisualStudioCode") == "Sviluppo", Categories.Guess("Visual Studio Code", ""));
            Check("hidden_uninstall", Categories.IsHidden("Uninstall Foo"));

            // Search: every word in any order, no accents, initials, other names, one typing mistake.
            Check("find_words", Finder.Score("code visual", "Visual Studio Code") > 0);
            Check("find_initials", Finder.Score("vsc", "Visual Studio Code") > 0);
            Check("find_accents", Finder.Score("attivita", "Gestione attività") > 0);
            Check("find_other_name", Finder.Score("regedit", "Editor del Registro di sistema", "Registry Editor regedit") > 0);
            Check("find_typo", Finder.Near("discrod", "Discord") && !Finder.Near("steam", "Discord"));
            Check("find_nothing", Finder.Score("zzqx", "Steam") == 0);
            Check("find_order", Finder.Score("steam", "Steam") > Finder.Score("steam", "Steam Support Center") && Finder.Score("edge", "Microsoft Edge") > Finder.Score("edge", "Knowledge Base"));

            // Settings links: all present and well-formed.
            var pages = SettingsCatalog.Pages();
            var entries = pages.SelectMany(p => p.Items).ToList();
            Check("settings_pages", pages.Count >= 12, pages.Count);
            Check("settings_links", entries.All(e => !string.IsNullOrWhiteSpace(e.Target) && (e.Target.StartsWith("ms-settings:") || e.Target == SettingsEntry.Computer || e.Target.Contains('.'))),
                  entries.Where(e => string.IsNullOrWhiteSpace(e.Target)).Select(e => e.Title).ToArray());

            // Apps from shell:AppsFolder (real Windows only).
            var done = new ManualResetEventSlim();
            AppCatalog.Refresh(() => done.Set(), 24);
            bool loaded = done.Wait(TimeSpan.FromSeconds(60));
            Check("apps_loaded", loaded && AppCatalog.Apps.Count > 0, AppCatalog.Apps.Count);
            r["apps_by_category"] = AppCatalog.Apps.GroupBy(a => a.Category).ToDictionary(g => g.Key, g => g.Count());
            // Every entry of the Windows list must be found by its own name.
            Check("find_every_app", AppCatalog.All.All(a => Finder.Apps(a.Name).Contains(a)), AppCatalog.All.Where(a => !Finder.Apps(a.Name).Contains(a)).Select(a => a.Name).Take(10).ToArray());
            r["apps_all"] = AppCatalog.All.Count; r["apps_from_shortcuts"] = AppCatalog.All.Where(a => a.IsFile).Select(a => a.Name).ToArray();
            r["apps_with_icon"] = AppCatalog.Apps.Count(a => a.Icon != null);

            // Windows can be built (no show), light and dark.
            try
            {
                var app = new Application { ShutdownMode = ShutdownMode.OnExplicitShutdown };
                var s = new StartWindow(); s.AppsLoaded();
                var p = new SettingsWindow();
                Check("windows_built", s.Content != null && p.Content != null);
                // 1.7.2.0: the themed menus (power, user, app) are built from XAML only when opened: build them here.
                var look = s.MenuLookForTest();
                var cm = new System.Windows.Controls.ContextMenu();
                cm.Resources.MergedDictionaries.Add(look);
                cm.Items.Add(new System.Windows.Controls.MenuItem { Header = "x" });
                Check("menu_look", look[typeof(System.Windows.Controls.ContextMenu)] is Style && look[typeof(System.Windows.Controls.MenuItem)] is Style
                    && look[System.Windows.Controls.MenuItem.SeparatorStyleKey] is Style);
                s.Close(); p.Close();
                // The four skins: built, laid out and (with OGD_START_SHOTS) drawn to a PNG each. Nothing is shown.
                string shots = Environment.GetEnvironmentVariable("OGD_START_SHOTS");
                foreach (var (skin, id, _) in SkinChoice.All)
                {
                    var w = new StartWindow(Theme.For(skin)); w.AppsLoaded(); w.MenuLookForTest();
                    var root = (FrameworkElement)w.Content;
                    Check("search_" + id, AppCatalog.Apps.Count == 0 || w.SearchForTest(AppCatalog.Apps[0].Name) > 0);
                    root.Measure(new Size(w.Width, w.Height)); root.Arrange(new Rect(0, 0, w.Width, w.Height)); root.UpdateLayout();
                    Check("skin_" + id, root.ActualWidth > 0 && root.ActualHeight > 0);
                    void Shot(string name) => ShotOf(w, root, name);
                    void ShotOf(Window w, FrameworkElement root, string name)
                    {
                        if (string.IsNullOrEmpty(shots)) return;
                        root.InvalidateMeasure(); root.Measure(new Size(w.Width, w.Height)); root.Arrange(new Rect(0, 0, w.Width, w.Height)); root.UpdateLayout();
                        var v = new System.Windows.Media.DrawingVisual();
                        using (var dc = v.RenderOpen())
                        {
                            var rc = new Rect(0, 0, w.Width, w.Height);
                            dc.DrawRectangle(w.Background, null, rc);
                            dc.DrawRectangle(new System.Windows.Media.VisualBrush(root) { ViewboxUnits = System.Windows.Media.BrushMappingMode.Absolute, Viewbox = rc }, null, rc);
                        }
                        var bmp = new System.Windows.Media.Imaging.RenderTargetBitmap((int)w.Width, (int)w.Height, 96, 96, System.Windows.Media.PixelFormats.Pbgra32);
                        bmp.Render(v);
                        var enc = new System.Windows.Media.Imaging.PngBitmapEncoder(); enc.Frames.Add(System.Windows.Media.Imaging.BitmapFrame.Create(bmp));
                        Directory.CreateDirectory(shots);
                        using var fs = File.Create(Path.Combine(shots, "start-" + id + name + ".png")); enc.Save(fs);
                    }
                    Shot("");
                    // 2.0.1.6: "Proprietà del computer" in the same theme.
                    var c = new ComputerWindow(Theme.For(skin)); var keep = (w, root); root = (FrameworkElement)c.Content;
                    root.Measure(new Size(c.Width, c.Height)); root.Arrange(new Rect(0, 0, c.Width, c.Height)); root.UpdateLayout();
                    Check("computer_" + id, root.ActualWidth > 0 && ComputerWindow.LogoImage() != null && PcInfo.Windows().Length > 0 && PcInfo.Cpu().Length > 0);
                    root = keep.root; ShotOf(c, (FrameworkElement)c.Content, "-computer"); c.Close();
                    w.AllForTest(); Shot("-tutte");
                    w.TypeForTest("mod"); Shot("-cerca");
                    w.Close();
                }
                Check("closes", ClosesOnClick(out string how), how);
            }
            catch (Exception ex) { Check("windows_built", false, ex.Message); }

            r["fails"] = fails;
            r["version"] = typeof(Program).Assembly.GetName().Version?.ToString();
            try { File.WriteAllText(outFile, JsonSerializer.Serialize(r, new JsonSerializerOptions { WriteIndented = true })); } catch { }
            Console.WriteLine(JsonSerializer.Serialize(r));
            return fails == 0 ? 0 : 1;
        }
    }
}
