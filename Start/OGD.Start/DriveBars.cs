// OGD RetroShell - OGD Start: space bar on the drive icons (2.0.1.13 DEV).
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Windows draws the used-space bar only in the Tiles and Content views. Here the bar is drawn INSIDE the
// drive icon, so it is there at every icon size and in every view (desktop too):
// - the space is measured for real (GetDiskFreeSpaceEx through DriveInfo: used = total - available to the
//   user, the same figures File Explorer shows) every 60 seconds; the icon is redrawn when the used share
//   or the free space really moved (see NeedsDrawing); red when less than 10% is free, like File Explorer;
// - the starting image is the icon the drive has now (Google Drive, our system disk icon...), captured once;
// - the icon is set per user (HKCU\Software\Classes\Applications\Explorer.exe\Drives\<letter>\DefaultIcon,
//   which wins over the others). The previous value of every drive is saved and put back exactly;
//   keys we did not create are never deleted.
// Nothing is injected anywhere: a normal process of the user writes icons and one registry value.
// 27/12/2026: no process of its own any more, it is a thread of the resident OGD-Start.exe (Program.cs).
//   OGD-Start.exe --barre-dischi-stop         stops the bars, the rest goes on (icons stay)
//   OGD-Start.exe --barre-dischi-ripristina   stops them and puts back every original icon
//   OGD-Start.exe --barre-dischi-prova <dir>  draws test icons in <dir> (25/50/75/95% and the real one); no registry
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text.Json;
using System.Threading;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using Microsoft.Win32;

namespace OGD.Start
{
    internal static class DriveBars
    {
        const string MutexName = @"Local\OGD.RetroShell.DriveBars";
        const string StopEvent = @"Local\OGD.RetroShell.DriveBars.Stop";
        const string KeyRoot = @"Software\Classes\Applications\Explorer.exe\Drives";
        static readonly int[] Sizes = { 16, 20, 24, 32, 40, 48, 64, 96, 128, 256 };
        static string Dir => Path.Combine(Paths.Root, "DriveBars");
        static string StateFile => Path.Combine(Dir, "stato.json");

        internal sealed class DriveState
        {
            public string Letter { get; set; }
            public uint Serial { get; set; }
            public bool KeyExisted { get; set; }          // HKCU ...\Drives\<letter> was there before us
            public bool IconExisted { get; set; }         // ...\DefaultIcon (default value) was there before us
            public string PrevValue { get; set; }
            public bool PrevExpand { get; set; }          // REG_EXPAND_SZ
            public string Base { get; set; }              // png of the original icon, 256 px
            public string Icon { get; set; }              // our current .ico
            public int Pct { get; set; } = -1;
            public bool Red { get; set; }
            public string Text { get; set; }              // 2.0.0.5: "free / total" written in the large frames
            public long DrawnFree { get; set; }           // 2.0.1.3: free bytes and time of the last drawing
            public DateTime DrawnUtc { get; set; }
        }

        // ---------------- entry points ----------------

        public static int Command(string a0, string[] args)
        {
            switch (a0)
            {
                case "--barre-dischi-stop": Stop(); return 0;
                case "--barre-dischi-ripristina": Stop(); return RestoreAll() ? 0 : 1;
                case "--barre-dischi-prova": return Test(args.Length > 1 ? args[1] : Path.Combine(Path.GetTempPath(), "ogd-barre-dischi"));
            }
            return 2;
        }

        /// <summary>Starts the bars on their own thread (single-threaded: shell icons and WPF drawings need it).</summary>
        public static void Start(Action ended)
        {
            var t = new Thread(() =>
            {
                try { Run(); }
                catch (Exception ex) { Log.Write("barre dischi fermate: " + ex); }
                ended();
            }) { IsBackground = true, Name = "Barre dischi" };
            t.SetApartmentState(ApartmentState.STA);
            t.Start();
        }

        static void Run()
        {
            using var mutex = new Mutex(false, MutexName);
            // Someone else has them (the separate program of the versions before, about to be closed): wait a little.
            try { if (!mutex.WaitOne(TimeSpan.FromSeconds(15))) { Log.Write("barre dischi: gia attive in un altro programma"); return; } }
            catch (AbandonedMutexException) { }
            using var stop = new EventWaitHandle(false, EventResetMode.AutoReset, StopEvent);
            Log.Write("Barre dischi avviate");
            var state = Load();
            do
            {
                try { Update(state); }
                catch (Exception ex) { Log.Write("barre dischi: " + ex.Message); }
            } while (!stop.WaitOne(TimeSpan.FromMinutes(SlowPc() ? 10 : 1)));
            Log.Write("Barre dischi chiuse");
            mutex.ReleaseMutex();
        }

