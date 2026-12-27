// OGD Modern Retro Theme - "Proprietà del computer": the classic page with the maker's logo.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Windows 11 no longer shows the logo of who built or customised the PC (OEMInformation\Logo is ignored), so OGD has a
// page of its own. It only reads: the support data of the real maker in the registry is never changed.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using Microsoft.Win32;

namespace OGD.Start
{
    internal static class PcInfo
    {
        static string Reg(string key, string name)
        {
            try { using var k = Registry.LocalMachine.OpenSubKey(key); return (k?.GetValue(name)?.ToString() ?? "").Trim(); }
            catch { return ""; }
        }
        const string Bios = @"HARDWARE\DESCRIPTION\System\BIOS", Win = @"SOFTWARE\Microsoft\Windows NT\CurrentVersion";

        public static string Windows()
        {
            // The registry still says "Windows 10" on Windows 11: the build tells them apart.
            string name = Reg(Win, "ProductName");
            if (int.TryParse(Reg(Win, "CurrentBuildNumber"), out int b) && b >= 22000) name = name.Replace("Windows 10", "Windows 11");
            return name;
        }
        public static string Build() => $"{Reg(Win, "DisplayVersion")} (build {Reg(Win, "CurrentBuildNumber")}.{Reg(Win, "UBR")})".Trim();
        public static string Maker() => Reg(Bios, "SystemManufacturer");
        public static string Model() => Reg(Bios, "SystemProductName");
        public static string Cpu() => string.Join(" ", Reg(@"HARDWARE\DESCRIPTION\System\CentralProcessor\0", "ProcessorNameString").Split(' ', StringSplitOptions.RemoveEmptyEntries));
        public static string Arch() => RuntimeInformation.OSArchitecture switch
        {
            Architecture.X64 => L.T("Sistema operativo a 64 bit, processore x64", "64-bit operating system, x64 processor"),
            Architecture.Arm64 => L.T("Sistema operativo a 64 bit, processore ARM", "64-bit operating system, ARM processor"),
            _ => RuntimeInformation.OSArchitecture.ToString(),
        };
        public static string Ram()
        {
            if (GetPhysicallyInstalledSystemMemory(out ulong kb) && kb > 0) return $"{kb / 1048576.0:0.#} GB";
            return $"{GC.GetGCMemoryInfo().TotalAvailableMemoryBytes / 1073741824.0:0.#} GB";
        }
        /// <summary>Names of the graphics cards, each one once (Windows lists an entry per output).</summary>
        public static List<string> Gpus()
        {
            var list = new List<string>();
            var d = new DISPLAY_DEVICE { cb = Marshal.SizeOf<DISPLAY_DEVICE>() };
            for (uint i = 0; EnumDisplayDevices(null, i, ref d, 0); i++)
            {
                string n = (d.DeviceString ?? "").Trim();
                if (n.Length > 0 && !list.Contains(n)) list.Add(n);
                d.cb = Marshal.SizeOf<DISPLAY_DEVICE>();
            }
            return list;
        }
        public static List<string> Drives()
        {
            var list = new List<string>();
            foreach (var d in DriveInfo.GetDrives())
                try { if (d.DriveType == DriveType.Fixed && d.IsReady) list.Add($"{d.Name[..2]}  {Gb(d.AvailableFreeSpace)} {L.T("liberi di", "free of")} {Gb(d.TotalSize)}"); } catch { }
            return list;
        }
        static string Gb(long b) => $"{b / 1073741824.0:0} GB";
        /// <summary>The maker's support page, as the maker wrote it (web addresses only).</summary>
        public static string SupportUrl()
        {
            string u = Reg(@"SOFTWARE\Microsoft\Windows\CurrentVersion\OEMInformation", "SupportURL");
            return Uri.TryCreate(u, UriKind.Absolute, out var x) && (x.Scheme == "https" || x.Scheme == "http") ? x.AbsoluteUri : "";
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct DISPLAY_DEVICE
        {
            public int cb;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string DeviceName;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceString;
            public int StateFlags;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceID;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceKey;
        }
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool EnumDisplayDevices(string dev, uint i, ref DISPLAY_DEVICE d, uint flags);
        [DllImport("kernel32.dll")] static extern bool GetPhysicallyInstalledSystemMemory(out ulong kb);
    }

    internal sealed class ComputerWindow : Window
    {
        readonly Theme th;

        public ComputerWindow() : this(null) { }

        internal ComputerWindow(Theme theme)
        {
            th = theme ?? Theme.Current();
            Title = L.T("Proprietà del computer", "Computer properties");
            Width = 900; Height = 640; MinWidth = 720; MinHeight = 460;
            WindowStartupLocation = WindowStartupLocation.CenterScreen;
            FontFamily = new FontFamily("Segoe UI"); FontSize = 13;
            Background = th.Back; Foreground = th.Text; UseLayoutRounding = true;
            var ico = PackIcons.Get("Pannello\\Sistema.ico", 32); if (ico != null) Icon = ico;
            SourceInitialized += (_, _) => Dwm.Flat(this, th.Dark, th.TwoColumns);
            KeyDown += (_, e) => { if (e.Key == Key.Escape) Close(); };
            Content = Build();
        }

        FrameworkElement Build()
        {
            var root = new Grid();
            root.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(220) });
            root.ColumnDefinitions.Add(new ColumnDefinition());

