// OGD Modern Retro Theme - OGD Start: the tiles of the Windows 10 and Windows 8 themes (2.0.1.12).
// They are dragged where the user wants them, have four sizes, and the sections can change place.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;
using Microsoft.Win32;

namespace OGD.Start
{
    internal sealed partial class StartWindow
    {
        /// <summary>A group of tiles: its section, all its programs in order, how many of them it shows.</summary>
        internal sealed record Slot(string Key, List<AppEntry> Apps, int Limit, bool Sized);

        const string DragFormat = "OGD.Start.App";
        AppEntry dragged; string draggedFrom;
        ScrollViewer homeScroll;
        readonly List<(Button b, AppEntry a, Slot s)> tiles = new();
        string SkinKey => th.Skin == Skin.Win8 ? "win8" : "win10";

        /// <summary>Draws the home again and stays where the user had scrolled.</summary>
        void Redraw()
        {
            double x = homeScroll?.HorizontalOffset ?? 0, y = homeScroll?.VerticalOffset ?? 0;
            homeView = allView = null; Render();
            if (homeScroll != null) { homeScroll.ScrollToHorizontalOffset(x); homeScroll.ScrollToVerticalOffset(y); }
        }

        // ------------------------------------------------------------------ sizes
        // Measured in small tiles: a medium one is 2 x 2, as in Windows.
        static (int w, int h) Cells(string size) => size switch { "piccolo" => (1, 1), "largo" => (4, 2), "grande" => (4, 4), _ => (2, 2) };

        /// <summary>The first free place for each tile, row by row; null = no room.</summary>
        internal static List<(int x, int y)?> Pack(IEnumerable<(int w, int h)> sizes, int columns, int maxRows)
        {
            var taken = new HashSet<(int, int)>(); var result = new List<(int x, int y)?>();
            foreach (var (w, h) in sizes)
            {
                (int x, int y)? place = null;
                for (int y = 0; y + h <= maxRows && place == null; y++)
                    for (int x = 0; x + w <= columns && place == null; x++)
                        if (!Enumerable.Range(0, w * h).Any(i => taken.Contains((x + i % w, y + i / w)))) place = (x, y);
                if (place is (int px, int py)) for (int i = 0; i < w * h; i++) taken.Add((px + i % w, py + i / w));
                result.Add(place);
            }
            return result;
        }

        FrameworkElement Board(Slot s, double medium, double gap, int columns, int wider, int maxRows, Brush back, bool firstWide = false)
        {
            double pitch = (medium + gap) / 2;
            var shown = s.Apps.Take(s.Limit).ToList();
            var sizes = shown.Select((a, i) => Cells(Usage.TileSize(SkinKey, a) ?? (firstWide && i == 0 ? "largo" : null))).ToList();
            var places = Pack(sizes, columns, maxRows);
            if (wider > columns && places.Any(p => p == null)) { columns = wider; places = Pack(sizes, columns, maxRows); }
            var c = new Canvas { Width = columns * pitch, HorizontalAlignment = HorizontalAlignment.Left, Background = Brushes.Transparent };
            int rows = 0;
            for (int i = 0; i < shown.Count; i++)
            {
                if (places[i] is not (int x, int y)) continue;
                var b = AppTile(shown[i], sizes[i].w * pitch - gap, sizes[i].h * pitch - gap, back, 0, s);
                Canvas.SetLeft(b, x * pitch); Canvas.SetTop(b, y * pitch); c.Children.Add(b);
                rows = Math.Max(rows, y + sizes[i].h);
            }
            c.Height = rows * pitch;
            return c;
        }

        // ------------------------------------------------------------------ dragging
        void Draggable(Button b, AppEntry a, Slot s)
        {
            if (th.TwoColumns) return;   // Windows 7 and XP have lists, not tiles
            if (s?.Sized == true) tiles.Add((b, a, s));
            Point? from = null;
            b.PreviewMouseLeftButtonDown += (_, e) => from = e.GetPosition(b);
            b.PreviewMouseMove += (_, e) =>
            {
                if (from == null || e.LeftButton != MouseButtonState.Pressed) { from = null; return; }
                var d = e.GetPosition(b) - from.Value;
                if (Math.Abs(d.X) < 6 && Math.Abs(d.Y) < 6) return;
                from = null; e.Handled = true;
                b.ReleaseMouseCapture();   // no click at the end of the drag
                dragged = a; draggedFrom = s?.Key; b.Opacity = 0.4;
                try { DragDrop.DoDragDrop(b, new DataObject(DragFormat, a.Id), DragDropEffects.Move); }
                catch (Exception ex) { Log.Write("spostamento non riuscito: " + ex.Message); }
                finally { b.Opacity = 1; Mark(null, false); dragged = null; }
            };
        }