        /// <summary>2.0.1.11: "PC legacy", chosen in the app: the space is measured every 10 minutes instead of every minute.</summary>
        internal static bool SlowPc()
        {
            try { using var k = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(@"Software\OGD\RetroShell"); return k?.GetValue("SlowPC") is int v && v == 1; }
            catch { return false; }
        }

        /// <summary>Stops the bars, in this process or in another one, and waits until the last drawing is saved.</summary>
        public static void Stop()
        {
            if (EventWaitHandle.TryOpenExisting(StopEvent, out var ev)) { ev.Set(); ev.Dispose(); }
            // Wait until the resident instance has released its mutex (at most 10 s).
            if (Mutex.TryOpenExisting(MutexName, out var m))
            {
                try { if (m.WaitOne(TimeSpan.FromSeconds(10))) m.ReleaseMutex(); }
                catch (AbandonedMutexException) { }
                finally { m.Dispose(); }
            }
        }

        // ---------------- measuring and updating ----------------

        internal readonly record struct Usage(string Letter, uint Serial, long Total, long Free, int Pct)
        {
            // Red exactly like File Explorer: less than 10% free, without rounding.
            public bool Red => Free * 10 < Total;
            // 2.0.0.5: free and total space, written inside the bar of the large frames (Windows writes it only in
            // the Tiles view). Free first, like File Explorer ("221 GB available of 462 GB"): "221/462 GB".
            public string Text => SpaceText(Free, Total, true);
        }

        // precise = one decimal everywhere ("221,4/462,0 GB"); otherwise the short form ("221/462 GB").
        internal static string SpaceText(long free, long total, bool precise = false)
        {
            var it = System.Globalization.CultureInfo.GetCultureInfo("it-IT");
            static (double v, string u) Unit(double gb) => gb >= 1000 ? (gb / 1024, "TB") : (gb, "GB");
            string Num(double v, System.Globalization.CultureInfo c) => v.ToString(precise || v < 10 ? "0.0" : "0", c);
            var (fv, fu) = Unit(free / 1073741824.0);
            var (tv, tu) = Unit(total / 1073741824.0);
            // Same unit: "221/462 GB"; different units: "229 GB/3,6 TB".
            return fu == tu ? $"{Num(fv, it)}/{Num(tv, it)} {tu}" : $"{Num(fv, it)} {fu}/{Num(tv, it)} {tu}";
        }

        internal static List<Usage> Measure()
        {
            var list = new List<Usage>();
            foreach (var d in DriveInfo.GetDrives())
            {
                try
                {
                    if (d.DriveType is DriveType.CDRom or DriveType.NoRootDirectory or DriveType.Unknown || !d.IsReady) continue;
                    long total = d.TotalSize, free = d.AvailableFreeSpace;
                    if (total <= 0) continue;
                    int pct = (int)Math.Round(100.0 * (total - free) / total);
                    list.Add(new Usage(d.Name.Substring(0, 1).ToUpperInvariant(), Serial(d.Name), total, free, Math.Clamp(pct, 0, 100)));
                }
                catch { }
            }
            return list;
        }

        // 2.0.1.3: every drawing makes File Explorer reload its icons, and a tenth of a GB was enough: about 1300 times in
        // three days. Now: at once when it turns red (or back), when the bar moves by a point or the free space by 1 GB;
        // smaller changes at most every half hour.
        internal static bool NeedsDrawing(DriveState st, Usage u, DateTime utc)
        {
            if (st.Red != u.Red || st.DrawnUtc == default) return true;
            long moved = Math.Abs(st.DrawnFree - u.Free);
            if (st.Pct != u.Pct && moved >= u.Total / 400) return true;   // not when it only swings around a half point
            if (moved >= 1L << 30) return true;
            return (st.Pct != u.Pct || st.Text != u.Text) && (utc - st.DrawnUtc >= TimeSpan.FromMinutes(30) || utc < st.DrawnUtc);
        }