            var links = new StackPanel { Margin = new Thickness(18, 22, 12, 18) };
            links.Children.Add(new TextBlock { Text = L.T("Impostazioni", "Settings"), FontWeight = FontWeights.SemiBold, Foreground = th.SideText, Margin = new Thickness(0, 0, 0, 10) });
            links.Children.Add(Link(L.T("Gestione dispositivi", "Device Manager"), "devmgmt.msc", th.SideText));
            links.Children.Add(Link(L.T("Connessione remota", "Remote settings"), "SystemPropertiesRemote.exe", th.SideText));
            links.Children.Add(Link(L.T("Protezione sistema", "System protection"), "SystemPropertiesProtection.exe", th.SideText));
            links.Children.Add(Link(L.T("Impostazioni avanzate", "Advanced system settings"), "SystemPropertiesAdvanced.exe", th.SideText));
            links.Children.Add(Link("Windows Update", "ms-settings:windowsupdate", th.SideText));
            links.Children.Add(Link(L.T("Informazioni di Windows", "Windows About page"), "ms-settings:about", th.SideText));
            root.Children.Add(new Border { Background = th.Side, Child = links });

            var page = new StackPanel { Margin = new Thickness(26, 20, 26, 20) };
            page.Children.Add(new TextBlock { Text = L.T("Informazioni di base sul computer", "Basic information about your computer"), FontSize = 20, Foreground = th.Skin == Skin.Win8 ? th.Text : th.Accent, Margin = new Thickness(0, 0, 0, 10) });

            Section(page, L.T("Edizione di Windows", "Windows edition"), null,
                (L.T("Edizione", "Edition"), PcInfo.Windows()), (L.T("Versione", "Version"), PcInfo.Build()));

            var rows = new List<(string, string)>
            {
                (L.T("Produttore", "Manufacturer"), PcInfo.Maker()), (L.T("Modello", "Model"), PcInfo.Model()),
                (L.T("Processore", "Processor"), PcInfo.Cpu()), (L.T("Memoria (RAM)", "Memory (RAM)"), PcInfo.Ram()),
                (L.T("Scheda video", "Graphics"), string.Join("\n", PcInfo.Gpus())), (L.T("Dischi", "Drives"), string.Join("\n", PcInfo.Drives())),
                (L.T("Tipo di sistema", "System type"), PcInfo.Arch()),
            };
            Section(page, L.T("Sistema", "System"), Logo(), rows.ToArray());

            Section(page, L.T("Nome del computer", "Computer name"), null,
                (L.T("Nome", "Name"), Environment.MachineName), (L.T("Utente", "User"), Environment.UserName));

            Section(page, L.T("Personalizzazione e assistenza", "Customisation and support"), null, (L.T("Tema", "Theme"), "OGD Modern Retro Theme - #OGD Productions"));
            string url = PcInfo.SupportUrl();
            if (url.Length > 0) page.Children.Add(Link(L.T("Assistenza del produttore", "Manufacturer support") + (PcInfo.Maker().Length > 0 ? " (" + PcInfo.Maker() + ")" : ""), url, th.Skin == Skin.Win8 ? th.Text : th.Accent));

            var sv = new ScrollViewer { VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Content = page };
            Grid.SetColumn(sv, 1); root.Children.Add(sv);
            return root;
        }

        internal static ImageSource LogoImage()
        {
            try { var b = new BitmapImage(new Uri("pack://application:,,,/OGD-Start;component/ogd-logo.png")); b.Freeze(); return b; }
            catch (Exception ex) { Log.Write("logo non caricato: " + ex.Message); return null; }
        }

        static FrameworkElement Logo()
        {
            var im = new Image { Source = LogoImage(), Width = 150, Height = 150, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(16, 4, 0, 0) };
            RenderOptions.SetBitmapScalingMode(im, BitmapScalingMode.HighQuality);
            return im;
        }

        void Section(Panel page, string title, FrameworkElement side, params (string name, string value)[] rows)
        {
            var head = new DockPanel { Margin = new Thickness(0, 10, 0, 6) };
            head.Children.Add(new TextBlock { Text = title, Foreground = th.SubText });
            head.Children.Add(new Border { Height = 1, Background = th.Border, Margin = new Thickness(10, 2, 0, 0), VerticalAlignment = VerticalAlignment.Center });
            page.Children.Add(head);
            var body = new DockPanel();
            if (side != null) { DockPanel.SetDock(side, Dock.Right); body.Children.Add(side); }
            var g = new Grid { Margin = new Thickness(12, 0, 0, 0), VerticalAlignment = VerticalAlignment.Top };
            g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(130) });
            g.ColumnDefinitions.Add(new ColumnDefinition());
            foreach (var (name, value) in rows)
            {
                if (string.IsNullOrWhiteSpace(value)) continue;   // a home-built PC often has no maker or model
                int r = g.RowDefinitions.Count; g.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
                var a = new TextBlock { Text = name + ":", Foreground = th.Text, Margin = new Thickness(0, 2, 8, 2) };
                var b = new TextBlock { Text = value, Foreground = th.Text, TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 2, 0, 2) };
                Grid.SetRow(a, r); Grid.SetRow(b, r); Grid.SetColumn(b, 1);
                g.Children.Add(a); g.Children.Add(b);
            }
            body.Children.Add(g);
            page.Children.Add(body);
        }

        static FrameworkElement Link(string text, string target, Brush color)
        {
            var link = new System.Windows.Documents.Hyperlink(new System.Windows.Documents.Run(text)) { Foreground = color, TextDecorations = null };
            link.MouseEnter += (_, _) => link.TextDecorations = TextDecorations.Underline;
            link.MouseLeave += (_, _) => link.TextDecorations = null;
            link.Click += (_, _) => { try { Process.Start(new ProcessStartInfo(target) { UseShellExecute = true }); } catch (Exception ex) { Log.Write("non aperto " + target + ": " + ex.Message); } };
            return new TextBlock(link) { Margin = new Thickness(0, 4, 0, 6), TextWrapping = TextWrapping.Wrap };
        }
    }
}
