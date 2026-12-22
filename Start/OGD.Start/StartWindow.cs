// OGD RetroShell - OGD Start: the Start menu window (categories, search, all apps, user and power).
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using Microsoft.Win32;

namespace OGD.Start
{
    internal sealed class StartWindow : Window
    {
        readonly Theme th;
        /// <summary>The host recreates the window when the skin or the light/dark choice changes.</summary>
        public bool IsCurrent { get { var now = Theme.Current(); return now.Dark == th.Dark && now.Skin == th.Skin; } }
        /// <summary>A theme was picked in the menu: the host closes this window and opens the new one.</summary>
        public static event Action SkinPicked;
        readonly TextBox search = new();
        readonly TextBlock searchHint = new();
        readonly Button btnAll = new(), btnBack = new();
        readonly ComboBox cmbCategory = new();
        readonly ScrollViewer scroller = new();
        readonly TextBlock status = new();
        string currentCategory;   // null = category grid
        bool showAll;
        bool loading = true;

        public StartWindow() : this(Theme.Current()) { }

        internal StartWindow(Theme theme)
        {
            th = theme;
            Title = "OGD Start";
            WindowStyle = WindowStyle.None;
            ResizeMode = ResizeMode.NoResize;
            ShowInTaskbar = false;
            Topmost = true;
            Width = th.TwoColumns ? 600 : th.Skin == Skin.Win8 ? 700 : 540; Height = 640;
            UseLayoutRounding = true;
            SnapsToDevicePixels = true;
            FontFamily = new FontFamily("Segoe UI");
            FontSize = 13;
            Build();
            Deactivated += (_, _) => { if (IsVisible && !keepOpen) Hide(); };
            PreviewKeyDown += OnKey;
            SourceInitialized += (_, _) => Dwm.Flat(this, th.Dark, th.TwoColumns);
        }

        bool keepOpen;   // while a context menu is open

        // ------------------------------------------------------------------ layout
        void Build()
        {
            Background = th.Back;
            BorderBrush = th.Border;
            BorderThickness = new Thickness(1);
            Foreground = th.Text;

            // Rows: 0 top bar (XP), 1 search, 2 toolbar, 3 content, 4 search (Windows 7), 5 bottom bar.
            var root = new Grid();
            for (int i = 0; i < 3; i++) root.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
            root.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
            root.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
            root.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
            root.ColumnDefinitions.Add(new ColumnDefinition());
            if (th.TwoColumns)
            {
                root.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(220) });
                var side = SideColumn();
                Grid.SetColumn(side, 1); Grid.SetRow(side, 1); Grid.SetRowSpan(side, 4); root.Children.Add(side);
            }
            if (th.Skin == Skin.WinXP)
            {
                var head = new Border { Background = th.Foot, Height = 58, Padding = new Thickness(14, 0, 14, 0) };
                var hp = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
                hp.Children.Add(Avatar());
                hp.Children.Add(new TextBlock { Text = UserName(), FontSize = 17, FontWeight = FontWeights.SemiBold, Foreground = th.FootText, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(12, 0, 0, 0) });
                head.Child = hp;
                Grid.SetColumnSpan(head, 2); root.Children.Add(head);
            }

