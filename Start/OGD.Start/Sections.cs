// OGD Modern Retro Theme - OGD Start: the user's own choices for the sections of the menu (2.0.1.11).
// "Aggiungi app" (tick what belongs to a section) and the scan for game clients (Steam, Battle.net, GOG...).
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using Microsoft.Win32;

namespace OGD.Start
{
    /// <summary>Programs added by hand or by the scan, that Windows does not list.</summary>
    internal static class AddedApps
    {
        static readonly string file = Path.Combine(Paths.StartData, "programmi-aggiunti.json");
        public static List<string> Load() { try { return File.Exists(file) ? JsonSerializer.Deserialize<List<string>>(File.ReadAllText(file)) ?? new() : new(); } catch { return new(); } }
        public static void Add(string exe)
        {
            var l = Load();
            if (l.Contains(exe, StringComparer.OrdinalIgnoreCase)) return;
            l.Add(exe);
            try { Directory.CreateDirectory(Paths.StartData); File.WriteAllText(file, JsonSerializer.Serialize(l)); } catch (Exception ex) { Log.Write("programma non aggiunto: " + ex.Message); }
        }
        public static AppEntry Entry(string exe, string name = null)
        {
            if (string.IsNullOrWhiteSpace(name)) try { var v = FileVersionInfo.GetVersionInfo(exe); name = !string.IsNullOrWhiteSpace(v.ProductName) ? v.ProductName : v.FileDescription; } catch { }
            if (string.IsNullOrWhiteSpace(name)) name = Path.GetFileNameWithoutExtension(exe);
            return new AppEntry { Name = name.Trim(), Id = exe, IsFile = true, Target = exe, Extra = Path.GetFileNameWithoutExtension(exe) };
        }
    }

    internal static class GameClients
    {
        // Name, program files, start of the Store id.
        static readonly (string name, string[] exes, string store)[] Known =
        {
            ("Steam", new[] { "steam.exe" }, null),
            ("Battle.net", new[] { "Battle.net.exe", "Battle.net Launcher.exe" }, null),
            ("GOG Galaxy", new[] { "GalaxyClient.exe" }, null),
            ("Epic Games Launcher", new[] { "EpicGamesLauncher.exe" }, null),
            ("EA app", new[] { "EADesktop.exe", "EALauncher.exe" }, null),
            ("EA", new[] { "EADesktop.exe" }, null),
            ("Origin", new[] { "Origin.exe" }, null),
            ("Ubisoft Connect", new[] { "UbisoftConnect.exe", "upc.exe" }, null),
            ("Rockstar Games Launcher", Array.Empty<string>(), null),
            ("Riot Client", new[] { "RiotClientServices.exe" }, null),
            ("Xbox", Array.Empty<string>(), "Microsoft.GamingApp_"),
            ("Amazon Games", new[] { "Amazon Games.exe" }, null),
            ("itch", new[] { "itch.exe" }, null),
            ("Playnite", new[] { "Playnite.DesktopApp.exe" }, null),
            ("Heroic Games Launcher", new[] { "Heroic.exe" }, null),
            ("Heroic", new[] { "Heroic.exe" }, null),
            ("Minecraft Launcher", new[] { "MinecraftLauncher.exe" }, "Microsoft.4297127D64EC6_"),
            ("Wargaming.net Game Center", new[] { "wgc.exe" }, null),
            ("Humble App", new[] { "Humble App.exe" }, null),
            ("Legacy Games Launcher", new[] { "Legacy Games Launcher.exe" }, null),
            ("Bethesda.net Launcher", new[] { "BethesdaNetLauncher.exe" }, null),
        };

        /// <summary>The client itself, not one of its games: a shortcut "steam.exe -applaunch 440" is a game.</summary>
        internal static bool Is(AppEntry a)
        {
            if (a.Hidden) return false;
            string n = Finder.Norm(a.Name), exe = "";
            try { exe = Path.GetFileName(a.Target); } catch { }
            return Known.Any(k => (k.store != null && a.Id.StartsWith(k.store, StringComparison.OrdinalIgnoreCase))
                || (n == Finder.Norm(k.name) && !(k.store != null && a.IsStoreApp))
                || (a.Arguments.Length == 0 && k.exes.Contains(exe, StringComparer.OrdinalIgnoreCase)));
        }