        static void Update(Dictionary<string, DriveState> state)
        {
            var now = Measure();
            bool changed = false;
            foreach (var u in now)
            {
                state.TryGetValue(u.Letter, out var st);
                if (st != null && st.Serial != u.Serial)
                {
                    // Another volume took this letter: original icon back, then it is treated as new.
                    if (!Restore(st)) continue;   // tried again in a minute
                    state.Remove(u.Letter); st = null; changed = true;
                }
                if (st == null)
                {
                    st = Backup(u.Letter); st.Serial = u.Serial;
                    st.Base = CaptureBase(u.Letter, u.Serial);
                    if (st.Base == null) continue;
                    state[u.Letter] = st; changed = true;
                }
                if (!NeedsDrawing(st, u, DateTime.UtcNow) && st.Icon != null && File.Exists(st.Icon) && OurValueIsSet(st)) continue;
                // The file name changes with the text too: File Explorer caches icons by file name.
                string tag = new string(u.Text.Where(char.IsLetterOrDigit).ToArray());
                string ico = Path.Combine(Dir, $"{u.Letter}-{u.Serial:X8}-{u.Pct}{(u.Red ? "r" : "")}-{tag}.ico");
                File.WriteAllBytes(ico, BuildIcon(LoadPng(st.Base), u.Pct, u.Red, u.Text));
                SetValue(u.Letter, ico);
                if (st.Icon != null && !st.Icon.Equals(ico, StringComparison.OrdinalIgnoreCase)) TryDelete(st.Icon);
                Log.Write($"barre dischi: {u.Letter}: {u.Pct}% usato ({Gb(u.Total - u.Free)} di {Gb(u.Total)}, {Gb(u.Free)} disponibili)");
                st.Icon = ico; st.Pct = u.Pct; st.Red = u.Red; st.Text = u.Text; st.DrawnFree = u.Free; st.DrawnUtc = DateTime.UtcNow; changed = true;
                Notify(u.Letter);
            }
            // Drives that are gone: their original icon back (a new device with that letter starts again).
            foreach (var gone in state.Keys.Where(l => now.All(u => u.Letter != l)).ToList())
            {
                if (Restore(state[gone])) { state.Remove(gone); changed = true; }
            }
            if (changed) Save(state);
        }

        static string Gb(long b) => (b / 1073741824.0).ToString("0.0") + " GB";

        // ---------------- registry ----------------

        static DriveState Backup(string letter)
        {
            var st = new DriveState { Letter = letter };
            using var k = Registry.CurrentUser.OpenSubKey(KeyRoot + "\\" + letter);
            st.KeyExisted = k != null;
            using var di = Registry.CurrentUser.OpenSubKey(KeyRoot + "\\" + letter + "\\DefaultIcon");
            var v = di?.GetValue("", null, RegistryValueOptions.DoNotExpandEnvironmentNames);
            if (v is string s && !IsOurs(s))
            {
                st.IconExisted = true; st.PrevValue = s;
                st.PrevExpand = di.GetValueKind("") == RegistryValueKind.ExpandString;
            }
            return st;
        }

        static bool IsOurs(string v) => v != null && v.StartsWith(Dir + "\\", StringComparison.OrdinalIgnoreCase);

        static bool OurValueIsSet(DriveState st)
        {
            using var di = Registry.CurrentUser.OpenSubKey(KeyRoot + "\\" + st.Letter + "\\DefaultIcon");
            return di?.GetValue("") is string s && s.Equals(st.Icon, StringComparison.OrdinalIgnoreCase);
        }

        static void SetValue(string letter, string ico)
        {
            using var di = Registry.CurrentUser.CreateSubKey(KeyRoot + "\\" + letter + "\\DefaultIcon");
            di.SetValue("", ico, RegistryValueKind.String);
        }

        static bool Restore(DriveState st)
        {
            try
            {
                string path = KeyRoot + "\\" + st.Letter;
                using (var di = Registry.CurrentUser.OpenSubKey(path + "\\DefaultIcon", true))
                {
                    var cur = di?.GetValue("", null, RegistryValueOptions.DoNotExpandEnvironmentNames) as string;
                    if (di != null && (cur == null || IsOurs(cur)))
                    {
                        if (st.IconExisted) di.SetValue("", st.PrevValue ?? "", st.PrevExpand ? RegistryValueKind.ExpandString : RegistryValueKind.String);
                        else di.DeleteValue("", false);
                    }
                }
                if (!st.IconExisted) DeleteIfEmpty(path + "\\DefaultIcon");
                if (!st.KeyExisted) DeleteIfEmpty(path);
                Notify(st.Letter);
                Log.Write($"barre dischi: {st.Letter}: icona originale rimessa");
            }
            catch (Exception ex) { Log.Write($"barre dischi: {st.Letter}: ripristino non riuscito: {ex.Message}"); return false; }
            TryDelete(st.Icon);
            TryDelete(st.Base);
            return true;
        }

