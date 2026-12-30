// OGD Modern Retro Theme - OGD Start: the Start menu window (behaviour; the four layouts are in StartLayouts.cs).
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
using System.Windows.Threading;
using Microsoft.Win32;

namespace OGD.Start
{
    internal sealed partial class StartWindow : Window
    {
        readonly Theme th;
        /// <summary>The host recreates the window when the skin or the light/dark choice changes.</summary>
        public bool IsCurrent { get { var now = Theme.Current(); return now.Dark == th.Dark && now.Skin == th.Skin; } }
        /// <summary>A theme was picked in the menu: the host closes this window and opens the new one.</summary>
        public static event Action SkinPicked;
        readonly TextBox search = new();
        readonly TextBlock searchHint = new();
        readonly ContentControl body = new() { Focusable = false };   // the part that changes: home, all programs, results
        FrameworkElement homeView, allView;
        ContextMenu openMenu;
        string currentCategory;   // null = home
        bool showAll, loading = true;

        public StartWindow() : this(Theme.Current()) { }

        internal StartWindow(Theme theme)
        {
            th = theme;
            Title = "OGD Start";
            WindowStyle = WindowStyle.None;
            ResizeMode = ResizeMode.NoResize;
            ShowInTaskbar = false;
            Topmost = true;
            (Width, Height) = th.Skin switch { Skin.Win10 => (SavedSize(1012, 680).Width, SavedSize(1012, 680).Height), Skin.Win8 => (1600, 860), Skin.Win7 => (470, 590), _ => (480, 634) };
            UseLayoutRounding = true;
            SnapsToDevicePixels = true;
            FontFamily = new FontFamily(th.Skin == Skin.WinXP ? "Tahoma, Segoe UI" : "Segoe UI");
            FontSize = 13;
            Background = th.Back; BorderBrush = th.Edge; BorderThickness = new Thickness(th.Skin == Skin.Win8 ? 0 : 1); Foreground = th.Text;
            Resources.MergedDictionaries.Add(ScrollLook());
            Content = th.Skin switch { Skin.Win8 => Build8(), Skin.Win7 => Build7(), Skin.WinXP => BuildXP(), _ => Build10() };
            body.Content = Label(L.T("Carico le app...", "Loading apps..."), 13); ((TextBlock)body.Content).Margin = new Thickness(18);
            UpdateAllRow(true); ChoiceTip();
            search.TextChanged += (_, _) => { searchHint.Visibility = search.Text.Length > 0 ? Visibility.Collapsed : Visibility.Visible; Render(); };
            Deactivated += (_, _) => { if (IsVisible && openMenu?.IsOpen != true) Hide(); };
            IsVisibleChanged += (_, _) => { if (IsVisible) return; ClickWatcher.End(); watch.Stop(); if (openMenu != null) openMenu.IsOpen = false; };
            PreviewKeyDown += OnKey;
            SourceInitialized += (_, _) => Dwm.Flat(this, th.Dark, th.TwoColumns);
            AppCatalog.Changed = () => Dispatcher.BeginInvoke(new Action(AppsLoaded));   // the last window made is the one in use
            watch.Tick += (_, _) => WatchForeground();
        }

        // ------------------------------------------------------------------ rendering
        public void AppsLoaded() { loading = false; homeView = allView = null; Render(); }

        void Render()
        {
            if (loading) return;
            string q = search.Text.Trim();
            rows.Clear();
            bool home = q.Length == 0 && !showAll && currentCategory == null;
            UpdateAllRow(home);
            if (title8 != null)
            {
                title8.Text = q.Length > 0 ? L.T("Ricerca", "Search") : currentCategory != null ? Categories.Title(currentCategory) : showAll ? L.T("App", "Apps") : "Start";
                more8.Text = home ? "\uE74B" : "\uE74A";
            }
            if (q.Length > 0) body.Content = Results(q);
            else if (currentCategory != null) body.Content = Category(currentCategory);
            else if (showAll) body.Content = allView ??= th.Skin == Skin.Win8 ? All8(AppCatalog.Apps, true) : Tree();
            else body.Content = homeView ??= th.Skin switch { Skin.Win10 => Home10(), Skin.Win8 => Home8(), _ => HomeClassic() };
        }