            // search box
            var sb = new Grid { Margin = new Thickness(22, 22, 22, 10) };
            var searchBorder = new Border { BorderBrush = th.Border, BorderThickness = new Thickness(1), Background = th.Input, Height = 34, CornerRadius = new CornerRadius(th.Radius) };
            var sg = new Grid();
            sg.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(34) });
            sg.ColumnDefinitions.Add(new ColumnDefinition());
            var glass = Glyph("", 14); glass.HorizontalAlignment = HorizontalAlignment.Center; glass.VerticalAlignment = VerticalAlignment.Center;
            sg.Children.Add(glass);
            search.BorderThickness = new Thickness(0); search.Background = Brushes.Transparent; search.Foreground = th.Text; search.CaretBrush = th.Text;
            search.VerticalContentAlignment = VerticalAlignment.Center; search.FontSize = 13;
            searchHint.Text = L.T("Cerca app, impostazioni e documenti", "Search for apps, settings, and documents");
            searchHint.Foreground = th.SubText; searchHint.VerticalAlignment = VerticalAlignment.Center; searchHint.IsHitTestVisible = false; searchHint.Margin = new Thickness(3, 0, 0, 0);
            Grid.SetColumn(search, 1); Grid.SetColumn(searchHint, 1);
            sg.Children.Add(searchHint); sg.Children.Add(search);
            searchBorder.Child = sg;
            sb.Children.Add(searchBorder);
            search.TextChanged += (_, _) => { searchHint.Visibility = search.Text.Length > 0 ? Visibility.Collapsed : Visibility.Visible; Render(); };
            if (th.Skin == Skin.Win7) sb.Margin = new Thickness(22, 6, 22, 14);   // at the bottom, as in Windows 7
            Grid.SetRow(sb, th.Skin == Skin.Win7 ? 4 : 1); root.Children.Add(sb);

            // toolbar: All | Category | ... | Back
            var bar = new DockPanel { Margin = new Thickness(22, th.Skin == Skin.Win7 ? 16 : 4, 22, 10), LastChildFill = false };
            StyleFlat(btnAll); btnAll.Content = L.T("Tutte", "All"); btnAll.FontWeight = FontWeights.SemiBold; btnAll.BorderThickness = new Thickness(0);
            btnAll.Click += (_, _) => { showAll = true; currentCategory = null; search.Text = ""; Render(); };
            cmbCategory.Margin = new Thickness(8, 0, 0, 0); cmbCategory.MinWidth = th.TwoColumns ? 130 : 150; cmbCategory.Height = 28;
            cmbCategory.Items.Add(new ComboBoxItem { Content = "🗂  " + L.T("Categoria", "Category"), Tag = null, IsEnabled = false });
            foreach (var k in Categories.Keys) cmbCategory.Items.Add(new ComboBoxItem { Content = Categories.Title(k), Tag = k });
            cmbCategory.SelectedIndex = 0;
            cmbCategory.SelectionChanged += (_, _) =>
            {
                if (cmbCategory.SelectedItem is ComboBoxItem ci && ci.Tag is string key) { currentCategory = key; showAll = false; search.Text = ""; Render(); }
            };
            StyleFlat(btnBack); btnBack.Content = "‹  " + L.T("Indietro", "Back");
            btnBack.Click += (_, _) => GoBack();
            DockPanel.SetDock(btnAll, Dock.Left); DockPanel.SetDock(cmbCategory, Dock.Left); DockPanel.SetDock(btnBack, Dock.Right);
            bar.Children.Add(btnAll); bar.Children.Add(cmbCategory); bar.Children.Add(btnBack);
            Grid.SetRow(bar, 2); root.Children.Add(bar);

            // content
            scroller.VerticalScrollBarVisibility = ScrollBarVisibility.Auto;
            scroller.HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled;
            scroller.Margin = new Thickness(14, 0, 6, 8);
            Grid.SetRow(scroller, 3); root.Children.Add(scroller);

            // bottom bar: user, settings, power
            var bottom = new Border { Background = th.Foot, BorderBrush = th.Border, BorderThickness = new Thickness(0, 1, 0, 0), Height = 54 };
            var bd = new DockPanel { LastChildFill = false, Margin = new Thickness(18, 0, 14, 0) };
            var user = new Button(); StyleFlat(user); user.BorderThickness = new Thickness(0);
            var up = new StackPanel { Orientation = Orientation.Horizontal };
            bool nameOnTop = th.Skin == Skin.WinXP;   // the top bar already shows picture and name
            if (!nameOnTop) up.Children.Add(Avatar());
            up.Children.Add(new TextBlock { Text = nameOnTop ? "Account" : UserName(), VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(10, 0, 0, 0), Foreground = th.FootText });
            user.Content = up;
            user.Click += (_, _) => ShowMenu(user, new[]
            {
                ("\uE77B", L.T("Cambia impostazioni account", "Change account settings"), (Action)(() => Open("ms-settings:yourinfo"))),
                ("\uE72E", L.T("Blocca", "Lock"), (Action)(() => LockWorkStation())),
                ("\uF3B1", L.T("Disconnetti", "Sign out"), (Action)(() => Run("shutdown.exe", "/l"))),
            });
            var power = IconButton(PackIcons.Get("Comandi\\Alimentazione.ico", 20), "", L.T("Arresta o disconnetti", "Power"));
            power.Click += (_, _) =>
            {
                // 1.7.2.0: same flat look as OGD Start, with icons; lock and sign out here too, hibernate if Windows allows it.
                var items = new List<(string, string, Action)>
                {
                    ("\uE72E", L.T("Blocca", "Lock"), () => LockWorkStation()),
                    ("\uF3B1", L.T("Disconnetti", "Sign out"), () => Run("shutdown.exe", "/l")),
                    (null, null, null),
                    ("\uE708", L.T("Sospendi", "Sleep"), () => SetSuspendState(false, false, false)),
                };
                if (IsPwrHibernateAllowed()) items.Add(("\uE823", L.T("Iberna", "Hibernate"), () => SetSuspendState(true, false, false)));
                items.Add(("\uE7E8", L.T("Arresta il sistema", "Shut down"), () => Run("shutdown.exe", "/s /t 0")));
                items.Add(("\uE777", L.T("Riavvia il sistema", "Restart"), () => Run("shutdown.exe", "/r /t 0")));
                ShowMenu(power, items.ToArray());
            };
            var settings = IconButton(PackIcons.Get("Comandi\\Impostazioni.ico", 20), "", L.T("Impostazioni OGD", "OGD Settings"));
            settings.Click += (_, _) => { Hide(); Run(Environment.ProcessPath, "--impostazioni"); };
            var explorer = IconButton(PackIcons.Get("Dispositivi\\Esplora-file.ico", 20), "", L.T("Esplora file", "File Explorer"));
            explorer.Click += (_, _) => { Hide(); Run("explorer.exe", ""); };
            // Switch: the Windows key and the Start button open OGD Start or the Windows Start menu.
            // Shift+click on the Start button opens the other one once, so the way back is always there.
            var choice = IconButton(null, "\uE8AB", L.T("Usa lo Start di Windows (Maiusc+clic su Start apre l'altro)", "Use the Windows Start menu (Shift+click on Start opens the other one)"));
            choice.Click += (_, _) =>
            {
                if (StartChoice.UseWindows) { StartChoice.UseWindows = false; ChoiceTip(); return; }   // back to OGD Start
                StartChoice.UseWindows = true;
                ChoiceTip();
                Hide();
                Dispatcher.BeginInvoke(new Action(() => { System.Threading.Thread.Sleep(120); KeyboardHook.OpenWindowsStart(); }));
            };
            choiceButton = choice;
            // The four themes: the taskbar (through the mod) and this menu change together.
            var skins = IconButton(null, "\uE771", L.T("Cambia tema: Windows 10, 8, 7, XP", "Change theme: Windows 10, 8, 7, XP"));
            skins.Click += (_, _) => SkinMenu(skins);
            foreach (var b in new[] { choice, skins, settings, explorer, power }) if (b.Content is TextBlock g) g.Foreground = th.FootText;
            ChoiceTip();
            DockPanel.SetDock(user, Dock.Left); DockPanel.SetDock(power, Dock.Right); DockPanel.SetDock(settings, Dock.Right); DockPanel.SetDock(explorer, Dock.Right); DockPanel.SetDock(choice, Dock.Right); DockPanel.SetDock(skins, Dock.Right);
            bd.Children.Add(user); bd.Children.Add(power); bd.Children.Add(settings); bd.Children.Add(explorer); bd.Children.Add(choice); bd.Children.Add(skins);
            bottom.Child = bd;
            Grid.SetRow(bottom, 5); Grid.SetColumnSpan(bottom, 2); root.Children.Add(bottom);

            Content = root;
            status.Text = L.T("Carico le app...", "Loading apps..."); status.Margin = new Thickness(10); status.Foreground = th.SubText;
            scroller.Content = status;
        }

        /// <summary>Right column of Windows 7 and XP: folders and tools.</summary>
        FrameworkElement SideColumn()
        {
            var sp = new StackPanel { Margin = new Thickness(8, 14, 8, 8) };
            void Link(string icon, string text, Action open, bool strong = false)
            {
                var b = new Button { Height = 36, HorizontalContentAlignment = HorizontalAlignment.Left, Cursor = Cursors.Hand };
                StyleFlat(b, null, th.SideHover); b.BorderThickness = new Thickness(0);
                var row = new StackPanel { Orientation = Orientation.Horizontal };
                var ic = PackIcons.Get(icon, 24);
                if (ic != null) row.Children.Add(new Image { Source = ic, Width = 22, Height = 22, Margin = new Thickness(0, 0, 10, 0) });
                row.Children.Add(new TextBlock { Text = text, Foreground = th.SideText, FontWeight = strong ? FontWeights.SemiBold : FontWeights.Normal, VerticalAlignment = VerticalAlignment.Center, TextTrimming = TextTrimming.CharacterEllipsis, MaxWidth = 145 });
                b.Content = row;
                b.Click += (_, _) => { Hide(); open(); };
                sp.Children.Add(b);
            }
            void Line() => sp.Children.Add(new Border { Height = 1, Background = th.SideText, Opacity = 0.25, Margin = new Thickness(8, 6, 8, 6) });
            Link("Cartelle\\Documenti.ico", L.T("Documenti", "Documents"), () => Run("explorer.exe", "shell:Personal"), true);
            Link("Cartelle\\Immagini.ico", L.T("Immagini", "Pictures"), () => Run("explorer.exe", "shell:My Pictures"), true);
            Link("Cartelle\\Musica.ico", L.T("Musica", "Music"), () => Run("explorer.exe", "shell:My Music"), true);
            Link("Cartelle\\Download.ico", "Download", () => Run("explorer.exe", "shell:Downloads"), true);
            Link("Dispositivi\\Questo-PC.ico", L.T("Questo PC", "This PC"), () => Run("explorer.exe", "shell:MyComputerFolder"), true);
            Line();
            Link("Comandi\\Pannello-di-controllo.ico", L.T("Pannello di controllo", "Control Panel"), () => Run("control.exe", ""));
            Link("Dispositivi\\Stampante.ico", L.T("Stampanti", "Printers"), () => Open("ms-settings:printers"));
            Link("Pannello\\Programmi-predefiniti.ico", L.T("App predefinite", "Default apps"), () => Open("ms-settings:defaultapps"));
            Line();
            Link("Comandi\\Esegui.ico", L.T("Esegui...", "Run..."), () => Run("explorer.exe", "shell:::{2559a1f3-21d7-11d4-bdaf-00c04f60b9f0}"));
            return new Border { Background = th.Side, Child = sp };
        }

        void SkinMenu(FrameworkElement anchor)
        {
            var m = new ContextMenu();
            foreach (var (skin, _, name) in SkinChoice.All)
            {
                var mi = new MenuItem { Header = name, IsCheckable = true, IsChecked = skin == th.Skin };
                mi.Click += (_, _) =>
                {
                    if (skin == th.Skin) return;
                    SkinChoice.Current = skin;
                    // After the menu has closed: this window is about to be replaced.
                    Dispatcher.BeginInvoke(new Action(() => SkinPicked?.Invoke()), System.Windows.Threading.DispatcherPriority.Background);
                };
                m.Items.Add(mi);
            }
            OpenMenu(anchor, m);
        }

        // ------------------------------------------------------------------ rendering
        public void AppsLoaded() { loading = false; Render(); }

        void Render()
        {
            if (loading) return;
            string q = search.Text.Trim();
            btnBack.Visibility = (currentCategory != null || showAll || q.Length > 0) ? Visibility.Visible : Visibility.Hidden;
            if (q.Length > 0) { RenderList(SearchResults(q), L.T("Risultati", "Results")); return; }
            if (showAll) { RenderList(AppCatalog.Apps.Select(a => (object)a).ToList(), L.T("Tutte le app", "All apps")); return; }
            if (currentCategory != null) { RenderList(AppCatalog.Apps.Where(a => a.Category == currentCategory).Select(a => (object)a).ToList(), Categories.Title(currentCategory)); return; }
            RenderGrid();
        }

        // Windows 8: every tile has its own full colour.
        static readonly string[] TileColors = { "#2B867D", "#1F6FB2", "#7A3E9D", "#B5482A", "#3C8A3C", "#A8326A", "#4A5FB8", "#8A6A1F", "#287A9E", "#6B4FA0" };

        void RenderGrid()
        {
            if (th.TwoColumns) { RenderCategories(); return; }
            var wrap = new WrapPanel { Margin = new Thickness(8, 0, 0, 0) };
            foreach (var key in Categories.Keys)
            {
                var apps = AppCatalog.Apps.Where(a => a.Category == key).ToList();
                if (apps.Count == 0) continue;
                wrap.Children.Add(Tile(key, apps));
            }
            if (wrap.Children.Count == 0) wrap.Children.Add(new TextBlock { Text = L.T("Nessuna app trovata.", "No apps found."), Foreground = th.SubText, Margin = new Thickness(10) });
            scroller.Content = wrap;
            scroller.ScrollToTop();
        }

        /// <summary>Windows 7 and XP: the categories as a list of rows, like the old programs column.</summary>
        void RenderCategories()
        {
            var sp = new StackPanel { Margin = new Thickness(8, 0, 8, 0) };
            foreach (var k in Categories.Keys)
            {
                string key = k;
                var apps = AppCatalog.Apps.Where(a => a.Category == key).ToList();
                if (apps.Count == 0) continue;
                var b = new Button { HorizontalContentAlignment = HorizontalAlignment.Left, Height = 46, Cursor = Cursors.Hand };
                StyleFlat(b); b.BorderThickness = new Thickness(0);
                var row = new StackPanel { Orientation = Orientation.Horizontal };
                var img = new Image { Source = apps[0].Icon, Width = 32, Height = 32, Margin = new Thickness(0, 0, 12, 0) };
                RenderOptions.SetBitmapScalingMode(img, BitmapScalingMode.HighQuality);
                row.Children.Add(img);
                var txt = new StackPanel { VerticalAlignment = VerticalAlignment.Center };
                txt.Children.Add(new TextBlock { Text = Categories.Title(key), FontWeight = FontWeights.SemiBold, Foreground = th.Text });
                txt.Children.Add(new TextBlock { Text = apps.Count + (apps.Count == 1 ? L.T(" programma", " program") : L.T(" programmi", " programs")), FontSize = 11, Foreground = th.SubText });
                row.Children.Add(txt);
                b.Content = row;
                b.Click += (_, _) => { currentCategory = key; showAll = false; Render(); };
                sp.Children.Add(b);
            }
            if (sp.Children.Count == 0) sp.Children.Add(new TextBlock { Text = L.T("Nessuna app trovata.", "No apps found."), Foreground = th.SubText, Margin = new Thickness(10) });
            scroller.Content = sp;
            scroller.ScrollToTop();
        }

        FrameworkElement Tile(string key, List<AppEntry> apps)
        {
            var outer = new StackPanel { Width = 152, Margin = new Thickness(0, 0, 10, 14) };
            var btn = new Button { Width = 128, Height = 128, Cursor = Cursors.Hand, HorizontalAlignment = HorizontalAlignment.Center, ToolTip = Categories.Title(key) + "  (" + apps.Count + ")" };
            StyleFlat(btn, th.Skin == Skin.Win8 ? (Brush)new BrushConverter().ConvertFromString(TileColors[Math.Max(0, Categories.Keys.ToList().IndexOf(key)) % TileColors.Length]) : th.Tile);
            var g = new UniformGrid { Rows = 2, Columns = 2, Margin = new Thickness(14) };
            foreach (var a in apps.Take(4))
            {
                var img = new Image { Source = a.Icon, Width = 32, Height = 32, Margin = new Thickness(4) };
                RenderOptions.SetBitmapScalingMode(img, BitmapScalingMode.HighQuality);
                g.Children.Add(img);
            }
            btn.Content = g;
            btn.Click += (_, _) => { currentCategory = key; showAll = false; Render(); };
            outer.Children.Add(btn);
            outer.Children.Add(new TextBlock { Text = Categories.Title(key), HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 8, 0, 0), Foreground = th.Text, TextTrimming = TextTrimming.CharacterEllipsis });
            return outer;
        }

        void RenderList(List<object> items, string title)
        {
            var sp = new StackPanel { Margin = new Thickness(8, 0, 8, 0) };
            sp.Children.Add(new TextBlock { Text = title, FontSize = 15, FontWeight = FontWeights.SemiBold, Margin = new Thickness(4, 0, 0, 8), Foreground = th.Text });
            foreach (var it in items)
            {
                if (it is AppEntry a) sp.Children.Add(AppRow(a));
                else if (it is SettingsEntry s) sp.Children.Add(SettingRow(s));
            }
            if (items.Count == 0) sp.Children.Add(new TextBlock { Text = L.T("Nessun risultato.", "No results."), Foreground = th.SubText, Margin = new Thickness(4) });
            scroller.Content = sp;
            scroller.ScrollToTop();
        }

        FrameworkElement AppRow(AppEntry a)
        {
            var b = new Button { HorizontalContentAlignment = HorizontalAlignment.Left, Height = 40, Cursor = Cursors.Hand };
            StyleFlat(b); b.BorderThickness = new Thickness(0);
            var sp = new StackPanel { Orientation = Orientation.Horizontal };
            var img = new Image { Source = a.Icon, Width = 24, Height = 24, Margin = new Thickness(4, 0, 12, 0) };
            RenderOptions.SetBitmapScalingMode(img, BitmapScalingMode.HighQuality);
            sp.Children.Add(img);
            sp.Children.Add(new TextBlock { Text = a.Name, VerticalAlignment = VerticalAlignment.Center, Foreground = th.Text });
            b.Content = sp;
            b.Click += (_, _) => { Hide(); AppCatalog.Launch(a); };
            b.MouseRightButtonUp += (_, e) => { e.Handled = true; AppMenu(b, a); };
            return b;
        }

        FrameworkElement SettingRow(SettingsEntry s)
        {
            var b = new Button { HorizontalContentAlignment = HorizontalAlignment.Left, Height = 40, Cursor = Cursors.Hand };
            StyleFlat(b); b.BorderThickness = new Thickness(0);
            var sp = new StackPanel { Orientation = Orientation.Horizontal };
            var ic = PackIcons.Get(s.Icon, 24);
            if (ic != null) sp.Children.Add(new Image { Source = ic, Width = 24, Height = 24, Margin = new Thickness(4, 0, 12, 0) });
            else { var gl = Glyph(s.Glyph, 18); gl.Width = 24; gl.Margin = new Thickness(4, 0, 12, 0); sp.Children.Add(gl); }
            sp.Children.Add(new TextBlock { Text = s.Title + "  ·  " + L.T("Impostazioni", "Settings"), VerticalAlignment = VerticalAlignment.Center, Foreground = th.Text });
            b.Content = sp;
            b.Click += (_, _) => { Hide(); s.Open(); };
            return b;
        }

        List<object> SearchResults(string q)
        {
            var apps = AppCatalog.Apps.Where(a => a.Name.Contains(q, StringComparison.CurrentCultureIgnoreCase))
                                      .OrderBy(a => a.Name.StartsWith(q, StringComparison.CurrentCultureIgnoreCase) ? 0 : 1).ThenBy(a => a.Name)
                                      .Select(a => (object)a);
            var sets = SettingsCatalog.All().Where(s => s.Title.Contains(q, StringComparison.CurrentCultureIgnoreCase)).Take(8).Select(s => (object)s);
            return apps.Concat(sets).ToList();
        }

        void AppMenu(FrameworkElement anchor, AppEntry a)
        {
            var m = new ContextMenu();
            var open = new MenuItem { Header = L.T("Apri", "Open") }; open.Click += (_, _) => { Hide(); AppCatalog.Launch(a); }; m.Items.Add(open);
            if (!a.IsStoreApp) { var adm = new MenuItem { Header = L.T("Esegui come amministratore", "Run as administrator") }; adm.Click += (_, _) => { Hide(); AppCatalog.Launch(a, true); }; m.Items.Add(adm); }
            var move = new MenuItem { Header = L.T("Sposta nella categoria", "Move to category") };
            foreach (var k in Categories.Keys)
            {
                var mi = new MenuItem { Header = Categories.Title(k), IsCheckable = true, IsChecked = a.Category == k };
                string key = k;
                mi.Click += (_, _) => { AppCatalog.Move(a, key); Render(); };
                move.Items.Add(mi);
            }
            m.Items.Add(move);
            OpenMenu(anchor, m);
        }

        void ShowMenu(FrameworkElement anchor, (string glyph, string text, Action act)[] items)
        {
            var m = new ContextMenu();
            foreach (var (glyph, text, act) in items)
            {
                if (text == null) { m.Items.Add(new Separator()); continue; }
                var mi = new MenuItem { Header = text, Icon = glyph == null ? null : Glyph(glyph, 14) };
                mi.Click += (_, _) => { Hide(); act(); }; m.Items.Add(mi);
            }
            OpenMenu(anchor, m);
        }

        // 1.7.2.0: menus drawn like OGD Start (flat, theme colours, hover tile, icons) instead of the default WPF menu.
        ResourceDictionary menuLook;
        internal ResourceDictionary MenuLookForTest() => MenuLook();
        ResourceDictionary MenuLook()
        {
            if (menuLook != null) return menuLook;
            static string C(Brush b) => b is SolidColorBrush sb ? sb.Color.ToString() : "#FF202020";
            string xaml = @"<ResourceDictionary xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' xmlns:x='http://schemas.microsoft.com/winfx/2006/xaml'>
  <Style TargetType='ContextMenu'>
    <Setter Property='OverridesDefaultStyle' Value='True'/>
    <Setter Property='Foreground' Value='TEXT'/>
    <Setter Property='Template'><Setter.Value>
      <ControlTemplate TargetType='ContextMenu'>
        <Border Background='PANEL' BorderBrush='BORDER' BorderThickness='1' Padding='4' Margin='0,0,8,8'>
          <Border.Effect><DropShadowEffect BlurRadius='10' ShadowDepth='2' Opacity='0.35'/></Border.Effect>
          <StackPanel IsItemsHost='True' KeyboardNavigation.DirectionalNavigation='Cycle'/>
        </Border>
      </ControlTemplate>
    </Setter.Value></Setter>
  </Style>
  <Style TargetType='Separator'>
    <Setter Property='OverridesDefaultStyle' Value='True'/>
    <Setter Property='Template'><Setter.Value>
      <ControlTemplate TargetType='Separator'><Border Height='1' Background='BORDER' Margin='8,4'/></ControlTemplate>
    </Setter.Value></Setter>
  </Style>
  <Style x:Key='{x:Static MenuItem.SeparatorStyleKey}' TargetType='Separator'>
    <Setter Property='OverridesDefaultStyle' Value='True'/>
    <Setter Property='Template'><Setter.Value>
      <ControlTemplate TargetType='Separator'><Border Height='1' Background='BORDER' Margin='8,4'/></ControlTemplate>
    </Setter.Value></Setter>
  </Style>
  <Style TargetType='MenuItem'>
    <Setter Property='OverridesDefaultStyle' Value='True'/>
    <Setter Property='Foreground' Value='TEXT'/>
    <Setter Property='FontSize' Value='13'/>
    <Setter Property='Cursor' Value='Hand'/>
    <Setter Property='Template'><Setter.Value>
      <ControlTemplate TargetType='MenuItem'>
        <Border x:Name='bd' Background='Transparent' Padding='8,8,10,8' MinWidth='210'>
          <Grid>
            <Grid.ColumnDefinitions><ColumnDefinition Width='30'/><ColumnDefinition Width='*'/><ColumnDefinition Width='16'/></Grid.ColumnDefinitions>
            <ContentPresenter x:Name='ico' ContentSource='Icon' VerticalAlignment='Center' HorizontalAlignment='Left'/>
            <TextBlock x:Name='chk' Text='&#xE73E;' FontFamily='Segoe Fluent Icons, Segoe MDL2 Assets' FontSize='12' Foreground='ACCENT' VerticalAlignment='Center' Visibility='Collapsed'/>
            <ContentPresenter Grid.Column='1' ContentSource='Header' RecognizesAccessKey='True' VerticalAlignment='Center'/>
            <TextBlock x:Name='arrow' Grid.Column='2' Text='&#xE76C;' FontFamily='Segoe Fluent Icons, Segoe MDL2 Assets' FontSize='10' VerticalAlignment='Center' Visibility='Collapsed'/>
            <Popup x:Name='PART_Popup' Placement='Right' HorizontalOffset='6' AllowsTransparency='True' Focusable='False' PopupAnimation='None'
                   IsOpen='{Binding IsSubmenuOpen, RelativeSource={RelativeSource TemplatedParent}}'>
              <Border Background='PANEL' BorderBrush='BORDER' BorderThickness='1' Padding='4' Margin='0,0,8,8'>
                <Border.Effect><DropShadowEffect BlurRadius='10' ShadowDepth='2' Opacity='0.35'/></Border.Effect>
                <StackPanel IsItemsHost='True' KeyboardNavigation.DirectionalNavigation='Cycle'/>
              </Border>
            </Popup>
          </Grid>
        </Border>
        <ControlTemplate.Triggers>
          <Trigger Property='IsHighlighted' Value='True'><Setter TargetName='bd' Property='Background' Value='HOVER'/></Trigger>
          <Trigger Property='IsChecked' Value='True'><Setter TargetName='chk' Property='Visibility' Value='Visible'/><Setter TargetName='ico' Property='Visibility' Value='Collapsed'/></Trigger>
          <Trigger Property='HasItems' Value='True'><Setter TargetName='arrow' Property='Visibility' Value='Visible'/></Trigger>
          <Trigger Property='IsEnabled' Value='False'><Setter Property='Opacity' Value='0.45'/></Trigger>
        </ControlTemplate.Triggers>
      </ControlTemplate>
    </Setter.Value></Setter>
  </Style>
</ResourceDictionary>";
            xaml = xaml.Replace("PANEL", C(th.Panel)).Replace("BORDER", C(th.Border)).Replace("TEXT", C(th.Text)).Replace("HOVER", C(th.TileHover)).Replace("ACCENT", C(th.Accent));
            menuLook = (ResourceDictionary)System.Windows.Markup.XamlReader.Parse(xaml);
            return menuLook;
        }

        void OpenMenu(FrameworkElement anchor, ContextMenu m)
        {
            m.Resources.MergedDictionaries.Add(MenuLook());
            m.Style = (Style)MenuLook()[typeof(ContextMenu)];
            keepOpen = true;
            m.PlacementTarget = anchor; m.Placement = PlacementMode.Top;
            m.Closed += (_, _) => { keepOpen = false; if (!IsActive) Hide(); };
            m.IsOpen = true;
        }

        void GoBack()
        {
            search.Text = ""; showAll = false; currentCategory = null; cmbCategory.SelectedIndex = 0; Render();
        }

        void OnKey(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Escape)
            {
                if (search.Text.Length > 0 || currentCategory != null || showAll) GoBack(); else Hide();
                e.Handled = true;
            }
            else if (e.Key == Key.Enter && search.Text.Length > 0)
            {
                var first = SearchResults(search.Text.Trim()).FirstOrDefault();
                if (first is AppEntry a) { Hide(); AppCatalog.Launch(a); }
                else if (first is SettingsEntry s) { Hide(); s.Open(); }
                e.Handled = true;
            }
            else if (!search.IsKeyboardFocused && (e.Key >= Key.A && e.Key <= Key.Z || e.Key >= Key.D0 && e.Key <= Key.D9))
            {
                search.Focus();   // typing anywhere searches, like the Windows Start menu
            }
        }

        // ------------------------------------------------------------------ show / position
        Button choiceButton;

        void ChoiceTip()
        {
            if (choiceButton == null) return;
            choiceButton.ToolTip = StartChoice.UseWindows
                ? L.T("Ora Start apre lo Start di Windows: clicca per tornare a OGD Start", "Start now opens the Windows Start menu: click to go back to OGD Start")
                : L.T("Usa lo Start di Windows (Maiusc+clic su Start apre l'altro)", "Use the Windows Start menu (Shift+click on Start opens the other one)");
            choiceButton.Opacity = StartChoice.UseWindows ? 0.55 : 1.0;
        }

        public void ShowNear()
        {
            ChoiceTip();
            GoBack();
            var wa = SystemParameters.WorkArea;
            bool left = false;
            try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced"); left = k?.GetValue("TaskbarAl") is int al && al == 0; } catch { }
            Left = left ? wa.Left + 8 : wa.Left + (wa.Width - Width) / 2;
            Top = wa.Bottom - Height - 8;
            Show();
            Activate();
            SetForeground();
            search.Focus();
        }

        public void Toggle() { if (IsVisible) Hide(); else ShowNear(); }

        // ------------------------------------------------------------------ helpers
        void StyleFlat(Button b, Brush back = null, Brush hoverBack = null)
        {
            b.Background = back ?? Brushes.Transparent;
            b.Foreground = th.Text;
            b.BorderBrush = th.Border;
            b.BorderThickness = new Thickness(1);
            b.Padding = new Thickness(10, 4, 10, 4);
            b.FocusVisualStyle = null;
            // flat template: no 3D, square, accent hover
            var t = new ControlTemplate(typeof(Button));
            var bd = new FrameworkElementFactory(typeof(Border), "bd");
            bd.SetBinding(Border.BackgroundProperty, new System.Windows.Data.Binding("Background") { RelativeSource = System.Windows.Data.RelativeSource.TemplatedParent });
            bd.SetBinding(Border.BorderBrushProperty, new System.Windows.Data.Binding("BorderBrush") { RelativeSource = System.Windows.Data.RelativeSource.TemplatedParent });
            bd.SetBinding(Border.BorderThicknessProperty, new System.Windows.Data.Binding("BorderThickness") { RelativeSource = System.Windows.Data.RelativeSource.TemplatedParent });
            bd.SetBinding(Border.PaddingProperty, new System.Windows.Data.Binding("Padding") { RelativeSource = System.Windows.Data.RelativeSource.TemplatedParent });
            bd.SetValue(Border.CornerRadiusProperty, new CornerRadius(th.Radius));
            var cp = new FrameworkElementFactory(typeof(ContentPresenter));
            cp.SetBinding(ContentPresenter.HorizontalAlignmentProperty, new System.Windows.Data.Binding("HorizontalContentAlignment") { RelativeSource = System.Windows.Data.RelativeSource.TemplatedParent });
            cp.SetValue(ContentPresenter.VerticalAlignmentProperty, VerticalAlignment.Center);
            bd.AppendChild(cp);
            t.VisualTree = bd;
            var hover = new Trigger { Property = UIElement.IsMouseOverProperty, Value = true };
            hover.Setters.Add(new Setter(Border.BackgroundProperty, hoverBack ?? th.TileHover, "bd"));
            hover.Setters.Add(new Setter(Border.BorderBrushProperty, th.Accent, "bd"));
            t.Triggers.Add(hover);
            b.Template = t;
        }

        Button IconButton(ImageSource icon, string glyph, string tip)
        {
            var b = new Button { Width = 40, Height = 40, ToolTip = tip, Cursor = Cursors.Hand, Margin = new Thickness(4, 0, 0, 0) };
            StyleFlat(b); b.BorderThickness = new Thickness(0); b.Padding = new Thickness(0); b.HorizontalContentAlignment = HorizontalAlignment.Center;
            if (icon != null) { var i = new Image { Source = icon, Width = 20, Height = 20 }; RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); b.Content = i; }
            else b.Content = Glyph(glyph, 16);
            return b;
        }

        TextBlock Glyph(string g, double size) => new() { Text = g, FontFamily = new FontFamily("Segoe Fluent Icons, Segoe MDL2 Assets"), FontSize = size, Foreground = th.Text, VerticalAlignment = VerticalAlignment.Center };

        FrameworkElement Avatar()
        {
            var src = AccountPicture() ?? PackIcons.Get("Cartelle\\Profilo-utente.ico", 32);
            var e = new Ellipse32(src, th);
            return e.Element;
        }

        static ImageSource AccountPicture()
        {
            try
            {
                string sid = System.Security.Principal.WindowsIdentity.GetCurrent().User?.Value;
                using var k = Registry.LocalMachine.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\AccountPicture\Users\" + sid);
                string p = k?.GetValue("Image96") as string ?? k?.GetValue("Image64") as string;
                if (p != null && File.Exists(p))
                {
                    var b = new BitmapImage(); b.BeginInit(); b.CacheOption = BitmapCacheOption.OnLoad; b.UriSource = new Uri(p); b.DecodePixelWidth = 64; b.EndInit(); b.Freeze();
                    return b;
                }
            }
            catch { }
            return null;
        }

        static string UserName()
        {
            try
            {
                var sb = new System.Text.StringBuilder(256); uint n = 256;
                if (GetUserNameEx(3, sb, ref n) && sb.Length > 0) return sb.ToString();   // NameDisplay
            }
            catch { }
            return Environment.UserName;
        }

        static void Open(string uri) { try { Process.Start(new ProcessStartInfo(uri) { UseShellExecute = true }); } catch (Exception ex) { Log.Write("apertura non riuscita " + uri + ": " + ex.Message); } }
        static void Run(string exe, string args) { try { Process.Start(new ProcessStartInfo(exe, args) { UseShellExecute = true }); } catch (Exception ex) { Log.Write("avvio non riuscito " + exe + ": " + ex.Message); } }

        void SetForeground()
        {
            var h = new System.Windows.Interop.WindowInteropHelper(this).Handle;
            SetForegroundWindow(h);
        }

        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
        [DllImport("user32.dll")] static extern bool LockWorkStation();
        [DllImport("powrprof.dll")] static extern bool SetSuspendState(bool hibernate, bool force, bool disableWake);
        [DllImport("powrprof.dll")] static extern bool IsPwrHibernateAllowed();
        [DllImport("secur32.dll", CharSet = CharSet.Unicode)] static extern bool GetUserNameEx(int format, System.Text.StringBuilder name, ref uint size);
    }

    /// <summary>Round account picture (or the pack's user icon).</summary>
    internal sealed class Ellipse32
    {
        public FrameworkElement Element;
        public Ellipse32(ImageSource src, Theme th)
        {
            var el = new System.Windows.Shapes.Ellipse { Width = 32, Height = 32, Stroke = th.Border, StrokeThickness = 1 };
            if (src != null) el.Fill = new ImageBrush(src) { Stretch = Stretch.UniformToFill };
            else el.Fill = th.Tile;
            Element = el;
        }
    }
}