        static void DeleteIfEmpty(string path)
        {
            using (var k = Registry.CurrentUser.OpenSubKey(path))
                if (k == null || k.SubKeyCount > 0 || k.ValueCount > 0) return;
            Registry.CurrentUser.DeleteSubKey(path, false);
        }

        // 2.0.1.3: a drive that could not be put back stays in the state file, so it can be tried again.
        static bool RestoreAll()
        {
            var state = Load();
            foreach (var l in state.Keys.ToList()) if (Restore(state[l])) state.Remove(l);
            if (state.Count > 0) { Save(state); Log.Write("barre dischi: icone non rimesse: " + string.Join(", ", state.Keys)); return false; }
            TryDelete(StateFile); TryDelete(StateFile + ".bak");
            try { foreach (var f in Directory.EnumerateFiles(Dir, "*.ico").Concat(Directory.EnumerateFiles(Dir, "*.png"))) TryDelete(f); } catch { }
            Log.Write("barre dischi: tutte le icone originali rimesse");
            return true;
        }

        // ---------------- original icon ----------------

        // The drive's icon as File Explorer shows it now, 256 px, saved as png. When our icon is the active one,
        // the original value goes back first (a moment), so we never capture our own drawing.
        static string CaptureBase(string letter, uint serial)
        {
            using (var di = Registry.CurrentUser.OpenSubKey(KeyRoot + "\\" + letter + "\\DefaultIcon"))
                if (di?.GetValue("") is string cur && IsOurs(cur))
                {
                    var tmp = Backup(letter); // value is ours: tmp only knows whether the key existed
                    var saved = Load().GetValueOrDefault(letter) ?? tmp;
                    Restore(new DriveState { Letter = letter, KeyExisted = true, IconExisted = saved.IconExisted, PrevValue = saved.PrevValue, PrevExpand = saved.PrevExpand });
                    Thread.Sleep(1500);
                }
            var bmp = ShellIcon(letter + ":\\", 256);
            if (bmp == null) { Log.Write($"barre dischi: {letter}: icona del disco non letta"); return null; }
            Directory.CreateDirectory(Dir);
            string png = Path.Combine(Dir, $"base-{letter}-{serial:X8}.png");
            var enc = new PngBitmapEncoder(); enc.Frames.Add(BitmapFrame.Create(bmp));
            using (var f = File.Create(png)) enc.Save(f);
            return png;
        }

        static BitmapSource LoadPng(string file)
        {
            var b = new BitmapImage();
            b.BeginInit(); b.CacheOption = BitmapCacheOption.OnLoad; b.UriSource = new Uri(file); b.EndInit(); b.Freeze();
            return b;
        }

        // ---------------- drawing ----------------

        static readonly Color Track = Color.FromRgb(0xE6, 0xE6, 0xE6), Edge = Color.FromRgb(0x8C, 0x8C, 0x8C);
        static readonly Color Normal = Color.FromRgb(0x26, 0xA0, 0xDA), Full = Color.FromRgb(0xDA, 0x26, 0x26);
        // 2.0.0.8: the traffic-light colours of the OGD drive gauge (Windhawk/mods/ogd-dischi.wh.cpp, UsedColor),
        // same thresholds on the used share: under 30% green, 30-50% blue, 50-65% yellow, 65-80% dark yellow,
        // 80-90% orange red, red when less than 10% is free.
        static readonly Color Green = Color.FromRgb(0x3B, 0xAA, 0x4A), Yellow = Color.FromRgb(0xF0, 0xC4, 0x1B),
            DarkYellow = Color.FromRgb(0xD9, 0x96, 0x00), OrangeRed = Color.FromRgb(0xE8, 0x5A, 0x24);
        static Color UsedColor(int pct, bool red) =>
            red ? Full : pct < 30 ? Green : pct < 50 ? Normal : pct < 65 ? Yellow : pct < 80 ? DarkYellow : OrangeRed;