        void ShowCategory(string key) { currentCategory = key; showAll = false; Render(); }
        void GoHome() { only = Kind.All; showAll = false; currentCategory = null; if (search.Text.Length > 0) search.Text = ""; else Render(); }

        FrameworkElement Category(string key)
        {
            var apps = AppCatalog.Apps.Where(a => a.Category == key).ToList();
            if (Usage.HasOrder(key)) apps = Usage.In(key, apps);
            if (th.Skin == Skin.Win8) return All8(apps, false, key);
            var sp = new StackPanel { Margin = new Thickness(12, 8, 12, 8) };
            var back = Flat(Label("‹  " + Categories.Title(key), 17), th.TileHover); back.Height = 40; back.HorizontalAlignment = HorizontalAlignment.Left; back.Click += (_, _) => GoHome(); sp.Children.Add(back);
            var wrap = new WrapPanel(); var slot = new Slot(key, apps, int.MaxValue, false); foreach (var a in apps) wrap.Children.Add(AppTile(a, Tile10, Tile10, th.TileBack, Gap, slot)); Droppable(wrap, slot); sp.Children.Add(wrap);
            foreach (var t in SectionRows(key, 36)) { t.Width = 240; t.HorizontalAlignment = HorizontalAlignment.Left; sp.Children.Add(t); }
            return Scroll(sp);
        }

        // ------------------------------------------------------------------ search
        readonly List<Button> rows = new();   // results, in order: arrows and Enter
        int selected;
        enum Kind { All, Apps, Settings, Files }
        Kind only;

        FrameworkElement Results(string q)
        {
            bool big = !th.TwoColumns;
            var sp = new StackPanel { Margin = new Thickness(th.Skin == Skin.Win8 ? 80 : 8, 8, 8, 8), HorizontalAlignment = big ? HorizontalAlignment.Left : HorizontalAlignment.Stretch };
            if (big) sp.Width = 560;
            void Head(string t) { var h = Label(t, 12, FontWeights.SemiBold, th.SubText); h.Margin = new Thickness(8, 8, 0, 4); sp.Children.Add(h); }
            void Add(Button b) { rows.Add(b); sp.Children.Add(b); }
            double ic = big ? 32 : 24, he = big ? 44 : 34;
            // 2.0.1.11: as in Windows 11, the best result of all on top, then the kinds; the buttons keep only one kind.
            var tabs = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(2, 0, 0, 2) };
            foreach (var (k, t) in new[] { (Kind.All, L.T("Tutto", "All")), (Kind.Apps, "App"), (Kind.Settings, L.T("Impostazioni", "Settings")), (Kind.Files, L.T("Documenti", "Documents")) })
            {
                var tab = Flat(Label(t, 12, k == only ? FontWeights.SemiBold : FontWeights.Normal, k == only ? th.Text : th.SubText), th.TileHover); tab.Height = 26;
                if (k == only) { tab.BorderBrush = th.Accent; tab.BorderThickness = new Thickness(0, 0, 0, 2); }
                tab.Click += (_, _) => { only = k; Render(); };
                tabs.Children.Add(tab);
            }
            sp.Children.Add(tabs);
            var apps = only is Kind.All or Kind.Apps ? Finder.ScoredApps(q).Take(30).ToList() : new();
            var sets = only is Kind.All or Kind.Settings ? Finder.ScoredSettings(q, only == Kind.All ? 6 : 40) : new();
            var files = only is Kind.All or Kind.Files ? FileIndex.Scored(q, only == Kind.All ? 8 : 60) : new();
            var direct = only == Kind.All ? Finder.Command(q) : null;