        Button marked;
        void Mark(Button b, bool after)
        {
            if (marked != null && marked != b) marked.BorderThickness = new Thickness(0);
            marked = b;
            if (b != null) { b.BorderBrush = th.Text; b.BorderThickness = after ? new Thickness(0, 0, 3, 0) : new Thickness(3, 0, 0, 0); }
        }

        void Droppable(Panel area, Slot s)
        {
            area.AllowDrop = true; area.Background ??= Brushes.Transparent;
            (Button b, AppEntry a, bool after) Under(DragEventArgs e)
            {
                for (var o = e.OriginalSource as DependencyObject; o != null && o != area; o = VisualTreeHelper.GetParent(o))
                    if (o is Button b && b.Tag is AppEntry a) return (b, a, e.GetPosition(b).X > b.ActualWidth / 2);
                return (null, null, false);
            }
            area.DragOver += (_, e) =>
            {
                bool ours = dragged != null && e.Data.GetDataPresent(DragFormat);
                e.Effects = ours ? DragDropEffects.Move : DragDropEffects.None; e.Handled = true;
                if (!ours) return;
                var (b, a, after) = Under(e); Mark(a == dragged ? null : b, after);
                NearEdge(e);
            };
            area.DragLeave += (_, _) => Mark(null, false);
            area.Drop += (_, e) =>
            {
                e.Handled = true;
                if (dragged is not AppEntry a || !e.Data.GetDataPresent(DragFormat)) return;
                var (_, target, after) = Under(e); string from = draggedFrom;
                // After the drag has ended: the tiles are about to be drawn again.
                Dispatcher.BeginInvoke(new Action(() => DropOn(s, a, from, target, after)));
            };
        }

        /// <summary>Near the edge the home scrolls, to reach the sections that are not in sight.</summary>
        void NearEdge(DragEventArgs e)
        {
            if (homeScroll == null) return;
            var p = e.GetPosition(homeScroll);
            if (th.Skin == Skin.Win8) { if (p.X < 60) homeScroll.ScrollToHorizontalOffset(homeScroll.HorizontalOffset - 24); else if (p.X > homeScroll.ActualWidth - 60) homeScroll.ScrollToHorizontalOffset(homeScroll.HorizontalOffset + 24); }
            else if (p.Y < 40) homeScroll.ScrollToVerticalOffset(homeScroll.VerticalOffset - 16);
            else if (p.Y > homeScroll.ActualHeight - 40) homeScroll.ScrollToVerticalOffset(homeScroll.VerticalOffset + 16);
        }

        internal void DropOn(Slot s, AppEntry a, string from, AppEntry target, bool after)
        {
            if (a == target) return;
            // Windows 8 makes the first tile wide by itself: once the user puts things in order, it keeps that size.
            if (th.Skin == Skin.Win8 && s.Sized && s.Key != Usage.PinKey && !Usage.HasOrder(s.Key) && s.Apps.Count > 2 && Usage.TileSize(SkinKey, s.Apps[0]) == null) Usage.SetTileSize(SkinKey, s.Apps[0], "largo");
            var list = s.Apps.Where(x => x != a).ToList();
            int i = target != null ? list.IndexOf(target) + (after ? 1 : 0) : Math.Min(list.Count, s.Limit - 1);   // on the empty part: last of those in sight
            list.Insert(Math.Clamp(i, 0, list.Count), a);
            if (s.Key == Usage.PinKey) Usage.SetPins(list);
            else
            {
                if (a.Category != s.Key) AppCatalog.Move(a, s.Key);
                if (from == Usage.PinKey) Usage.Pin(a, false);
                Usage.SetOrder(s.Key, list.Select(x => x.Id));
            }
            Redraw();
        }

        // ------------------------------------------------------------------ menus
        void TileItems(ContextMenu m, AppEntry a, Slot s)
        {
            if (s == null) return;
            if (s.Sized)
            {
                var size = new MenuItem { Header = L.T("Ridimensiona", "Resize") };
                string now = Usage.TileSize(SkinKey, a);
                foreach (var (key, text) in new[] { ("piccolo", L.T("Piccolo", "Small")), ("medio", L.T("Medio", "Medium")), ("largo", L.T("Largo", "Wide")), ("grande", L.T("Grande", "Large")) })
                {
                    var mi = new MenuItem { Header = text, IsCheckable = true, IsChecked = key == now };
                    mi.Click += (_, _) => { Usage.SetTileSize(SkinKey, a, key); Redraw(); };
                    size.Items.Add(mi);
                }
                m.Items.Add(size);
            }
        }