        internal static byte[] BuildIcon(BitmapSource baseIcon, int pct, bool red, string text = null)
        {
            var frames = Sizes.Select(s => Png(Render(baseIcon, s, pct, red, text))).ToList();
            using var ms = new MemoryStream();
            using var w = new BinaryWriter(ms);
            w.Write((ushort)0); w.Write((ushort)1); w.Write((ushort)frames.Count);
            int offset = 6 + 16 * frames.Count;
            for (int i = 0; i < frames.Count; i++)
            {
                int s = Sizes[i];
                w.Write((byte)(s >= 256 ? 0 : s)); w.Write((byte)(s >= 256 ? 0 : s)); w.Write((byte)0); w.Write((byte)0);
                w.Write((ushort)1); w.Write((ushort)32); w.Write(frames[i].Length); w.Write(offset);
                offset += frames[i].Length;
            }
            foreach (var f in frames) w.Write(f);
            w.Flush();
            return ms.ToArray();
        }

        // From this size up the bar is taller and carries the free/total text (2.0.0.5).
        const int TextFrom = 64;
        static readonly Typeface TextFace = new(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.SemiBold, FontStretches.Normal);

        internal static BitmapSource Render(BitmapSource baseIcon, int s, int pct, bool red, string text = null)
        {
            bool withText = !string.IsNullOrEmpty(text) && s >= TextFrom;
            int h = Math.Max(2, (int)Math.Round(s * (withText ? 0.17 : 0.11)));   // bar height
            int m = s >= 32 ? (int)Math.Round(s * 0.06) : 1;         // side and bottom margin
            int barY = s - m - h;
            int gap = Math.Max(1, (int)Math.Round(s * 0.03));
            int area = barY - gap;                                    // the drive image goes above the bar
            var dv = new DrawingVisual();
            RenderOptions.SetBitmapScalingMode(dv, BitmapScalingMode.HighQuality);
            using (var dc = dv.RenderOpen())
            {
                dc.DrawImage(baseIcon, new Rect((s - area) / 2.0, 0, area, area));
                int bw = s - 2 * m;
                bool edge = s >= 24;
                dc.DrawRectangle(new SolidColorBrush(edge ? Edge : Track), null, new Rect(m, barY, bw, h));
                var inner = edge ? new Rect(m + 1, barY + 1, Math.Max(0, bw - 2), Math.Max(0, h - 2)) : new Rect(m, barY, bw, h);
                dc.DrawRectangle(new SolidColorBrush(Track), null, inner);
                double fill = Math.Round(inner.Width * pct / 100.0);
                if (pct > 0 && fill < 1) fill = 1;
                if (fill > 0) dc.DrawRectangle(new SolidColorBrush(UsedColor(pct, red)), null, new Rect(inner.X, inner.Y, fill, inner.Height));
                if (withText) DrawBarText(dc, text, inner);
            }
            var rtb = new RenderTargetBitmap(s, s, 96, 96, PixelFormats.Pbgra32);
            rtb.Render(dv);
            rtb.Freeze();
            return rtb;
        }

        // Dark text with a light outline, centred in the bar: readable on the blue, red and grey parts alike.
        // The font shrinks until the text fits the bar.
        static void DrawBarText(DrawingContext dc, string text, Rect bar)
        {
            // The precise text ("221,4/462,0 GB") when it fits at a readable size, else without decimals.
            var ft = FitText(text, bar, bar.Height * 0.62);
            if (ft == null) ft = FitText(Shorten(text), bar, 5);
            double size = ft.Height / 1.33;
            var origin = new Point(bar.X + (bar.Width - ft.Width) / 2, bar.Y + (bar.Height - ft.Height) / 2);
            var geo = ft.BuildGeometry(origin);
            dc.DrawGeometry(null, new Pen(new SolidColorBrush(Color.FromArgb(0xD0, 0xFF, 0xFF, 0xFF)), Math.Max(1.5, size / 6)) { LineJoin = PenLineJoin.Round }, geo);
            dc.DrawGeometry(new SolidColorBrush(Color.FromRgb(0x14, 0x14, 0x14)), null, geo);
        }