            void App(AppEntry a) { var b = AppRow(a, ic, he); b.Tag = a; Add(b); }
            void Setting(SettingsEntry s) { var icon = PackIcons.Get(s.Icon, 24); var c = (Grid)IconText(icon, ic, s.Title); if (icon == null) c.Children.Add(Glyph(s.Glyph, ic - 10)); var b = Flat(c, th.TileHover); b.ToolTip = s.Page; Result(b, he, () => s.Open()); Add(b); }
            void Doc(string f)
            {
                var b = Flat(IconText(ShellIcons.Get(f, 32), ic, Path.GetFileName(f), null, null, Path.GetDirectoryName(f)), th.TileHover); b.ToolTip = f; b.Tag = f;
                Result(b, he + 6, () => Open(f)); b.MouseRightButtonUp += (_, e) => { e.Handled = true; FileMenu(b, f); }; Add(b);
            }
            void Direct() { var b = Flat(IconText(PackIcons.Get("Comandi\\Esegui.ico", 24), ic, L.T("Apri: ", "Open: ") + direct.Title), th.TileHover); Result(b, he, () => Run(direct.File, direct.Args)); Add(b); direct = null; }

            if (direct?.Exact == true) Direct();
            else if (only == Kind.All)
            {
                int sa = apps.Count > 0 ? apps[0].s + (apps[0].a.Hidden ? -300 : 60) : 0, ss = sets.Count > 0 ? sets[0].s + 20 : 0, sf = files.Count > 0 ? files[0].s : 0;
                int best = Math.Max(sa, Math.Max(ss, sf));
                if (best > 0) Head(L.T("Migliore corrispondenza", "Best match"));
                if (best > 0 && best == sa) { App(apps[0].a); apps.RemoveAt(0); }
                else if (best > 0 && best == ss) { Setting(sets[0].e); sets.RemoveAt(0); }
                else if (best > 0) { Doc(files[0].f); files.RemoveAt(0); }
            }
            if (apps.Count > 0) { Head(L.T("Programmi", "Programs")); foreach (var t in apps) App(t.a); }
            if (direct != null) { Head(L.T("Comando", "Command")); Direct(); }
            if (sets.Count > 0) { Head(L.T("Impostazioni", "Settings")); foreach (var t in sets) Setting(t.e); }
            if (files.Count > 0) { Head(L.T("Documenti e cartelle", "Documents and folders")); foreach (var t in files) Doc(t.f); }
            if (rows.Count == 0) { var none = Label(L.T("Nessun risultato per ", "No results for ") + "\"" + q + "\"", 13, null, th.SubText); none.Margin = new Thickness(10); sp.Children.Add(none); }
            Select(0);
            return Scroll(sp);
        }

        void Result(Button b, double height, Action open)
        {
            b.Height = height; b.Padding = new Thickness(6, 0, 6, 0); b.HorizontalContentAlignment = HorizontalAlignment.Stretch;
            b.Click += (_, _) => { Hide(); open(); };
        }

        void Select(int i)
        {
            if (rows.Count == 0) return;
            if (selected < rows.Count) rows[selected].Background = Brushes.Transparent;
            selected = Math.Clamp(i, 0, rows.Count - 1);
            rows[selected].Background = th.TileHover; rows[selected].BringIntoView();
        }

        FrameworkElement SearchBox()
        {
            var g = Columns(new GridLength(32), new GridLength(1, GridUnitType.Star));
            var glass = Glyph("\uE721", 13); glass.Foreground = th.SubText; g.Children.Add(Center(glass));
            search.BorderThickness = new Thickness(0); search.Background = Brushes.Transparent; search.Foreground = th.Text; search.CaretBrush = th.Text; search.VerticalContentAlignment = VerticalAlignment.Center;
            searchHint.Text = th.TwoColumns ? L.T("Cerca programmi e file", "Search programs and files") : L.T("Cerca app e documenti", "Search apps and documents");
            searchHint.Foreground = th.SubText; searchHint.VerticalAlignment = VerticalAlignment.Center; searchHint.IsHitTestVisible = false; searchHint.Margin = new Thickness(3, 0, 0, 0);
            if (th.Skin == Skin.Win7) searchHint.FontStyle = FontStyles.Italic;
            Grid.SetColumn(search, 1); Grid.SetColumn(searchHint, 1); g.Children.Add(searchHint); g.Children.Add(search);
            return new Border { BorderBrush = th.Border, BorderThickness = new Thickness(1), Background = th.Input, Height = th.TwoColumns ? 28 : 34, CornerRadius = new CornerRadius(th.Radius), Child = g };
        }