        /// <summary>Clients that are installed but have no shortcut anywhere: from the list of installed programs.</summary>
        static IEnumerable<string> Unlisted(List<AppEntry> listed)
        {
            foreach (var (hive, view) in new[] { (RegistryHive.LocalMachine, RegistryView.Registry64), (RegistryHive.LocalMachine, RegistryView.Registry32), (RegistryHive.CurrentUser, RegistryView.Default) })
            {
                using var root = RegistryKey.OpenBaseKey(hive, view);
                using var list = root.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall");
                foreach (var id in list?.GetSubKeyNames() ?? Array.Empty<string>())
                {
                    using var k = list.OpenSubKey(id);
                    string name = Finder.Norm(k?.GetValue("DisplayName") as string);
                    if (name.Length == 0) continue;
                    string where = ((k.GetValue("InstallLocation") as string) ?? "").Trim('"', ' '), icon = ((k.GetValue("DisplayIcon") as string) ?? "").Split(',')[0].Trim('"', ' ');
                    foreach (var c in Known.Where(c => name == Finder.Norm(c.name) || name.StartsWith(Finder.Norm(c.name) + " ")))
                    {
                        string exe = c.exes.Select(e => { try { return Path.Combine(where, e); } catch { return ""; } }).Append(c.exes.Contains(Path.GetFileName(icon), StringComparer.OrdinalIgnoreCase) ? icon : "")
                            .FirstOrDefault(p => Path.IsPathFullyQualified(p) && File.Exists(p));
                        if (exe != null && !listed.Any(a => c.exes.Contains(Path.GetFileName(a.Target), StringComparer.OrdinalIgnoreCase))) yield return exe;
                    }
                }
            }
        }

        /// <summary>Puts every client found in "Client giochi"; returns how many. The menu's list must be loaded.</summary>
        public static int Scan()
        {
            var found = AppCatalog.Apps.Where(Is).ToList();
            try
            {
                foreach (var exe in Unlisted(found).Distinct(StringComparer.OrdinalIgnoreCase).ToList())
                {
                    AddedApps.Add(exe);
                    found.Add(AppCatalog.Insert(AddedApps.Entry(exe)));
                }
            }
            catch (Exception ex) { Log.Write("scansione dei client: " + ex.Message); }
            AppCatalog.Move(found, Categories.Clients);
            Log.Write("client giochi trovati: " + (found.Count == 0 ? "nessuno" : string.Join(", ", found.Select(a => a.Name))));
            return found.Count;
        }
    }

    /// <summary>"Aggiungi app": every program with a tick; ticked = in this section.</summary>
    internal sealed class PickerWindow : Window
    {
        readonly Theme th = Theme.Current();
        readonly string key;
        readonly List<(AppEntry app, CheckBox box)> all = new();
        readonly StackPanel list = new();

        public PickerWindow(string section)
        {
            key = section;
            Title = Categories.Title(key) + " - " + L.T("Aggiungi app", "Add apps");
            Width = 520; Height = 640; MinWidth = 400; MinHeight = 360; WindowStartupLocation = WindowStartupLocation.CenterScreen;
            FontFamily = new FontFamily("Segoe UI"); FontSize = 13; UseLayoutRounding = true;
            Background = th.Skin == Skin.Win8 ? th.Panel : th.Back; Foreground = th.Text;
            SourceInitialized += (_, _) => Dwm.Flat(this, th.Dark, th.TwoColumns);
            KeyDown += (_, e) => { if (e.Key == Key.Escape) Close(); };

            var root = new DockPanel { Margin = new Thickness(16) };
            var head = new TextBlock { Text = L.T("Spunta le app da mostrare in \"", "Tick the apps to show in \"") + Categories.Title(key) + L.T("\", togli la spunta a quelle da levare.", "\", untick the ones to take out."), TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 0, 0, 10) };
            DockPanel.SetDock(head, Dock.Top); root.Children.Add(head);
            var find = new TextBox { Height = 30, VerticalContentAlignment = VerticalAlignment.Center, Padding = new Thickness(6, 0, 6, 0), Background = th.Input, Foreground = th.Text, CaretBrush = th.Text, BorderBrush = th.Border, Margin = new Thickness(0, 0, 0, 8), ToolTip = L.T("Cerca", "Search") };
            find.TextChanged += (_, _) => { foreach (var (a, b) in all) b.Visibility = find.Text.Trim().Length == 0 || Finder.Score(find.Text, a.Name, a.Extra) > 0 ? Visibility.Visible : Visibility.Collapsed; };
            DockPanel.SetDock(find, Dock.Top); root.Children.Add(find);

