// OGD Modern Retro Theme - OGD Start: the four menus, each with the structure of its own Windows.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//   Windows 10  narrow bar on the left, alphabetical list, groups of tiles on the right
//   Windows 8   full screen, coloured tiles in groups that scroll sideways, "all apps" page
//   Windows 7   white programs column, places on glass, "All programs", search at the bottom
//   Windows XP  blue band with the user, two columns, green arrow, "Log off" and "Turn off"
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace OGD.Start
{
    internal sealed partial class StartWindow
    {
        // ================================================================== Windows 10
        const double RailWidth = 48, ListWidth = 272, Tile10 = 100, Gap = 4;

        FrameworkElement Build10()
        {
            var root = Columns(new GridLength(RailWidth), new GridLength(1, GridUnitType.Star));

            var railBack = new Border { Background = th.Panel, HorizontalAlignment = HorizontalAlignment.Left, Width = RailWidth };
            var rail = new DockPanel { LastChildFill = false };
            railBack.Child = rail;
            void Item(string glyph, string text, Action<FrameworkElement> act, Dock dock, FrameworkElement icon = null)
            {
                var row = new StackPanel { Orientation = Orientation.Horizontal };
                row.Children.Add(new Border { Width = RailWidth, Child = icon ?? Center(Glyph(glyph, 16)) });
                row.Children.Add(Label(text, 13));
                var b = Flat(row, th.TileHover); b.Height = RailWidth; b.Padding = new Thickness(0); b.ToolTip = text;
                b.Click += (_, _) => act(b);
                DockPanel.SetDock(b, dock); rail.Children.Add(b);
            }
            // The first button opens the bar with its labels, as in Windows 10.
            Item("\uE700", "START", _ => railBack.Width = railBack.Width > RailWidth ? RailWidth : 230, Dock.Top);
            Item("\uE7E8", L.T("Arresta", "Power"), a => ShowMenu(a, PowerItems()), Dock.Bottom);
            Item("\uE713", L.T("Impostazioni", "Settings"), _ => { Hide(); Open("ms-settings:"); }, Dock.Bottom);
            Item("\uEB9F", L.T("Immagini", "Pictures"), _ => Folder("shell:My Pictures"), Dock.Bottom);
            Item("\uE8A5", L.T("Documenti", "Documents"), _ => Folder("shell:Personal"), Dock.Bottom);
            Item(null, UserName(), a => ShowMenu(a, AccountItems()), Dock.Bottom, Center(Avatar(26)));
            Item("\uE771", L.T("Cambia tema", "Change theme"), SkinMenu, Dock.Bottom);
            choiceButton = null;
            Item("\uE8AB", L.T("Usa lo Start di Windows", "Use the Windows Start menu"), _ => SwitchStart(), Dock.Bottom);
            choiceButton = (Button)rail.Children[^1];
            Item("\uE90F", L.T("Impostazioni OGD", "OGD Settings"), _ => OgdSettings(), Dock.Bottom);

            var main = Rows(new GridLength(1, GridUnitType.Star), GridLength.Auto);
            main.Children.Add(body);
            var box = SearchBox(); box.Width = ListWidth - 20; box.HorizontalAlignment = HorizontalAlignment.Left; box.Margin = new Thickness(10, 6, 10, 10);
            Grid.SetRow(box, 1); main.Children.Add(box);
            Grid.SetColumn(main, 1); root.Children.Add(main);
            Grid.SetColumnSpan(railBack, 2); root.Children.Add(railBack);   // the open bar covers the list
            Resizable(root);
            return root;
        }

        FrameworkElement Home10()
        {
            var g = Columns(new GridLength(ListWidth), new GridLength(1, GridUnitType.Star));
            g.Children.Add(LetterList());
            var groups = new WrapPanel { Margin = new Thickness(14, 10, 4, 10) };
            void Group(string title, List<AppEntry> apps, Action open, string key, int limit)
            {
                var slot = new Slot(key, apps, limit, true);
                var sp = new StackPanel { Width = 3 * (Tile10 + Gap), Margin = new Thickness(0, 0, 14, 16) };
                sp.Children.Add(GroupHead(title, open, 13, key == Usage.PinKey ? null : key));
                sp.Children.Add(Board(slot, Tile10, Gap, 6, 6, 1000, th.TileBack));
                Droppable(sp, slot); groups.Children.Add(sp);
            }
            tiles.Clear();
            var pins = Usage.Pins();
            if (pins.Count > 0) Group(L.T("Fissate", "Pinned"), pins, null, Usage.PinKey, 1000);
            foreach (var (key, apps) in ByCategory()) Group(Categories.Title(key), Usage.In(key, apps), () => ShowCategory(key), key, 6);
            var sc = homeScroll = Scroll(groups); Grid.SetColumn(sc, 1); g.Children.Add(sc);
            return g;
        }

        /// <summary>All programs from A to Z; a letter opens the letter grid to jump elsewhere.</summary>
        FrameworkElement LetterList()
        {
            var host = new ContentControl { Focusable = false };
            var sp = new StackPanel { Margin = new Thickness(6, 8, 6, 8) };
            var scroll = Scroll(sp);
            var heads = new Dictionary<string, Button>();
            void Head(string text, bool jump)
            {
                var b = Flat(Label(text, 13, jump ? FontWeights.SemiBold : FontWeights.Normal), th.TileHover); b.Height = 34; b.Padding = new Thickness(12, 0, 8, 0);
                if (jump) { heads[text] = b; b.Click += (_, _) => host.Content = Letters(); } else { b.IsHitTestVisible = false; b.Opacity = 0.75; }
                sp.Children.Add(b);
            }
            FrameworkElement Letters()
            {
                var w = new WrapPanel { Margin = new Thickness(18, 30, 10, 0), Width = 4 * 56, HorizontalAlignment = HorizontalAlignment.Center };
                foreach (string l in new[] { "#" }.Concat(Enumerable.Range('A', 26).Select(c => ((char)c).ToString())))
                {
                    bool has = heads.ContainsKey(l);
                    var b = Flat(Label(l, 18), th.TileHover); b.Width = b.Height = 56; b.HorizontalContentAlignment = HorizontalAlignment.Center; b.IsEnabled = has; b.Opacity = has ? 1 : 0.3;
                    b.Click += (_, _) =>
                    {
                        host.Content = scroll; host.UpdateLayout();
                        scroll.ScrollToVerticalOffset(heads[l].TranslatePoint(new Point(0, 0), sp).Y);
                    };
                    w.Children.Add(b);
                }
                return w;
            }
            var fresh = Usage.Recent(3);
            if (fresh.Count > 0) { Head(L.T("Aggiunte di recente", "Recently added"), false); foreach (var a in fresh) sp.Children.Add(AppRow(a, 32, 38, true)); }
            var top = Usage.Top(5).Where(a => Usage.Count(a) > 0).ToList();
            if (top.Count > 0) { Head(L.T("Più usate", "Most used"), false); foreach (var a in top) sp.Children.Add(AppRow(a, 32, 38, true)); }
            string last = null;
            foreach (var a in AppCatalog.Apps)
            {
                string l = Letter(a.Name);
                if (l != last) { if (!heads.ContainsKey(l)) Head(l, true); last = l; }
                sp.Children.Add(AppRow(a, 32, 38, true));
            }
            host.Content = scroll;
            return host;
        }

        // ================================================================== Windows 8
        // Every group of tiles has its own full colour.
        static readonly string[] TileColors = { "#2B867D", "#1F6FB2", "#7A3E9D", "#B5482A", "#3C8A3C", "#A8326A", "#4A5FB8", "#8A6A1F", "#287A9E", "#6B4FA0" };
        const double Tile8 = 120, Gap8 = 8, Head8 = 120, Foot8 = 64;
        TextBlock title8, more8;

        FrameworkElement Build8()
        {
            var root = Rows(new GridLength(Head8), new GridLength(1, GridUnitType.Star), new GridLength(Foot8));
            var head = new DockPanel { LastChildFill = false, Margin = new Thickness(80, 24, 48, 0) };
            title8 = new TextBlock { Text = "Start", FontFamily = new FontFamily("Segoe UI Light"), FontSize = 46, Foreground = th.Text, VerticalAlignment = VerticalAlignment.Center };
            head.Children.Add(title8);
            void Tool(FrameworkElement content, string tip, Action<FrameworkElement> act)
            {
                var b = Flat(content, th.TileHover); b.ToolTip = tip; b.Height = 48; b.MinWidth = 48; b.HorizontalContentAlignment = HorizontalAlignment.Center;
                b.Click += (_, _) => act(b); DockPanel.SetDock(b, Dock.Right); head.Children.Add(b);
            }
            Tool(Glyph("\uE7E8", 20), L.T("Arresta", "Power"), a => ShowMenu(a, PowerItems()));
            Tool(Glyph("\uE713", 20), L.T("Impostazioni", "Settings"), _ => { Hide(); Open("ms-settings:"); });
            Tool(Glyph("\uE90F", 20), L.T("Impostazioni OGD", "OGD Settings"), _ => OgdSettings());
            Tool(Glyph("\uE771", 20), L.T("Cambia tema", "Change theme"), SkinMenu);
            Tool(Glyph("\uE8AB", 20), "", _ => SwitchStart()); choiceButton = (Button)head.Children[^1];
            var who = new StackPanel { Orientation = Orientation.Horizontal };
            who.Children.Add(Label(UserName(), 18)); var av = Avatar(40); av.Margin = new Thickness(12, 0, 0, 0); who.Children.Add(av);
            Tool(who, UserName(), a => ShowMenu(a, AccountItems()));
            var box = SearchBox(); box.Width = 270; box.VerticalAlignment = VerticalAlignment.Center; box.Margin = new Thickness(0, 0, 20, 0);
            DockPanel.SetDock(box, Dock.Right); head.Children.Add(box);
            root.Children.Add(head);
            Grid.SetRow(body, 1); root.Children.Add(body);
            more8 = Glyph("\uE74B", 18); more8.HorizontalAlignment = HorizontalAlignment.Center;
            var more = Flat(more8, th.TileHover); more.Width = more.Height = 44; more.Margin = new Thickness(80, 0, 0, 0); more.HorizontalAlignment = HorizontalAlignment.Left; more.HorizontalContentAlignment = HorizontalAlignment.Center;
            more.BorderThickness = new Thickness(2); more.BorderBrush = th.Text; more.ToolTip = L.T("Tutte le app", "All apps");
            more.Click += (_, _) => { bool all = !showAll; GoHome(); showAll = all; Render(); };
            Grid.SetRow(more, 2); root.Children.Add(more);
            // A click on the empty background goes back to the desktop.
            root.Background = Brushes.Transparent;
            root.MouseLeftButtonUp += (_, e) => { if (e.OriginalSource is Panel or ScrollViewer or Border { Child: null }) Hide(); };
            return root;
        }

        FrameworkElement Home8()
        {
            int rows = Math.Max(2, (int)((Height - Head8 - Foot8 - 60) / (Tile8 + Gap8)));
            var line = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(80, 0, 40, 0) };
            int n = 0;
            void Group(string title, List<AppEntry> apps, Action open, string key)
            {
                var brush = Brush(TileColors[n++ % TileColors.Length]);
                var slot = new Slot(key, apps, 1000, true);
                var sp = new StackPanel { Margin = new Thickness(0, 0, 48, 0) };
                sp.Children.Add(GroupHead(title, open, 16, key == Usage.PinKey ? null : key));
                // Left to itself, the most used one is a wide tile.
                sp.Children.Add(Board(slot, Tile8, Gap8, 4, 8, rows * 2, brush, key != Usage.PinKey && apps.Count > 2 && !Usage.HasOrder(key)));
                Droppable(sp, slot); line.Children.Add(sp);
            }
            tiles.Clear();
            var pins = Usage.Pins();
            if (pins.Count > 0) Group(L.T("Fissate", "Pinned"), pins, null, Usage.PinKey);
            foreach (var (key, apps) in ByCategory()) Group(Categories.Title(key), Usage.In(key, apps), () => ShowCategory(key), key);
            return homeScroll = Scroll(line, true);
        }

        FrameworkElement All8(IEnumerable<AppEntry> apps, bool letters, string key = null)
        {
            var wrap = new WrapPanel { Orientation = Orientation.Vertical, Margin = new Thickness(80, 0, 40, 0), Height = Math.Max(200, Height - Head8 - Foot8 - 24) };
            string last = null;
            foreach (var a in apps)
            {
                string l = Letter(a.Name);
                if (letters && l != last) { var t = Label(l, 22); t.Height = 44; t.Padding = new Thickness(8, 8, 0, 0); wrap.Children.Add(t); last = l; }
                var r = AppRow(a, 36, 50, true); r.Width = 270; wrap.Children.Add(r);
            }
            if (key != null) foreach (var t in SectionRows(key, 50)) { t.Width = 270; wrap.Children.Add(t); }
            return Scroll(wrap, true);
        }

        // ================================================================== Windows 7
        FrameworkElement Build7()
        {
            var root = Columns(new GridLength(1, GridUnitType.Star), new GridLength(190));
            root.Background = th.Side;
            var left = Rows(new GridLength(1, GridUnitType.Star), GridLength.Auto, GridLength.Auto);
            left.Children.Add(body);
            allRow = AllProgramsRow(); Grid.SetRow(allRow, 1); left.Children.Add(allRow);
            var box = SearchBox(); box.Margin = new Thickness(10, 6, 10, 10); Grid.SetRow(box, 2); left.Children.Add(box);
            root.Children.Add(new Border { Background = th.Back, CornerRadius = new CornerRadius(5), BorderBrush = Brush("#0E2A40"), BorderThickness = new Thickness(1), Margin = new Thickness(7, 7, 2, 7), Child = left });

            var side = new DockPanel { Margin = new Thickness(4, 8, 8, 9), LastChildFill = true };
            var pic = new Border { Width = 58, Height = 58, CornerRadius = new CornerRadius(5), BorderBrush = Brush("#CFE4F5"), BorderThickness = new Thickness(1), Background = Brush("#5B8FBA"), Padding = new Thickness(5), Margin = new Thickness(0, 0, 0, 8), HorizontalAlignment = HorizontalAlignment.Center, Child = Picture(46) };
            DockPanel.SetDock(pic, Dock.Top); side.Children.Add(pic);
            var foot = new StackPanel();
            var off = new Border { CornerRadius = new CornerRadius(3), BorderBrush = Brush("#0E2A40"), BorderThickness = new Thickness(1), Background = Gradient("#6E9CC2", "#3C6E97", "#2A587E"), Margin = new Thickness(2, 6, 2, 0) };
            var offText = new DockPanel { LastChildFill = false }; offText.Children.Add(Label(L.T("Arresta il sistema", "Shut down"), 12, null, th.SideText));
            var arrow = Glyph("\uE76C", 9); arrow.Foreground = th.SideText; DockPanel.SetDock(arrow, Dock.Right); offText.Children.Add(arrow);
            var offBtn = Flat(offText, th.SideHover); offBtn.HorizontalContentAlignment = HorizontalAlignment.Stretch; offBtn.Height = 26; offBtn.Click += (_, _) => ShowMenu(offBtn, PowerItems()); off.Child = offBtn;
            foot.Children.Add(OgdTools(th.SideText, th.SideHover)); foot.Children.Add(off);
            DockPanel.SetDock(foot, Dock.Bottom); side.Children.Add(foot);
            var links = new StackPanel();
            Places(links, 32, false);
            side.Children.Add(links);
            Grid.SetColumn(side, 1); root.Children.Add(side);
            return root;
        }

        // ================================================================== Windows XP
        FrameworkElement BuildXP()
        {
            var root = Rows(new GridLength(64), new GridLength(2), new GridLength(1, GridUnitType.Star), new GridLength(44));
            var head = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(8, 0, 0, 0) };
            head.Children.Add(new Border { Width = 50, Height = 50, CornerRadius = new CornerRadius(4), BorderBrush = Brush("#CFE0FF"), BorderThickness = new Thickness(2), Child = Picture(46), VerticalAlignment = VerticalAlignment.Center });
            var name = Label(UserName(), 18, FontWeights.Bold, th.FootText); name.Margin = new Thickness(12, 0, 0, 0);
            name.Effect = new System.Windows.Media.Effects.DropShadowEffect { BlurRadius = 2, ShadowDepth = 1, Opacity = 0.6 }; head.Children.Add(name);
            root.Children.Add(new Border { Background = th.Foot, Child = head });
            var orange = new Border { Background = Across("#2A5FD4", "#F0A03C", "#2A5FD4") }; Grid.SetRow(orange, 1); root.Children.Add(orange);

            var mid = Columns(new GridLength(1, GridUnitType.Star), new GridLength(200));
            var left = Rows(new GridLength(1, GridUnitType.Star), GridLength.Auto, GridLength.Auto);
            left.Children.Add(body);
            allRow = AllProgramsRow(); Grid.SetRow(allRow, 1); left.Children.Add(allRow);
            var box = SearchBox(); box.Margin = new Thickness(8, 2, 8, 8); Grid.SetRow(box, 2); left.Children.Add(box);
            mid.Children.Add(new Border { Background = th.Back, Child = left });
            var links = new StackPanel { Margin = new Thickness(4, 6, 4, 6) };
            Places(links, 36, true);
            var side = new Border { Background = th.Side, BorderBrush = Brush("#95BDEE"), BorderThickness = new Thickness(1, 0, 0, 0), Child = links }; Grid.SetColumn(side, 1); mid.Children.Add(side);
            Grid.SetRow(mid, 2); root.Children.Add(mid);

            var foot = new DockPanel { LastChildFill = false, Margin = new Thickness(4, 0, 8, 0) };
            foot.Children.Add(OgdTools(th.FootText, th.SideHoverFoot));
            void Big(string glyph, string color, string text, (string, string, Action)[] items)
            {
                var row = new StackPanel { Orientation = Orientation.Horizontal };
                var g = Glyph(glyph, 13); g.Foreground = Brushes.White;
                row.Children.Add(new Border { Width = 24, Height = 24, CornerRadius = new CornerRadius(3), Background = Brush(color), BorderBrush = Brushes.White, BorderThickness = new Thickness(1), Child = Center(g) });
                var t = Label(text, 12, null, th.FootText); t.Margin = new Thickness(6, 0, 0, 0); row.Children.Add(t);
                var b = Flat(row, th.SideHoverFoot); b.Height = 34; b.Padding = new Thickness(5, 0, 6, 0); b.Click += (_, _) => ShowMenu(b, items);
                DockPanel.SetDock(b, Dock.Right); foot.Children.Add(b);
            }
            Big("\uE7E8", "#D8452A", L.T("Spegni computer", "Turn Off Computer"), PowerItems());
            Big("\uF3B1", "#E5A02A", L.T("Disconnetti", "Log Off"), AccountItems());
            var fb = new Border { Background = th.Foot, Child = foot }; Grid.SetRow(fb, 3); root.Children.Add(fb);
            return root;
        }

        // ================================================================== shared by Windows 7 and XP
        Button allRow;
        TextBlock allText, allArrow;

        Button AllProgramsRow()
        {
            bool xp = th.Skin == Skin.WinXP;
            var row = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = xp ? HorizontalAlignment.Center : HorizontalAlignment.Left };
            allText = Label("", 12, xp ? FontWeights.Bold : FontWeights.Normal);
            allArrow = Glyph("", xp ? 11 : 9); allArrow.Foreground = xp ? Brushes.White : th.Text;
            FrameworkElement ar = xp ? new Border { Width = 22, Height = 22, CornerRadius = new CornerRadius(3), Background = Gradient("#6FC36A", "#3C9A3C", "#2A7A2A"), Child = Center(allArrow) } : allArrow;
            if (xp) { allText.Margin = new Thickness(0, 0, 10, 0); row.Children.Add(allText); row.Children.Add(ar); }
            else { allArrow.Margin = new Thickness(6, 0, 12, 0); row.Children.Add(ar); row.Children.Add(allText); }
            var b = Flat(row, th.TileHover); b.Height = 32; b.Margin = new Thickness(6, 2, 6, 0);
            if (xp) b.HorizontalContentAlignment = HorizontalAlignment.Center;
            b.Click += (_, _) => { bool all = !(showAll || currentCategory != null || search.Text.Length > 0); GoHome(); showAll = all; Render(); };
            return b;
        }

        void UpdateAllRow(bool home)
        {
            if (allText == null) return;
            allText.Text = home ? L.T("Tutti i programmi", "All Programs") : L.T("Indietro", "Back");
            allArrow.Text = home ? "\uE768" : "\uE76B";
        }

        FrameworkElement HomeClassic()
        {
            var sp = new StackPanel { Margin = new Thickness(6, 8, 6, 2) };
            var pins = Usage.Pins();
            bool guess = pins.Count == 0;
            if (guess) pins = Usage.Top(2);   // browser and mail on top, as they used to be
            foreach (var a in pins.Take(5)) sp.Children.Add(AppRow(a, 32, 42, false, true));
            sp.Children.Add(Line(th.Border));
            foreach (var a in Usage.Top(12).Where(a => !pins.Contains(a)).Take(Math.Max(3, 10 - Math.Min(pins.Count, 5)))) sp.Children.Add(AppRow(a, 32, 42));
            return Scroll(sp);
        }

        /// <summary>"All Programs": the categories as folders that open in place.</summary>
        FrameworkElement Tree()
        {
            var sp = new StackPanel { Margin = new Thickness(6, 8, 6, 2) };
            foreach (var (key, apps) in ByCategory())
            {
                var inside = new StackPanel { Visibility = Visibility.Collapsed, Margin = new Thickness(18, 0, 0, 4) };
                var b = Flat(IconText(PackIcons.Get("Cartelle\\Cartella.ico", 20) ?? PackIcons.Get("Cartelle\\Documenti.ico", 20), 20, Categories.Title(key) + "  (" + apps.Count + ")"), th.TileHover); b.Height = 28; b.Padding = new Thickness(4, 0, 4, 0);
                b.Click += (_, _) =>
                {
                    if (inside.Children.Count == 0) { foreach (var a in apps) inside.Children.Add(AppRow(a, 20, 28)); foreach (var t in SectionRows(key, 28)) inside.Children.Add(t); }
                    inside.Visibility = inside.IsVisible ? Visibility.Collapsed : Visibility.Visible;
                };
                sp.Children.Add(b); sp.Children.Add(inside);
            }
            return Scroll(sp);
        }

        void Places(StackPanel sp, double height, bool icons)
        {
            void Link(string icon, string text, Action open, bool strong = false)
            {
                var weight = icons && strong ? FontWeights.Bold : FontWeights.Normal;
                var b = Flat(icons ? IconText(PackIcons.Get(icon, 24), 24, text, weight, th.SideText) : Label(text, 13, weight, th.SideText), th.SideHover);
                b.Height = height; b.Padding = new Thickness(8, 0, 6, 0); b.Click += (_, _) => { Hide(); open(); };
                sp.Children.Add(b);
            }
            if (!icons) Link(null, UserName(), () => Run("explorer.exe", "\"" + Environment.GetFolderPath(Environment.SpecialFolder.UserProfile) + "\""), true);
            Link("Cartelle\\Documenti.ico", L.T("Documenti", "Documents"), () => Run("explorer.exe", "shell:Personal"), true);
            Link("Cartelle\\Immagini.ico", L.T("Immagini", "Pictures"), () => Run("explorer.exe", "shell:My Pictures"), true);
            Link("Cartelle\\Musica.ico", L.T("Musica", "Music"), () => Run("explorer.exe", "shell:My Music"), true);
            Link("Cartelle\\Download.ico", "Download", () => Run("explorer.exe", "shell:Downloads"), true);
            sp.Children.Add(Line(th.SideText, 0.3));
            Link("Dispositivi\\Questo-PC.ico", icons ? L.T("Risorse del computer", "My Computer") : "Computer", () => Run("explorer.exe", "shell:MyComputerFolder"), true);
            Link("Pannello\\Sistema.ico", L.T("Proprietà del computer", "Computer properties"), Program.OpenPanel<ComputerWindow>);
            sp.Children.Add(Line(th.SideText, 0.3));
            Link("Comandi\\Pannello-di-controllo.ico", L.T("Pannello di controllo", "Control Panel"), () => Run("control.exe", ""));
            Link("Dispositivi\\Stampante.ico", L.T("Dispositivi e stampanti", "Devices and Printers"), () => Open("ms-settings:printers"));
            Link("Pannello\\Programmi-predefiniti.ico", L.T("Programmi predefiniti", "Default Programs"), () => Open("ms-settings:defaultapps"));
            Link("Comandi\\Esegui.ico", L.T("Esegui...", "Run..."), () => Run("explorer.exe", "shell:::{2559a1f3-21d7-11d4-bdaf-00c04f60b9f0}"));
        }

        /// <summary>The small OGD buttons: theme, which Start menu to use, OGD settings.</summary>
        FrameworkElement OgdTools(Brush color, Brush hover)
        {
            var sp = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Center };
            Button Tool(string glyph, string tip, Action<FrameworkElement> act)
            {
                var g = Glyph(glyph, 14); g.Foreground = color;
                var b = Flat(g, hover); b.Width = b.Height = 32; b.Padding = new Thickness(0); b.HorizontalContentAlignment = HorizontalAlignment.Center; b.ToolTip = tip;
                b.Click += (_, _) => act(b); sp.Children.Add(b); return b;
            }
            Tool("\uE771", L.T("Cambia tema", "Change theme"), SkinMenu);
            choiceButton = Tool("\uE8AB", "", _ => SwitchStart());
            Tool("\uE90F", L.T("Impostazioni OGD", "OGD Settings"), _ => OgdSettings());
            return sp;
        }

        // ================================================================== small pieces
        static string Letter(string name)
        {
            string n = Finder.Norm(name);
            return n.Length > 0 && n[0] is >= 'a' and <= 'z' ? char.ToUpperInvariant(n[0]).ToString() : "#";
        }

        static IEnumerable<(string key, List<AppEntry> apps)> ByCategory() =>
            Usage.Sections().Select(k => (k, AppCatalog.Apps.Where(a => a.Category == k).ToList())).Where(t => t.Item2.Count > 0);

        static Grid Columns(params GridLength[] w) { var g = new Grid(); foreach (var x in w) g.ColumnDefinitions.Add(new ColumnDefinition { Width = x }); return g; }
        static Grid Rows(params GridLength[] h) { var g = new Grid(); foreach (var x in h) g.RowDefinitions.Add(new RowDefinition { Height = x }); return g; }
        static FrameworkElement Center(FrameworkElement e) { e.HorizontalAlignment = HorizontalAlignment.Center; e.VerticalAlignment = VerticalAlignment.Center; return e; }
        static Brush Brush(string c) { var b = new SolidColorBrush((Color)ColorConverter.ConvertFromString(c)); b.Freeze(); return b; }
        static Brush Ramp(Point end, string[] colors)
        {
            var g = new LinearGradientBrush { StartPoint = new Point(0, 0), EndPoint = end };
            for (int i = 0; i < colors.Length; i++) g.GradientStops.Add(new GradientStop((Color)ColorConverter.ConvertFromString(colors[i]), i / (double)(colors.Length - 1)));
            g.Freeze(); return g;
        }
        static Brush Gradient(params string[] c) => Ramp(new Point(0, 1), c);
        static Brush Across(params string[] c) => Ramp(new Point(1, 0), c);
        static FrameworkElement Line(Brush b, double opacity = 1) => new Border { Height = 1, Background = b, Opacity = opacity, Margin = new Thickness(8, 5, 8, 5) };

        TextBlock Label(string text, double size, FontWeight? weight = null, Brush color = null) => new()
        {
            Text = text, FontSize = size, FontWeight = weight ?? FontWeights.Normal, Foreground = color ?? th.Text,
            VerticalAlignment = VerticalAlignment.Center, TextTrimming = TextTrimming.CharacterEllipsis
        };

        FrameworkElement IconText(ImageSource icon, double size, string text, FontWeight? weight = null, Brush color = null, string sub = null)
        {
            var g = Columns(new GridLength(size + 10), new GridLength(1, GridUnitType.Star));
            if (icon != null) { var i = new Image { Source = icon, Width = size, Height = size, HorizontalAlignment = HorizontalAlignment.Left }; RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); g.Children.Add(i); }
            FrameworkElement t = Label(text, th.Skin is Skin.Win7 or Skin.WinXP ? 12 : 13, weight, color);
            if (sub != null) { var s = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; s.Children.Add(t); s.Children.Add(Label(sub, 11, null, th.SubText)); t = s; }
            Grid.SetColumn(t, 1); g.Children.Add(t);
            return g;
        }

        FrameworkElement GroupHead(string title, Action open, double size, string key = null)
        {
            var b = Flat(Label(title + (open != null ? "  ›" : ""), size), Brushes.Transparent); b.Padding = new Thickness(2, 0, 0, 0); b.Height = 32; b.HorizontalAlignment = HorizontalAlignment.Left;
            if (open != null) { b.ToolTip = L.T("Mostra tutte", "Show all"); b.Click += (_, _) => open(); } else b.IsHitTestVisible = false;
            if (key == null) return b;
            b.MouseRightButtonUp += (_, e) => { e.Handled = true; SectionMenu(b, key); };
            var line = new StackPanel { Orientation = Orientation.Horizontal };
            line.Children.Add(b);
            foreach (var (glyph, text, act) in SectionTools(key))
            {
                var t = Flat(Glyph(glyph, 11), th.TileHover); t.ToolTip = text; t.Height = t.Width = 26; t.Padding = new Thickness(0); t.HorizontalContentAlignment = HorizontalAlignment.Center; t.Opacity = 0.6;
                t.Click += (_, _) => act(); line.Children.Add(t);
            }
            return line;
        }

        /// <summary>2.0.1.11: what every section offers: choose its programs; the games also look for their clients.</summary>
        (string glyph, string text, Action act)[] SectionTools(string key)
        {
            var add = ("\uE710", L.T("Aggiungi app", "Add apps"), (Action)(() => { Hide(); var w = new PickerWindow(key); w.Show(); w.Activate(); }));
            return key is "Giochi" or Categories.Clients ? new[] { add, ("\uE721", L.T("Cerca client giochi", "Find game clients"), (Action)FindClients) } : new[] { add };
        }

        void FindClients()
        {
            int n = GameClients.Scan();
            homeView = allView = null;
            if (n > 0) { ShowCategory(Categories.Clients); return; }
            Hide();
            MessageBox.Show(L.T("Nessun client di giochi trovato su questo PC.", "No game client found on this PC."), "OGD Start", MessageBoxButton.OK, MessageBoxImage.Information);
        }

        IEnumerable<Button> SectionRows(string key, double height)
        {
            foreach (var (glyph, text, act) in SectionTools(key))
            {
                var g = Columns(new GridLength(30), new GridLength(1, GridUnitType.Star));
                g.Children.Add(Glyph(glyph, 13)); var t = Label(text, 13, null, th.SubText); Grid.SetColumn(t, 1); g.Children.Add(t);
                var b = Flat(g, th.TileHover); b.Height = height; b.Padding = new Thickness(6, 0, 6, 0); b.HorizontalContentAlignment = HorizontalAlignment.Stretch; b.Click += (_, _) => act();
                yield return b;
            }
        }

        Button AppTile(AppEntry a, double w, double h, Brush back, double gap, Slot slot = null)
        {
            var g = new Grid();
            bool small = h < 70; double px = small ? 28 : h > 200 ? 72 : h > 110 ? 48 : 36;
            var img = new Image { Source = a.Icon, Width = px, Height = px, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 0, small ? 0 : 14) };
            RenderOptions.SetBitmapScalingMode(img, BitmapScalingMode.HighQuality);
            g.Children.Add(img);
            var t = Label(a.Name, 11.5, null, Brushes.White); t.VerticalAlignment = VerticalAlignment.Bottom; t.Margin = new Thickness(7, 0, 5, 5); if (!small) g.Children.Add(t);
            var b = Flat(g, Lighter(back)); b.Background = back; b.Width = w; b.Height = h; b.Margin = new Thickness(0, 0, gap, gap); b.Padding = new Thickness(0); b.HorizontalContentAlignment = HorizontalAlignment.Stretch; b.VerticalContentAlignment = VerticalAlignment.Stretch;
            b.ToolTip = a.Name; b.Tag = a;
            Wire(b, a, slot);
            return b;
        }

        static Brush Lighter(Brush b)
        {
            if (b is not SolidColorBrush s) return b;
            byte M(byte v) => (byte)(v + (255 - v) * 0.18);
            var n = new SolidColorBrush(Color.FromRgb(M(s.Color.R), M(s.Color.G), M(s.Color.B))); n.Freeze(); return n;
        }

        Button AppRow(AppEntry a, double icon, double height, bool plate = false, bool strong = false)
        {
            var c = IconText(a.Icon, icon, a.Name, strong ? FontWeights.SemiBold : FontWeights.Normal);
            if (plate && c is Grid g && g.Children[0] is Image i)   // Windows 10 and 8: the icon sits on a small coloured square
            {
                g.Children.RemoveAt(0); i.Width = i.Height = icon - 10; i.HorizontalAlignment = HorizontalAlignment.Center;
                g.Children.Insert(0, new Border { Width = icon, Height = icon, Background = th.TileBack, Child = i, HorizontalAlignment = HorizontalAlignment.Left });
            }
            var b = Flat(c, th.TileHover); b.Height = height; b.Padding = new Thickness(6, 0, 6, 0); b.HorizontalContentAlignment = HorizontalAlignment.Stretch; b.ToolTip = a.Name;
            Wire(b, a);
            return b;
        }

        void Wire(Button b, AppEntry a, Slot slot = null)
        {
            b.Click += (_, _) => { Hide(); AppCatalog.Launch(a); };
            b.MouseRightButtonUp += (_, e) => { e.Handled = true; AppMenu(b, a, slot); };
            Draggable(b, a, slot);
        }
    }
}
