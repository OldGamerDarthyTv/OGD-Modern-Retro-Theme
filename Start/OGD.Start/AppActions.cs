// OGD Modern Retro Theme - OGD Start: what the Windows Start menu offers for a program (uninstall, app settings, recent files)
// and the classic Control Panel tasks for the search (2.0.1.11).
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows;
using Microsoft.Win32;

namespace OGD.Start
{
    internal static class AppActions
    {
        static void Start(string file, string args = "") => Process.Start(new ProcessStartInfo(file, args) { UseShellExecute = true });
        static string Family(AppEntry a) => a.Id[..a.Id.IndexOf('!')];

        /// <summary>The page of this Store app in the Windows settings (permissions, reset, startup).</summary>
        public static void Settings(AppEntry a)
        {
            try { Start("ms-settings:appsfeatures-app?" + Family(a)); } catch (Exception ex) { Log.Write("impostazioni app non aperte: " + ex.Message); }
        }

        internal sealed record Uninstaller(string Name, string Command);

        /// <summary>The uninstall entry of a program. Only a sure match: the same folder (or one below), or the same name.</summary>
        internal static Uninstaller FindUninstaller(string appName, string target)
        {
            string app = Finder.Norm(appName), dir = "";
            try { if (Path.IsPathFullyQualified(target)) dir = Path.GetDirectoryName(target) ?? ""; } catch { }
            var hits = new List<(int score, Uninstaller u)>();
            foreach (var (hive, view) in new[] { (RegistryHive.LocalMachine, RegistryView.Registry64), (RegistryHive.LocalMachine, RegistryView.Registry32), (RegistryHive.CurrentUser, RegistryView.Default) })
            {
                try
                {
                    using var root = RegistryKey.OpenBaseKey(hive, view);
                    using var list = root.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall");
                    if (list == null) continue;
                    foreach (var n in list.GetSubKeyNames())
                    {
                        using var k = list.OpenSubKey(n);
                        string name = k?.GetValue("DisplayName") as string, cmd = k?.GetValue("UninstallString") as string;
                        if (string.IsNullOrWhiteSpace(name) || string.IsNullOrWhiteSpace(cmd) || k.GetValue("SystemComponent") is 1 || k.GetValue("ParentKeyName") != null) continue;
                        string where = Clean(k.GetValue("InstallLocation") as string), icon = Clean((k.GetValue("DisplayIcon") as string ?? "").Split(',')[0]);
                        string nn = Finder.Norm(name);
                        int s = 0;
                        if (app.Length >= 3 && nn == app) s = 100;
                        else if (app.Length >= 4 && nn.StartsWith(app + " ") && nn[(app.Length + 1)..].All(c => char.IsDigit(c) || c is ' ' or 'v' or 'x' or 'b' or 'i' or 't')) s = 90;   // "WinMerge 2.16.44 x64"
                        // The game "F:\Steam\steamapps\common\X" is not Steam: at most one folder below.
                        else if (dir.Length > 3 && where.Length > 3 && (Same(dir, where) || Same(Path.GetDirectoryName(dir) ?? "", where))) s = 80;
                        else if (dir.Length > 3 && icon.Length > 3 && Same(icon, target)) s = 70;
                        if (s > 0) hits.Add((s, new Uninstaller(name.Trim(), cmd.Trim())));
                    }
                }
                catch (Exception ex) { Log.Write("elenco programmi non letto: " + ex.Message); }
            }
            if (hits.Count == 0) return null;
            int best = hits.Max(h => h.score);
            var top = hits.Where(h => h.score == best).Select(h => h.u).DistinctBy(u => u.Command, StringComparer.OrdinalIgnoreCase).ToList();
            return top.Count == 1 ? top[0] : null;   // two candidates: the user chooses in the Windows page
        }
        static string Clean(string p) => (p ?? "").Trim().Trim('"').TrimEnd('\\');
        static bool Same(string a, string b) => string.Equals(Clean(a), Clean(b), StringComparison.OrdinalIgnoreCase);

        /// <summary>"C:\Program Files\X\unins.exe" /arg, with or without quotes.</summary>
        internal static (string file, string args) Split(string cmd)
        {
            if (cmd.StartsWith('"')) { int q = cmd.IndexOf('"', 1); return q > 0 ? (cmd[1..q], cmd[(q + 1)..].Trim()) : (cmd.Trim('"'), ""); }
            int e = cmd.IndexOf(".exe", StringComparison.OrdinalIgnoreCase);
            var (f, a) = e > 0 ? (cmd[..(e + 4)], cmd[(e + 4)..].Trim()) : (cmd, "");
            // Many MSI entries say /I (repair or change): asked to uninstall, it must be /X.
            if (Path.GetFileNameWithoutExtension(f).Equals("msiexec", StringComparison.OrdinalIgnoreCase)) a = System.Text.RegularExpressions.Regex.Replace(a, @"^/I\s*\{", "/X{", System.Text.RegularExpressions.RegexOptions.IgnoreCase);
            return (f, a);
        }