        // Largest font (from 80% of the bar height down to min) at which the text fits the bar; null if it never does
        // (with min = 5 the smallest one is returned anyway).
        static FormattedText FitText(string text, Rect bar, double min)
        {
            FormattedText ft = null;
            for (double size = bar.Height * 0.8; size >= min; size -= 0.5)
            {
                ft = new FormattedText(text, System.Globalization.CultureInfo.GetCultureInfo("it-IT"), FlowDirection.LeftToRight, TextFace, size, Brushes.Black, 1.0);
                if (ft.Width <= bar.Width - 4) return ft;
            }
            return min <= 5 ? ft : null;
        }

        // "221,4/462,0 GB" -> "221/462 GB": decimals kept only under 10, like the short form.
        static string Shorten(string text) => System.Text.RegularExpressions.Regex.Replace(text, @"(\d{2,}),\d", "$1");

        static byte[] Png(BitmapSource b)
        {
            var enc = new PngBitmapEncoder(); enc.Frames.Add(BitmapFrame.Create(b));
            using var ms = new MemoryStream(); enc.Save(ms); return ms.ToArray();
        }

        // ---------------- test (no registry) ----------------

        static int Test(string outDir)
        {
            Directory.CreateDirectory(outDir);
            var r = new Dictionary<string, object>();
            int fails = 0;
            foreach (var u in Measure())
            {
                var bmp = ShellIcon(u.Letter + ":\\", 256);
                if (bmp == null) { r[u.Letter] = "icona non letta"; fails++; continue; }
                foreach (int p in new[] { 25, 50, 75, 95, u.Pct })
                    File.WriteAllBytes(Path.Combine(outDir, $"{u.Letter}-{p}{(p == u.Pct ? "-reale" : "")}.ico"), BuildIcon(bmp, p, p == u.Pct ? u.Red : p >= 90, u.Text));
                foreach (int s in new[] { 16, 48, 96, 256 })
                    File.WriteAllBytes(Path.Combine(outDir, $"{u.Letter}-reale-{s}.png"), Png(Render(bmp, s, u.Pct, u.Red, u.Text)));
                r[u.Letter] = new { usato_pct = u.Pct, rossa = u.Red, totale_gb = Math.Round(u.Total / 1073741824.0, 1), disponibili_gb = Math.Round(u.Free / 1073741824.0, 1), testo = u.Text, seriale = u.Serial.ToString("X8") };
            }
            foreach (var bad in DrawingRules()) { r["regola: " + bad] = false; fails++; }
            r["fails"] = fails;
            string j = JsonSerializer.Serialize(r, new JsonSerializerOptions { WriteIndented = true });
            File.WriteAllText(Path.Combine(outDir, "prova.json"), j);
            Console.WriteLine(j);
            return fails == 0 ? 0 : 1;
        }

        // NeedsDrawing on made-up figures: a 500 GB drive, last drawn with 200 GB free.
        static IEnumerable<string> DrawingRules()
        {
            const long GB = 1L << 30; var t0 = new DateTime(2026, 1, 1, 0, 0, 0, DateTimeKind.Utc);
            var st = new DriveState { Pct = 60, Text = "200,0/500,0 GB", DrawnFree = 200 * GB, DrawnUtc = t0 };
            Usage U(long free) => new("X", 1, 500 * GB, free, (int)Math.Round(100.0 * (500 * GB - free) / (500 * GB)));
            bool Draw(long free, double minutes) => NeedsDrawing(st, U(free), t0.AddMinutes(minutes));
            if (Draw(200 * GB, 600)) yield return "niente di cambiato non si ridisegna";
            if (Draw(200 * GB - GB / 10, 1)) yield return "0,1 GB non basta";
            if (!Draw(200 * GB - GB / 10, 31)) yield return "0,1 GB dopo mezz'ora si";
            if (!Draw(199 * GB, 1)) yield return "1 GB subito";
            if (!Draw(49 * GB, 1)) yield return "rosso subito";
            if (!NeedsDrawing(new DriveState { Pct = 60, Text = "200,0/500,0 GB" }, U(200 * GB), t0)) yield return "stato di una versione vecchia";
        }

        // ---------------- state ----------------

        static Dictionary<string, DriveState> Load()
        {
            // 2.0.1.3: the previous copy too: this file is the only record of the original icons.
            foreach (var f in new[] { StateFile, StateFile + ".bak" })
                try { if (File.Exists(f) && JsonSerializer.Deserialize<Dictionary<string, DriveState>>(File.ReadAllText(f)) is { } s) return s; }
                catch (Exception ex) { Log.Write("barre dischi: stato illeggibile: " + ex.Message); }
            return new();
        }