            var foot = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 12, 0, 0) };
            Button B(string text, Action act, bool main = false)
            {
                var b = new Button { Content = text, MinWidth = 90, Height = 32, Margin = new Thickness(8, 0, 0, 0), Padding = new Thickness(12, 0, 12, 0), Background = main ? th.Accent : th.Tile, Foreground = main ? th.AccentText : th.Text, BorderBrush = th.Border };
                b.Click += (_, _) => act(); foot.Children.Add(b); return b;
            }
            B(L.T("Altro programma...", "Other program..."), Browse);
            B(L.T("Salva", "Save"), Save, true).IsDefault = true;
            B(L.T("Annulla", "Cancel"), Close);
            DockPanel.SetDock(foot, Dock.Bottom); root.Children.Add(foot);
            root.Children.Add(new ScrollViewer { Content = list, VerticalScrollBarVisibility = ScrollBarVisibility.Auto });
            Content = root;
            foreach (var a in AppCatalog.Apps.OrderBy(a => a.Category == key ? 0 : 1).ThenBy(a => a.Name, StringComparer.CurrentCultureIgnoreCase)) Row(a, a.Category == key);
            Loaded += (_, _) => find.Focus();
        }

        CheckBox Row(AppEntry a, bool on, int at = -1)
        {
            var sp = new StackPanel { Orientation = Orientation.Horizontal };
            sp.Children.Add(new Image { Source = a.Icon, Width = 20, Height = 20, Margin = new Thickness(4, 0, 8, 0) });
            sp.Children.Add(new TextBlock { Text = a.Name, Foreground = th.Text, VerticalAlignment = VerticalAlignment.Center });
            var b = new CheckBox { Content = sp, IsChecked = on, Foreground = th.Text, VerticalContentAlignment = VerticalAlignment.Center, Margin = new Thickness(2, 3, 2, 3), ToolTip = Categories.Title(a.Category ?? "Altro") };
            all.Add((a, b)); list.Children.Insert(at < 0 ? list.Children.Count : at, b);
            return b;
        }

        void Browse()
        {
            var d = new OpenFileDialog { Filter = L.T("Programmi", "Programs") + "|*.exe", CheckFileExists = true };
            if (d.ShowDialog(this) != true) return;
            var known = all.FirstOrDefault(t => t.app.Target.Equals(d.FileName, StringComparison.OrdinalIgnoreCase) && t.app.Arguments.Length == 0);
            if (known.box != null) { known.box.IsChecked = true; known.box.BringIntoView(); return; }
            var a = AddedApps.Entry(d.FileName); a.Icon = ShellIcons.Get(a.ShellPath, 48);
            Row(a, true, 0).BringIntoView();
        }

        internal void Save()
        {
            foreach (var (a, b) in all.ToList())
            {
                if (b.IsChecked == true && !AppCatalog.All.Contains(a)) { AddedApps.Add(a.Id); AppCatalog.Insert(a); }
            }
            AppCatalog.Move(all.Where(t => t.box.IsChecked == true && t.app.Category != key).Select(t => t.app).ToList(), key);
            // Taken out: back to the section it had by itself, or "Altro".
            foreach (var g in all.Where(t => t.box.IsChecked != true && t.app.Category == key).Select(t => t.app).ToList().GroupBy(a => { string s = Categories.Guess(a.Name, a.Id); return s == key ? "Altro" : s; }))
                AppCatalog.Move(g.ToList(), g.Key);
            Close();
            AppCatalog.Changed?.Invoke();
        }
        internal void TickForTest(string id, bool on) => all.First(t => t.app.Id == id).box.IsChecked = on;
    }
}