        public static void Uninstall(AppEntry a)
        {
            try
            {
                if (a.IsStoreApp)
                {
                    if (!Ask(a.Name)) return;
                    string fam = Family(a);
                    if (!fam.All(c => char.IsAsciiLetterOrDigit(c) || c is '.' or '_' or '-')) return;
                    new Thread(() =>
                    {
                        try
                        {
                            string ps = Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe");
                            using var p = Process.Start(new ProcessStartInfo(ps, "-NoProfile -NonInteractive -Command \"$ErrorActionPreference='Stop'; $p = Get-AppxPackage | Where-Object PackageFamilyName -eq '" + fam + "'; if (-not $p) { exit 2 }; $p | Remove-AppxPackage\"") { UseShellExecute = false, CreateNoWindow = true });
                            p.WaitForExit();
                            Log.Write("disinstallazione " + fam + ": uscita " + p.ExitCode);
                            if (p.ExitCode != 0) Settings(a);   // Windows does not let it go: its page says why
                            else AppCatalog.Refresh(() => AppCatalog.Changed?.Invoke());
                        }
                        catch (Exception ex) { Log.Write("disinstallazione non riuscita: " + ex.Message); }
                    }) { IsBackground = true }.Start();
                    return;
                }
                var u = FindUninstaller(a.Name, a.Target);
                if (u == null) { Start("ms-settings:appsfeatures"); return; }
                if (!Ask(u.Name)) return;
                var (file, args) = Split(Environment.ExpandEnvironmentVariables(u.Command));
                Start(file, args);
            }
            catch (Exception ex) { Log.Write("disinstallazione non riuscita " + a.Name + ": " + ex.Message); }
        }

        static bool Ask(string name) => MessageBox.Show(L.T("Disinstallare \"", "Uninstall \"") + name + "\"?", "OGD Start", MessageBoxButton.YesNo, MessageBoxImage.Question, MessageBoxResult.No) == MessageBoxResult.Yes;

        // ---------------- recent files of a program: the same list as the taskbar (documented: IApplicationDocumentLists) ----------------
        [ComImport, Guid("3c594f9f-9f30-47a1-979a-c9e83d3d0a06"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IApplicationDocumentLists
        {
            void SetAppID([MarshalAs(UnmanagedType.LPWStr)] string id);
            void GetList(int type, uint max, ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out IObjectArray list);
        }
        [ComImport, Guid("92CA9DCD-5622-4bba-A805-5E9F541BD8C9"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IObjectArray { void GetCount(out uint n); void GetAt(uint i, ref Guid riid, [MarshalAs(UnmanagedType.IUnknown)] out object item); }
        [ComImport, Guid("43826d1e-e718-42ee-bc55-a1e261c37bfe"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IShellItem
        {
            void BindToHandler(IntPtr pbc, ref Guid bhid, ref Guid riid, out IntPtr ppv);
            void GetParent(out IShellItem parent);
            void GetDisplayName(uint form, [MarshalAs(UnmanagedType.LPWStr)] out string name);
        }

        public static List<string> Recent(AppEntry a, int max = 6)
        {
            var r = new List<string>();
            if (a.IsFile) return r;
            object o = null;
            try
            {
                o = Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid("86bec222-30f2-47e0-9f25-60d11cd75c28")));
                var lists = (IApplicationDocumentLists)o;
                lists.SetAppID(a.Id);
                Guid arr = typeof(IObjectArray).GUID, item = typeof(IShellItem).GUID;
                lists.GetList(0, (uint)max * 2, ref arr, out var found);
                found.GetCount(out uint n);
                for (uint i = 0; i < n && r.Count < max; i++)
                    try { found.GetAt(i, ref item, out var x); ((IShellItem)x).GetDisplayName(0x80058000, out var path); if (File.Exists(path) || Directory.Exists(path)) r.Add(path); } catch { }   // links and files that are gone
            }
            catch { }   // the program keeps no list
            finally { if (o != null) Marshal.ReleaseComObject(o); }
            return r;
        }
    }

    /// <summary>The Control Panel tasks of Windows, with the search words Windows gives them ("firewall", "font", "schermo"...).</summary>
    internal static class ClassicTasks
    {
        const string Folder = "shell:::{ED7BA470-8E54-465E-825C-99712043E01C}";
        public static volatile List<SettingsEntry> List = new();

        /// <summary>On an STA thread (with the programs).</summary>
        public static void Load()
        {
            try
            {
                dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("Shell.Application"));
                dynamic folder = shell.NameSpace(Folder);
                if (folder == null) return;
                var list = new List<SettingsEntry>();
                foreach (dynamic i in folder.Items())
                {
                    string name = (string)i.Name, path = (string)i.Path, words = "";
                    try { object k = i.ExtendedProperty("System.Keywords"); words = k is object[] many ? string.Join(' ', many) : k is string[] ss ? string.Join(' ', ss) : k as string ?? ""; } catch { }
                    if (!string.IsNullOrWhiteSpace(name)) list.Add(new SettingsEntry { Page = L.T("Pannello di controllo", "Control Panel"), Title = name.Trim(), Target = SettingsEntry.Task + path, Words = words, Icon = "Comandi\\Pannello-di-controllo.ico", Glyph = "\uE713" });
                }
                List = list;
                Log.Write("impostazioni classiche: " + list.Count);
            }
            catch (Exception ex) { Log.Write("impostazioni classiche non lette: " + ex.Message); }
        }

        public static void Open(string path)
        {
            var th = new Thread(() =>
            {
                try
                {
                    dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("Shell.Application"));
                    foreach (dynamic i in shell.NameSpace(Folder).Items())
                        if ((string)i.Path == path) { i.InvokeVerb(); Thread.Sleep(3000); return; }   // the thread must live while the window opens
                }
                catch (Exception ex) { Log.Write("impostazione classica non aperta: " + ex.Message); }
            }) { IsBackground = true };
            th.SetApartmentState(ApartmentState.STA); th.Start();
        }
    }
}