        static void Save(Dictionary<string, DriveState> state)
        {
            Directory.CreateDirectory(Dir);
            string tmp = StateFile + ".tmp";
            File.WriteAllText(tmp, JsonSerializer.Serialize(state, new JsonSerializerOptions { WriteIndented = true }));
            if (File.Exists(StateFile)) File.Copy(StateFile, StateFile + ".bak", true);
            File.Move(tmp, StateFile, true);
        }

        static void TryDelete(string f) { try { if (!string.IsNullOrEmpty(f) && File.Exists(f)) File.Delete(f); } catch { } }

        // ---------------- Windows ----------------

        static uint Serial(string root) => GetVolumeInformationW(root, null, 0, out uint s, out _, out _, null, 0) ? s : 0;

        static void Notify(string letter) => SHChangeNotify(0x00002000 /*SHCNE_UPDATEITEM*/, 0x0005 /*SHCNF_PATHW*/, letter + ":\\", IntPtr.Zero);

        // The icon File Explorer shows for the item (SIIGBF_ICONONLY), as a premultiplied 32-bit bitmap.
        static BitmapSource ShellIcon(string path, int size)
        {
            var iid = new Guid("bcc18b79-ba16-442f-80c4-8a59c30c463b");
            if (SHCreateItemFromParsingName(path, IntPtr.Zero, ref iid, out var factory) != 0 || factory == null) return null;
            try
            {
                if (factory.GetImage(new SIZE { cx = size, cy = size }, 0x4 /*ICONONLY*/ | 0x1 /*BIGGERSIZEOK*/, out IntPtr hbmp) != 0) return null;
                try
                {
                    GetObject(hbmp, Marshal.SizeOf<BITMAP>(), out BITMAP bm);
                    int w = bm.bmWidth, h = bm.bmHeight;
                    var bi = new BITMAPINFOHEADER { biSize = 40, biWidth = w, biHeight = -h, biPlanes = 1, biBitCount = 32 };
                    var px = new byte[w * h * 4];
                    IntPtr dc = GetDC(IntPtr.Zero);
                    try { if (GetDIBits(dc, hbmp, 0, (uint)h, px, ref bi, 0) == 0) return null; }
                    finally { ReleaseDC(IntPtr.Zero, dc); }
                    var src = BitmapSource.Create(w, h, 96, 96, PixelFormats.Pbgra32, null, px, w * 4);
                    src.Freeze();
                    return src;
                }
                finally { DeleteObject(hbmp); }
            }
            finally { Marshal.ReleaseComObject(factory); }
        }

        [StructLayout(LayoutKind.Sequential)] struct SIZE { public int cx, cy; }
        [StructLayout(LayoutKind.Sequential)] struct BITMAP { public int bmType, bmWidth, bmHeight, bmWidthBytes; public ushort bmPlanes, bmBitsPixel; public IntPtr bmBits; }
        [StructLayout(LayoutKind.Sequential)] struct BITMAPINFOHEADER { public int biSize, biWidth, biHeight; public ushort biPlanes, biBitCount; public int biCompression, biSizeImage, biXPelsPerMeter, biYPelsPerMeter, biClrUsed, biClrImportant; }

        [ComImport, Guid("bcc18b79-ba16-442f-80c4-8a59c30c463b"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IShellItemImageFactory { [PreserveSig] int GetImage(SIZE size, int flags, out IntPtr phbm); }

        [DllImport("shell32.dll", CharSet = CharSet.Unicode, PreserveSig = true)]
        static extern int SHCreateItemFromParsingName(string path, IntPtr pbc, ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out IShellItemImageFactory item);
        [DllImport("shell32.dll", CharSet = CharSet.Unicode)] static extern void SHChangeNotify(int eventId, uint flags, string item1, IntPtr item2);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern bool GetVolumeInformationW(string root, char[] name, int nameSize, out uint serial, out uint maxLen, out uint flags, char[] fs, int fsSize);
        [DllImport("gdi32.dll")] static extern int GetObject(IntPtr h, int size, out BITMAP bm);
        [DllImport("gdi32.dll")] static extern int GetDIBits(IntPtr hdc, IntPtr hbm, uint start, uint lines, [Out] byte[] bits, ref BITMAPINFOHEADER bi, uint usage);
        [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr h);
        [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
        [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h, IntPtr dc);
    }
}