        // ------------------------------------------------------------------ menus
        static (string, string, Action)[] AccountItems() => new (string, string, Action)[]
        {
            ("\uE77B", L.T("Cambia impostazioni account", "Change account settings"), () => Open("ms-settings:yourinfo")),
            ("\uE72E", L.T("Blocca", "Lock"), () => LockWorkStation()),
            ("\uF3B1", L.T("Disconnetti", "Sign out"), () => Run("shutdown.exe", "/l")),
        };

        static (string, string, Action)[] PowerItems()
        {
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
            return items.ToArray();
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

        void AppMenu(FrameworkElement anchor, AppEntry a, Slot slot = null)
        {
            var m = new ContextMenu();
            void Item(string text, Action act) { var i = new MenuItem { Header = text }; i.Click += (_, _) => act(); m.Items.Add(i); }
            Item(L.T("Apri", "Open"), () => { Hide(); AppCatalog.Launch(a); });
            if (!a.IsStoreApp) Item(L.T("Esegui come amministratore", "Run as administrator"), () => { Hide(); AppCatalog.Launch(a, true); });
            if (!a.IsStoreApp && a.Arguments.Length == 0 && a.Target.EndsWith(".exe", StringComparison.OrdinalIgnoreCase) && File.Exists(a.Target))
                Item(L.T("Esegui come altro utente", "Run as different user"), () => { Hide(); try { Process.Start(new ProcessStartInfo(a.Target) { UseShellExecute = true, Verb = "runasuser" }); } catch (Exception ex) { Log.Write("avvio come altro utente non riuscito: " + ex.Message); } });
            if (a.IsStoreApp) Item(L.T("Impostazioni app", "App settings"), () => { Hide(); AppActions.Settings(a); });
            if (File.Exists(a.Target)) Item(L.T("Apri percorso file", "Open file location"), () => { Hide(); Run("explorer.exe", "/select,\"" + a.Target + "\""); });
            if (!a.Hidden)
            {
                bool on = Usage.Pinned(a);
                Item(on ? L.T("Rimuovi da Start", "Unpin from Start") : L.T("Aggiungi a Start", "Pin to Start"), () => { Usage.Pin(a, !on); Redraw(); });
                TileItems(m, a, slot);
                var move = new MenuItem { Header = L.T("Sposta nella categoria", "Move to category") };
                foreach (var k in Categories.Keys)
                {
                    var mi = new MenuItem { Header = Categories.Title(k), IsCheckable = true, IsChecked = a.Category == k };
                    mi.Click += (_, _) => { AppCatalog.Move(a, k); Redraw(); };
                    move.Items.Add(mi);
                }
                m.Items.Add(move);
            }
            Item(L.T("Disinstalla", "Uninstall"), () => { Hide(); AppActions.Uninstall(a); });
            var recent = AppActions.Recent(a);
            if (recent.Count > 0)
            {
                m.Items.Add(new Separator());
                foreach (var f in recent) Item(Path.GetFileName(f).Replace("_", "__"), () => { Hide(); Open(f); });
            }
            OpenMenu(anchor, m);
        }

        void FileMenu(FrameworkElement anchor, string f)
        {
            var m = new ContextMenu();
            void Item(string text, Action act) { var i = new MenuItem { Header = text }; i.Click += (_, _) => act(); m.Items.Add(i); }
            Item(L.T("Apri", "Open"), () => { Hide(); Open(f); });
            Item(L.T("Apri percorso", "Open location"), () => { Hide(); Run("explorer.exe", "/select,\"" + f + "\""); });
            Item(L.T("Copia percorso", "Copy path"), () => { try { Clipboard.SetDataObject(f, true); } catch (Exception ex) { Log.Write("percorso non copiato: " + ex.Message); } });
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
            openMenu = m;
            m.PlacementTarget = anchor; m.Placement = PlacementMode.Top;
            m.IsOpen = true;
        }

        void OgdSettings() { Hide(); Program.OpenPanel<SettingsWindow>(); }
        void Folder(string shellName) { Hide(); Run("explorer.exe", shellName); }

        // ------------------------------------------------------------------ OGD Start or the Windows Start menu
        // Shift+click on the Start button: with the Windows one chosen it goes back to OGD Start for good (2.0.1.12); with OGD Start it opens the other one once.
        Button choiceButton;

        void SwitchStart()
        {
            if (StartChoice.UseWindows) { StartChoice.UseWindows = false; ChoiceTip(); return; }
            Hide();
            // 2.0.1.12: the way back is said before leaving.
            if (MessageBox.Show(L.T("Da adesso il pulsante Start e il tasto Windows aprono lo Start di Windows.\n\nPer tornare a OGD Start, uno di questi modi:\n\u2022 tieni premuto Maiusc e clicca il pulsante Start\n\u2022 apri lo Start di Windows, scrivi \"OGD Start\" e premi Invio\n\u2022 apri l'app OGD Modern Retro Theme e premi \"Torna a OGD Start\"\n\nContinuo?",
                "From now on the Start button and the Windows key open the Windows Start menu.\n\nTo go back to OGD Start, either:\n\u2022 hold Shift and click the Start button\n\u2022 open the Windows Start menu, type \"OGD Start\" and press Enter\n\u2022 open the OGD Modern Retro Theme app and press \"Back to OGD Start\"\n\nContinue?"),
                "OGD Start", MessageBoxButton.OKCancel, MessageBoxImage.Information) != MessageBoxResult.OK) return;
            StartChoice.UseWindows = true; ChoiceTip();
            Dispatcher.BeginInvoke(new Action(() => { System.Threading.Thread.Sleep(120); KeyboardHook.OpenWindowsStart(); }));
        }

        void ChoiceTip()
        {
            if (choiceButton == null) return;
            choiceButton.ToolTip = StartChoice.UseWindows
                ? L.T("Ora Start apre lo Start di Windows: clicca per tornare a OGD Start", "Start now opens the Windows Start menu: click to go back to OGD Start")
                : L.T("Usa lo Start di Windows (Maiusc+clic su Start apre l'altro)", "Use the Windows Start menu (Shift+click on Start opens the other one)");
        }

        // ------------------------------------------------------------------ keyboard
        void OnKey(object sender, KeyEventArgs e)
        {
            if (openMenu?.IsOpen == true) return;
            bool typing = search.Text.Length > 0;
            if (e.Key == Key.Escape) { if (typing) GoHome(); else Hide(); e.Handled = true; }
            else if (e.Key == Key.F4 && Keyboard.Modifiers == ModifierKeys.Alt || e.SystemKey == Key.F4) { Hide(); e.Handled = true; }   // closing for real would end the menu
            else if (typing && e.Key == Key.Down) { Select(selected + 1); e.Handled = true; }
            else if (typing && e.Key == Key.Up) { Select(selected - 1); e.Handled = true; }
            else if (typing && e.Key == Key.Enter && Keyboard.Modifiers == (ModifierKeys.Control | ModifierKeys.Shift) && rows.Count > 0 && rows[selected].Tag is AppEntry adm) { Hide(); AppCatalog.Launch(adm, true); e.Handled = true; }
            else if (typing && rows.Count > 0 && (e.Key == Key.Apps || e.SystemKey == Key.F10 && Keyboard.Modifiers == ModifierKeys.Shift))
            {
                if (rows[selected].Tag is AppEntry app) AppMenu(rows[selected], app); else if (rows[selected].Tag is string file) FileMenu(rows[selected], file);
                e.Handled = true;
            }
            else if (typing && e.Key == Key.Enter && rows.Count > 0) { rows[selected].RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent)); e.Handled = true; }
            else if (!search.IsKeyboardFocused && (e.Key >= Key.A && e.Key <= Key.Z || e.Key >= Key.D0 && e.Key <= Key.D9)) search.Focus();   // typing anywhere searches
        }

        // ------------------------------------------------------------------ show and hide
        readonly DispatcherTimer watch = new() { Interval = TimeSpan.FromMilliseconds(200) };
        IntPtr behind;   // the window that was in front when the menu opened, if Windows did not give us the focus
        int ticks;

        public void ShowNear()
        {
            ChoiceTip(); GoHome(); FileIndex.Refresh();
            var wa = SystemParameters.WorkArea;
            bool left = false;
            try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced"); left = k?.GetValue("TaskbarAl") is int al && al == 0; } catch { }
            if (th.Skin == Skin.Win8)
            {
                if (Height != wa.Height) { homeView = allView = null; }
                Left = wa.Left; Top = wa.Top; Width = wa.Width; Height = wa.Height;
            }
            else
            {
                Width = Math.Min(Width, wa.Width); Height = Math.Min(Height, wa.Height);
                Left = left ? wa.Left : wa.Left + (wa.Width - Width) / 2;
                Top = wa.Bottom - Height;
            }
            if (th.Skin == Skin.Win8 && homeView == null) Render();
            Show();
            TakeFocus();
            search.Focus();
            ClickWatcher.Begin(Dispatcher, ClickedOutside);
            ticks = 0; behind = IntPtr.Zero; watch.Start();
        }

        internal void ClickedOutside() { if (IsVisible) Hide(); }

        /// <summary>For windows that hide their clicks from us (programs run as administrator): another window came to the front.</summary>
        void WatchForeground()
        {
            var fg = GetForegroundWindow();
            GetWindowThreadProcessId(fg, out uint pid);
            if (++ticks <= 2 || fg == IntPtr.Zero || pid == (uint)Environment.ProcessId && !ClickWatcher.IsPanel(fg)) { behind = fg; return; }
            if (behind == IntPtr.Zero) behind = fg;
            if (fg != behind) Hide();
        }

        public void Toggle() { if (IsVisible) Hide(); else ShowNear(); }

        /// <summary>The Start button: the click that has just closed the menu must not open it again.</summary>
        public void ToggleFromButton() { if (IsVisible) Hide(); else if (!ClickWatcher.SameClickAsClose) ShowNear(); }

        void TakeFocus()
        {
            Activate();
            var h = new System.Windows.Interop.WindowInteropHelper(this).Handle;
            if (GetForegroundWindow() == h) return;
            // Windows gives the front only to who received the last input: a key that does nothing makes us that one.
            KeyboardHook.Nudge();
            SetForegroundWindow(h); Activate();
            if (GetForegroundWindow() != h) Log.Write("menu aperto senza fuoco: si chiude comunque al primo clic fuori");
        }

        // ------------------------------------------------------------------ drawing helpers
        readonly Dictionary<Brush, ControlTemplate> templates = new();

        /// <summary>Flat button: no 3D, only the background changes under the mouse.</summary>
        Button Flat(object content, Brush hover)
        {
            if (!templates.TryGetValue(hover, out var t))
            {
                t = new ControlTemplate(typeof(Button));
                var bd = new FrameworkElementFactory(typeof(Border), "bd");
                bd.SetValue(Border.BackgroundProperty, new TemplateBindingExtension(BackgroundProperty));
                bd.SetValue(Border.BorderBrushProperty, new TemplateBindingExtension(BorderBrushProperty));
                bd.SetValue(Border.BorderThicknessProperty, new TemplateBindingExtension(BorderThicknessProperty));
                bd.SetValue(Border.PaddingProperty, new TemplateBindingExtension(PaddingProperty));
                bd.SetValue(Border.CornerRadiusProperty, new CornerRadius(th.Radius));
                var cp = new FrameworkElementFactory(typeof(ContentPresenter));
                cp.SetValue(HorizontalAlignmentProperty, new TemplateBindingExtension(HorizontalContentAlignmentProperty));
                cp.SetValue(VerticalAlignmentProperty, new TemplateBindingExtension(VerticalContentAlignmentProperty));
                bd.AppendChild(cp); t.VisualTree = bd;
                var over = new Trigger { Property = IsMouseOverProperty, Value = true };
                over.Setters.Add(new Setter(Border.BackgroundProperty, hover, "bd"));
                t.Triggers.Add(over); t.Seal();
                templates[hover] = t;
            }
            return new Button
            {
                Template = t, Content = content, Background = Brushes.Transparent, BorderThickness = new Thickness(0), Foreground = th.Text, Padding = new Thickness(10, 0, 10, 0),
                HorizontalContentAlignment = HorizontalAlignment.Left, VerticalContentAlignment = VerticalAlignment.Center, FocusVisualStyle = null, Focusable = false
            };
        }

        ScrollViewer Scroll(FrameworkElement content, bool sideways = false)
        {
            var s = new ScrollViewer
            {
                Content = content, Focusable = false,
                VerticalScrollBarVisibility = sideways ? ScrollBarVisibility.Disabled : ScrollBarVisibility.Auto,
                HorizontalScrollBarVisibility = sideways ? ScrollBarVisibility.Auto : ScrollBarVisibility.Disabled
            };
            if (sideways) s.PreviewMouseWheel += (_, e) => { s.ScrollToHorizontalOffset(s.HorizontalOffset - e.Delta * 1.5); e.Handled = true; };
            return s;
        }

        /// <summary>Thin scroll bars in the theme's colour instead of the grey Windows ones.</summary>
        ResourceDictionary ScrollLook()
        {
            string c = ((SolidColorBrush)th.SubText).Color.ToString();
            string Bar(string page, string reversed, string margin) => @"<ControlTemplate TargetType='ScrollBar'><Grid Background='Transparent'><Track x:Name='PART_Track' IsDirectionReversed='" + reversed + @"'>
<Track.DecreaseRepeatButton><RepeatButton Command='ScrollBar.Page" + (page == "V" ? "Up" : "Left") + @"Command' Opacity='0' Focusable='False'/></Track.DecreaseRepeatButton>
<Track.IncreaseRepeatButton><RepeatButton Command='ScrollBar.Page" + (page == "V" ? "Down" : "Right") + @"Command' Opacity='0' Focusable='False'/></Track.IncreaseRepeatButton>
<Track.Thumb><Thumb><Thumb.Template><ControlTemplate TargetType='Thumb'><Border x:Name='t' Background='" + c + "' Opacity='0.45' CornerRadius='2' Margin='" + margin + @"'/><ControlTemplate.Triggers><Trigger Property='IsMouseOver' Value='True'><Setter TargetName='t' Property='Opacity' Value='0.9'/></Trigger></ControlTemplate.Triggers></ControlTemplate></Thumb.Template></Thumb></Track.Thumb>
</Track></Grid></ControlTemplate>";
            return (ResourceDictionary)System.Windows.Markup.XamlReader.Parse(@"<ResourceDictionary xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' xmlns:x='http://schemas.microsoft.com/winfx/2006/xaml'>
<Style TargetType='ScrollBar'><Setter Property='OverridesDefaultStyle' Value='True'/><Setter Property='Width' Value='10'/><Setter Property='Template'><Setter.Value>" + Bar("V", "True", "3,0") + @"</Setter.Value></Setter>
<Style.Triggers><Trigger Property='Orientation' Value='Horizontal'><Setter Property='Width' Value='Auto'/><Setter Property='Height' Value='10'/><Setter Property='Template'><Setter.Value>" + Bar("H", "False", "0,3") + @"</Setter.Value></Setter></Trigger></Style.Triggers></Style></ResourceDictionary>");
        }

        TextBlock Glyph(string g, double size) => new() { Text = g, FontFamily = new FontFamily("Segoe Fluent Icons, Segoe MDL2 Assets"), FontSize = size, Foreground = th.Text, VerticalAlignment = VerticalAlignment.Center };

        static ImageSource Face() => AccountPicture() ?? PackIcons.Get("Cartelle\\Profilo-utente.ico", 48);
        static FrameworkElement Avatar(double size) { var s = Face(); return new System.Windows.Shapes.Ellipse { Width = size, Height = size, Fill = s == null ? Brushes.Gray : new ImageBrush(s) { Stretch = Stretch.UniformToFill } }; }
        static FrameworkElement Picture(double size) { var i = new Image { Source = Face(), Width = size, Height = size, Stretch = Stretch.UniformToFill }; RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); return i; }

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

        // For the headless check: what the search shows for a text.
        internal int SearchForTest(string q) { search.Text = q; int n = rows.Count; search.Text = ""; return n; }
        internal void TypeForTest(string q) => search.Text = q;
        internal void AllForTest() { showAll = true; Render(); }

        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
        [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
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