        void SectionMenu(FrameworkElement anchor, string key)
        {
            var m = new ContextMenu();
            void Item(string text, Action act, bool on = true) { var i = new MenuItem { Header = text, IsEnabled = on }; i.Click += (_, _) => act(); m.Items.Add(i); }
            var shown = ByCategory().Select(t => t.key).ToList(); int at = shown.IndexOf(key);
            void Step(int d) { shown.RemoveAt(at); shown.Insert(at + d, key); Usage.SetOrder(Usage.SectionKey, shown); Redraw(); }
            Item(L.T("Sposta la sezione prima", "Move section back"), () => Step(-1), at > 0);
            Item(L.T("Sposta la sezione dopo", "Move section forward"), () => Step(1), at >= 0 && at < shown.Count - 1);
            Item(L.T("Ordina per uso (automatico)", "Sort by use (automatic)"), () => { Usage.SetOrder(key, null); Redraw(); }, Usage.HasOrder(key));
            m.Items.Add(new Separator());
            foreach (var (_, text, act) in SectionTools(key)) Item(text, act);
            OpenMenu(anchor, m);
        }

        // ------------------------------------------------------------------ size of the menu (Windows 10)
        const string SizeKey = @"Software\OGD\RetroShell\Start";
        static Size SavedSize(double w, double h)
        {
            try { using var k = Registry.CurrentUser.OpenSubKey(SizeKey); if (k?.GetValue("Width10") is int sw && k.GetValue("Height10") is int sh && sw is >= 640 and <= 8000 && sh is >= 420 and <= 8000) return new Size(sw, sh); } catch { }
            return new Size(w, h);
        }

        /// <summary>The top and the right edge change the size, as in Windows 10.</summary>
        void Resizable(Grid root)
        {
            var look = new ControlTemplate(typeof(Thumb)); var bd = new FrameworkElementFactory(typeof(Border)); bd.SetValue(Border.BackgroundProperty, Brushes.Transparent); look.VisualTree = bd;
            Thumb Edge(HorizontalAlignment h, VerticalAlignment v, Cursor c, Action<DragDeltaEventArgs> move)
            {
                var t = new Thumb { Template = look, HorizontalAlignment = h, VerticalAlignment = v, Cursor = c, Focusable = false };
                t.DragDelta += (_, e) => move(e);
                t.DragCompleted += (_, _) => { try { using var k = Registry.CurrentUser.CreateSubKey(SizeKey); k.SetValue("Width10", (int)Width, RegistryValueKind.DWord); k.SetValue("Height10", (int)Height, RegistryValueKind.DWord); } catch (Exception ex) { Log.Write("dimensioni non salvate: " + ex.Message); } };
                Grid.SetColumnSpan(t, 2); Panel.SetZIndex(t, 10); root.Children.Add(t); return t;
            }
            Edge(HorizontalAlignment.Stretch, VerticalAlignment.Top, Cursors.SizeNS, e =>
            {
                var wa = SystemParameters.WorkArea; double h = Math.Clamp(Height - e.VerticalChange, Math.Min(420, wa.Height), wa.Height);
                Top = wa.Bottom - h; Height = h;
            }).Height = 5;
            Edge(HorizontalAlignment.Right, VerticalAlignment.Stretch, Cursors.SizeWE, e =>
            {
                var wa = SystemParameters.WorkArea; bool left = Left <= wa.Left + 1;   // else it is centred and grows on both sides
                double w = Math.Clamp(Width + e.HorizontalChange * (left ? 1 : 2), Math.Min(640, wa.Width), wa.Width);
                if (!left) Left = wa.Left + (wa.Width - w) / 2;
                Width = w;
            }).Width = 4;
        }

        // ------------------------------------------------------------------ for the check on the CI
        /// <summary>Two neighbouring tiles of one section, in sight: their centres on the screen.</summary>
        internal (Slot s, AppEntry a, AppEntry b, Point pa, Point pb)? PairForTest()
        {
            foreach (var g in tiles.Where(t => t.b.IsVisible).GroupBy(t => t.s))
            {
                var l = g.Take(2).ToList(); if (l.Count < 2) continue;
                l[0].b.BringIntoView(); UpdateLayout();
                Point At(Button b, double x) => b.PointToScreen(new Point(b.ActualWidth * x, b.ActualHeight / 2));
                return (g.Key, l[0].a, l[1].a, At(l[0].b, 0.5), At(l[1].b, 0.8));
            }
            return null;
        }
    }
}
