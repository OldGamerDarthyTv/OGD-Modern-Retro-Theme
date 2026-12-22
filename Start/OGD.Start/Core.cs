// OGD RetroShell - OGD Start: shared pieces (theme, language, icons, logging).
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text.Json;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using Microsoft.Win32;

namespace OGD.Start
{
    internal static class Paths
    {
        public static readonly string Root = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "OGD", "RetroShell");
        public static readonly string StartData = Path.Combine(Root, "Start");
        public static readonly string LauncherPrefs = Path.Combine(Root, "launcher.json");
        public static readonly string IconGuardian = Path.Combine(Root, "Icons", "guardiano.json");
        public static readonly string Categories = Path.Combine(StartData, "categorie.json");
        public static readonly string Log = Path.Combine(StartData, "ogd-start.log");
        public static string ExeDir => AppContext.BaseDirectory;
    }

    internal static class Log
    {
        public static void Write(string msg)
        {
            try
            {
                Directory.CreateDirectory(Paths.StartData);
                File.AppendAllText(Paths.Log, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + "  " + msg + Environment.NewLine);
            }
            catch { }
        }
    }

    internal enum Skin { Win10, Win8, Win7, WinXP }

    /// <summary>The chosen theme, shared with the app and the Windhawk mod: HKCU\Software\OGD\RetroShell\Skin, value "Skin".
    /// The mod listens to this value and changes the taskbar at once.</summary>
    internal static class SkinChoice
    {
        const string Key = @"Software\OGD\RetroShell\Skin";
        public static readonly (Skin skin, string id, string name)[] All =
        {
            (Skin.Win10, "win10", "Windows 10"), (Skin.Win8, "win8", "Windows 8"), (Skin.Win7, "win7", "Windows 7"), (Skin.WinXP, "winxp", "Windows XP"),
        };

        public static Skin Current
        {
            get
            {
                try
                {
                    using var k = Registry.CurrentUser.OpenSubKey(Key);
                    string id = k?.GetValue("Skin") as string;
                    foreach (var x in All) if (string.Equals(x.id, id, StringComparison.OrdinalIgnoreCase)) return x.skin;
                }
                catch { }
                return Skin.Win10;
            }
            set
            {
                try { using var k = Registry.CurrentUser.CreateSubKey(Key); k.SetValue("Skin", All[(int)value].id, RegistryValueKind.String); }
                catch (Exception ex) { Log.Write("tema non salvato: " + ex.Message); }
            }
        }
    }

    /// <summary>Colours of the chosen skin. Windows 10 has light and dark: it follows the app theme chosen in the RetroShell launcher, otherwise Windows' app mode.</summary>
    internal sealed class Theme
    {
        public bool Dark;
        public Skin Skin;
        /// <summary>Two columns (programs on the left, places on the right), as in Windows 7 and XP.</summary>
        public bool TwoColumns => Skin == Skin.Win7 || Skin == Skin.WinXP;
        public double Radius;
        /// <summary>Bottom bar, right column and (XP) top bar; Panel and TileHover stay plain colours, the menus need them.</summary>
        public Brush Foot, FootText, Side, SideText, SideHover, SideHoverFoot;
        /// <summary>Outer edge of the window; plate of the tiles and of the icons in the lists.</summary>
        public Brush Edge, TileBack;
        public Brush Back, Panel, Tile, TileHover, Border, Text, SubText, Accent, AccentText, Input;

        public static Theme Current() => For(SkinChoice.Current);

        public static Theme For(Skin skin)
        {
            var t = Pick(skin);
            t.Edge ??= t.Border; t.TileBack ??= t.Tile; t.SideHoverFoot ??= t.SideHover;
            return t;
        }

        static Theme Pick(Skin skin)
        {
            switch (skin)
            {
                case Skin.Win8: return MakeWin8();
                case Skin.Win7: return MakeWin7();
                case Skin.WinXP: return MakeWinXP();
            }
            var t = MakeWin10();
            t.TileBack = t.Accent;
            t.Foot = t.Side = t.Panel; t.FootText = t.SideText = t.Text; t.SideHover = t.TileHover;
            return t;
        }

        static Theme MakeWin10()
        {
            bool dark = false;
            try
            {
                using var k = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize");
                if (k?.GetValue("AppsUseLightTheme") is int v) dark = v == 0;
            }
            catch { }
            try
            {
                if (File.Exists(Paths.LauncherPrefs))
                {
                    using var doc = JsonDocument.Parse(File.ReadAllText(Paths.LauncherPrefs));
                    if (doc.RootElement.TryGetProperty("AppTheme", out var t)) dark = string.Equals(t.GetString(), "Dark", StringComparison.OrdinalIgnoreCase);
                }
            }
            catch { }
            return dark ? MakeDark() : MakeLight();
        }

        static SolidColorBrush B(byte r, byte g, byte b) { var x = new SolidColorBrush(Color.FromRgb(r, g, b)); x.Freeze(); return x; }

        static Brush G(params (string color, double at)[] stops)
        {
            var g = new LinearGradientBrush { StartPoint = new Point(0, 0), EndPoint = new Point(0, 1) };
            foreach (var (c, at) in stops) g.GradientStops.Add(new GradientStop((Color)ColorConverter.ConvertFromString(c), at));
            g.Freeze();
            return g;
        }

        // Same colours as the taskbar in Windhawk\mods\ogd-stile.wh.cpp.
        static Theme MakeWin8() => new Theme
        {
            Skin = Skin.Win8, Dark = true, Back = B(0x0A, 0x4A, 0x45), Panel = B(0x0F, 0x5C, 0x56), Tile = B(0x2B, 0x86, 0x7D), TileHover = B(0x1C, 0x73, 0x6B),
            Border = B(0x4F, 0xB3, 0xA9), Text = B(0xFF, 0xFF, 0xFF), SubText = B(0xB9, 0xDD, 0xD9), Accent = B(0xE8, 0xFF, 0xFC), AccentText = B(0x0A, 0x4A, 0x45), Input = B(0x0F, 0x5C, 0x56),
            Foot = B(0x08, 0x3B, 0x37), FootText = B(0xFF, 0xFF, 0xFF), Side = B(0x08, 0x3B, 0x37), SideText = B(0xFF, 0xFF, 0xFF), SideHover = B(0x1C, 0x73, 0x6B)
        };

        static Theme MakeWin7() => new Theme
        {
            Skin = Skin.Win7, Dark = false, Radius = 3, Back = B(0xFF, 0xFF, 0xFF), Panel = B(0xF4, 0xF8, 0xFC), Tile = B(0xEA, 0xF2, 0xFA), TileHover = B(0xD5, 0xE8, 0xF8),
            Border = B(0xB9, 0xD6, 0xEE), Text = B(0x1A, 0x1A, 0x1A), SubText = B(0x55, 0x60, 0x6B), Accent = B(0x2C, 0x6E, 0xA6), AccentText = B(0xFF, 0xFF, 0xFF), Input = B(0xFF, 0xFF, 0xFF),
            Foot = G(("#5B89B0", 0), ("#2F5F86", 0.45), ("#1F4666", 0.5), ("#173650", 1)), FootText = B(0xFF, 0xFF, 0xFF),
            Side = G(("#4A7DA6", 0), ("#31618A", 0.35), ("#234A6B", 1)), SideText = B(0xFF, 0xFF, 0xFF), SideHover = B(0x5B, 0x8F, 0xBA), Edge = B(0x12, 0x2F, 0x48)
        };

        static Theme MakeWinXP() => new Theme
        {
            Skin = Skin.WinXP, Dark = false, Radius = 2, Back = B(0xFF, 0xFF, 0xFF), Panel = B(0xFF, 0xFF, 0xFF), Tile = B(0xEE, 0xF4, 0xFD), TileHover = B(0xC4, 0xD9, 0xF9),
            Border = B(0x7F, 0xAA, 0xF7), Text = B(0x1A, 0x1A, 0x1A), SubText = B(0x4A, 0x5A, 0x78), Accent = B(0x1C, 0x55, 0xD6), AccentText = B(0xFF, 0xFF, 0xFF), Input = B(0xFF, 0xFF, 0xFF),
            Foot = G(("#4A86F0", 0), ("#2F66DA", 0.12), ("#2A5FD4", 0.85), ("#1F50C8", 1)), FootText = B(0xFF, 0xFF, 0xFF),
            Side = B(0xCF, 0xE0, 0xF7), SideText = B(0x12, 0x2C, 0x66), SideHover = B(0xA9, 0xC6, 0xF1), SideHoverFoot = B(0x4A, 0x86, 0xF0), Edge = B(0x1F, 0x50, 0xC8)
        };

        static Theme MakeLight() => new Theme
        {
            Dark = false, Back = B(0xEF, 0xEF, 0xEF), Panel = B(0xF7, 0xF7, 0xF7), Tile = B(0xE6, 0xE6, 0xE6), TileHover = B(0xD9, 0xE8, 0xF7),
            Border = B(0xC4, 0xC4, 0xC4), Text = B(0x1A, 0x1A, 0x1A), SubText = B(0x55, 0x55, 0x55), Accent = B(0x00, 0x78, 0xD7), AccentText = B(0xFF, 0xFF, 0xFF), Input = B(0xFF, 0xFF, 0xFF)
        };

        static Theme MakeDark() => new Theme
        {
            Dark = true, Back = B(0x20, 0x20, 0x20), Panel = B(0x27, 0x27, 0x27), Tile = B(0x2E, 0x2E, 0x2E), TileHover = B(0x1F, 0x3A, 0x55),
            Border = B(0x44, 0x44, 0x44), Text = B(0xF2, 0xF2, 0xF2), SubText = B(0xB4, 0xB4, 0xB4), Accent = B(0x00, 0x78, 0xD7), AccentText = B(0xFF, 0xFF, 0xFF), Input = B(0x2B, 0x2B, 0x2B)
        };
    }

    /// <summary>Italian / English, like the RetroShell launcher.</summary>
    internal static class L
    {
        public static bool En;
        public static void Load()
        {
            try
            {
                if (File.Exists(Paths.LauncherPrefs))
                {
                    using var doc = JsonDocument.Parse(File.ReadAllText(Paths.LauncherPrefs));
                    if (doc.RootElement.TryGetProperty("Language", out var l)) En = string.Equals(l.GetString(), "en", StringComparison.OrdinalIgnoreCase);
                }
            }
            catch { }
        }
        public static string T(string it, string en) => En ? en : it;
    }

    /// <summary>The user's icon pack (Patch\Assets\Win10Modern / Win10Light, copied next to the program in "icons"; the theme sets are read from the icon guardian's copy).</summary>
    internal static class PackIcons
    {
        static readonly Dictionary<string, ImageSource> Cache = new(StringComparer.OrdinalIgnoreCase);
        static string style;

        static string Style()
        {
            if (style != null) return style;
            style = "Modern";
            try
            {
                if (File.Exists(Paths.IconGuardian))
                {
                    using var doc = JsonDocument.Parse(File.ReadAllText(Paths.IconGuardian));
                    if (doc.RootElement.TryGetProperty("Style", out var s) && s.GetString() is "Light" or "Prisma" or "Metro" or "Aurora" or "Orizzonte") style = s.GetString();
                }
            }
            catch { }
            return style;
        }

        /// <summary>Icon by relative name, e.g. "Pannello\Sistema.ico". Light style first when chosen, then modern; null if missing.</summary>
        public static ImageSource Get(string rel, int size = 32)
        {
            if (string.IsNullOrEmpty(rel)) return null;
            string key = rel + "|" + size;
            if (Cache.TryGetValue(key, out var hit)) return hit;
            ImageSource img = null;
            var candidates = new List<string>();
            if (Style() == "Light") candidates.Add(Path.Combine(Paths.ExeDir, "icons", "Light", rel));
            else if (Style() != "Modern") candidates.Add(Path.Combine(Paths.Root, "Icons", "Guardiano", "Assets", "OGD-Icone-Temi", Style(), rel));
            candidates.Add(Path.Combine(Paths.ExeDir, "icons", "Modern", rel));
            // Development layout: the program next to the repository's Patch\Assets.
            candidates.Add(Path.Combine(Paths.ExeDir, "..", "Assets", "Win10Modern", rel));
            foreach (var c in candidates)
            {
                if (!File.Exists(c)) continue;
                img = LoadIco(c, size);
                if (img != null) break;
            }
            Cache[key] = img;
            return img;
        }

        public static ImageSource LoadIco(string file, int size)
        {
            try
            {
                var dec = BitmapDecoder.Create(new Uri(Path.GetFullPath(file)), BitmapCreateOptions.None, BitmapCacheOption.OnLoad);
                BitmapFrame best = null;
                foreach (var f in dec.Frames)
                {
                    if (best == null) { best = f; continue; }
                    bool fBig = f.PixelWidth >= size * 2, bBig = best.PixelWidth >= size * 2;
                    // smallest frame that is at least twice the size (sharp on high DPI), otherwise the biggest
                    if (fBig && (!bBig || f.PixelWidth < best.PixelWidth)) best = f;
                    else if (!fBig && !bBig && f.PixelWidth > best.PixelWidth) best = f;
                }
                if (best != null && best.CanFreeze) best.Freeze();
                return best;
            }
            catch (Exception ex) { Log.Write("icona non caricata " + file + ": " + ex.Message); return null; }
        }
    }

    /// <summary>Icons of programs and Store apps through the shell (IShellItemImageFactory), with alpha.</summary>
    internal static class ShellIcons
    {
        [ComImport, Guid("bcc18b79-ba16-442f-80c4-8a59c30c463b"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IShellItemImageFactory { [PreserveSig] int GetImage(SIZE size, int flags, out IntPtr phbm); }

        [StructLayout(LayoutKind.Sequential)] struct SIZE { public int cx, cy; }
        [StructLayout(LayoutKind.Sequential)] struct BITMAP { public int bmType, bmWidth, bmHeight, bmWidthBytes; public ushort bmPlanes, bmBitsPixel; public IntPtr bmBits; }

        [DllImport("shell32.dll", CharSet = CharSet.Unicode, PreserveSig = false)]
        static extern void SHCreateItemFromParsingName(string path, IntPtr pbc, [MarshalAs(UnmanagedType.LPStruct)] Guid riid, [MarshalAs(UnmanagedType.Interface)] out IShellItemImageFactory item);
        [DllImport("gdi32.dll")] static extern int GetObject(IntPtr h, int size, ref BITMAP bm);
        [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr h);

        const int SIIGBF_ICONONLY = 0x4, SIIGBF_BIGGERSIZEOK = 0x1;

        public static ImageSource Get(string parsingName, int px)
        {
            IntPtr hbm = IntPtr.Zero;
            try
            {
                SHCreateItemFromParsingName(parsingName, IntPtr.Zero, typeof(IShellItemImageFactory).GUID, out var f);
                if (f.GetImage(new SIZE { cx = px, cy = px }, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, out hbm) != 0 || hbm == IntPtr.Zero) return null;
                var bm = new BITMAP();
                GetObject(hbm, Marshal.SizeOf<BITMAP>(), ref bm);
                if (bm.bmBits == IntPtr.Zero || bm.bmBitsPixel != 32) return null;
                int h = Math.Abs(bm.bmHeight), stride = bm.bmWidthBytes;
                var buf = new byte[stride * h];
                Marshal.Copy(bm.bmBits, buf, 0, buf.Length);
                if (bm.bmHeight > 0)
                {
                    // bottom-up DIB: flip rows
                    var flipped = new byte[buf.Length];
                    for (int y = 0; y < h; y++) Buffer.BlockCopy(buf, y * stride, flipped, (h - 1 - y) * stride, stride);
                    buf = flipped;
                }
                // Some programs give colours already multiplied by the transparency, others do not: read the wrong way the edges are jagged.
                bool straight = false;
                for (int i = 0; i + 3 < buf.Length && !straight; i += 4) { byte al = buf[i + 3]; straight = buf[i] > al || buf[i + 1] > al || buf[i + 2] > al; }
                var src = BitmapSource.Create(bm.bmWidth, h, 96, 96, straight ? PixelFormats.Bgra32 : PixelFormats.Pbgra32, null, buf, stride);
                src.Freeze();
                return src;
            }
            catch { return null; }
            finally { if (hbm != IntPtr.Zero) DeleteObject(hbm); }
        }
    }

    internal static class Dwm
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int value, int size);
        /// <summary>Square corners, no Mica, dark title bar when needed - the RetroShell look.</summary>
        public static void Flat(Window w, bool dark, bool round = false)
        {
            try
            {
                var h = new System.Windows.Interop.WindowInteropHelper(w).Handle;
                int d = dark ? 1 : 0; DwmSetWindowAttribute(h, 20, ref d, 4);      // immersive dark mode
                int c = round ? 2 : 1; DwmSetWindowAttribute(h, 33, ref c, 4);      // DWMWCP_ROUND (Windows 7 and XP) or DONOTROUND
                int b = 1; DwmSetWindowAttribute(h, 38, ref b, 4);                  // DWMSBT_NONE (no Mica)
            }
            catch { }
        }
    }
}
