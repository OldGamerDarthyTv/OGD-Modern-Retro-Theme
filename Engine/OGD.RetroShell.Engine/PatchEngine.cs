// OGD RetroShell - Engine: the patch (what the old PowerShell launcher did), driven from C#.
// The tested PowerShell modules still do the work, hidden; this class runs them in the same order as before,
// streams every line of their output (verbose) and tells the interface what happened.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.Win32;

namespace OGD.RetroShell.Engine
{
    internal sealed class ModuleResult { public int Code; public string Out = "", Err = ""; }

    internal static class PatchEngine
    {
        public static readonly string[] Required =
        {
            "FlatLook.ps1", "Install-FlatTheme.ps1", "Win10Icons.ps1", "Remove-RecallWidgets.ps1", "UxTheme-Compat.ps1", "Explorer-Restart.ps1",
            "ClassicMenu.ps1", "OgdStart.ps1", "OgdStart-Comune.ps1", "DriveBars.ps1", "WindhawkTheme.ps1", "Performance-Patch.ps1", "ExplorerPatcherProfile.ps1", "Win10Style.ps1", "Shell-Patch.ps1",
            "New-RestorePoint.ps1", "Measure-Responsiveness.ps1", "Compare-Measurements.ps1", "Set-PowerShellPolicy.ps1", "Remove-All.ps1",
        };
        static readonly string[] Only51 = { "New-RestorePoint.ps1", "Remove-RecallWidgets.ps1" };   // Appx / restore cmdlets: 5.1 only

        // ------------------------------------------------------------------ where things are
        static string modulesDir;
        /// <summary>The folder with the PowerShell modules: installed = the app folder, development = Patch\.</summary>
        public static string ModulesDir
        {
            get
            {
                if (modulesDir != null) return modulesDir;
                var env = Environment.GetEnvironmentVariable("OGD_RETROSHELL_MODULES");
                if (!string.IsNullOrEmpty(env) && File.Exists(Path.Combine(env, "Win10Icons.ps1"))) return modulesDir = env;
                var d = new DirectoryInfo(AppContext.BaseDirectory);
                for (int i = 0; d != null && i < 7; i++, d = d.Parent)
                {
                    if (File.Exists(Path.Combine(d.FullName, "Win10Icons.ps1"))) return modulesDir = d.FullName;
                    var p = Path.Combine(d.FullName, "Patch");
                    if (File.Exists(Path.Combine(p, "Win10Icons.ps1"))) return modulesDir = p;
                }
                return modulesDir = "";
            }
        }
        public static string Reports
        {
            get
            {
                var r = Environment.GetEnvironmentVariable("OGD_RETROSHELL_REPORTS");
                if (string.IsNullOrEmpty(r)) r = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "OGD-RetroShell-reports");
                Directory.CreateDirectory(r);
                return r;
            }
        }
        /// <summary>The space bars are on: a choice of the one OGD-Start.exe, or the separate copy of the versions up to 2.0.1.10.</summary>
        static bool DriveBarsOn()
        {
            if (Directory.Exists(Path.Combine(OgdData, "DriveBars", "bin"))) return true;
            try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\OGD\RetroShell\Start"); return k?.GetValue("DriveBars") is int v && v == 1; }
            catch { return false; }
        }
        static string OgdData => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "OGD", "RetroShell");
        static string WindhawkBackup => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), "OGD", "RetroShell", "Windhawk", "backup.json");
        static string Ps51 => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "System32", "WindowsPowerShell", "v1.0", "powershell.exe");
        static string pwsh;
        static string Pwsh
        {
            get
            {
                if (pwsh != null) return pwsh;
                if (Environment.GetEnvironmentVariable("OGD_RETROSHELL_PS") == "5") return pwsh = "";
                var c = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "PowerShell", "7", "pwsh.exe");
                if (File.Exists(c)) return pwsh = c;
                // 2.0.1.3: PATH also has folders of the user: as administrator only the copy in Program Files is trusted.
                if (!Program.IsAdmin()) foreach (var dir in (Environment.GetEnvironmentVariable("PATH") ?? "").Split(';'))
                    try { var f = Path.Combine(dir.Trim(), "pwsh.exe"); if (dir.Length > 0 && File.Exists(f)) return pwsh = f; } catch { }
                return pwsh = "";
            }
        }
        public static IEnumerable<string> Missing() => Required.Where(m => ModulesDir.Length == 0 || !File.Exists(Path.Combine(ModulesDir, m)));

        // ------------------------------------------------------------------ events
        static string verboseFile;
        static readonly object vlock = new();
        public static void V(string line)
        {
            string l = DateTime.Now.ToString("HH:mm:ss.fff") + "  " + line;
            lock (vlock)
            {
                try
                {
                    verboseFile ??= Path.Combine(Reports, "verbose-" + DateTime.Now.ToString("yyyyMMdd-HHmmss") + ".log");
                    File.AppendAllText(verboseFile, l + Environment.NewLine, new UTF8Encoding(false));
                }
                catch { }
            }
            Program.Emit("v", new JsonObject { ["line"] = l });
        }
        /// <summary>Activity line: a text key the interface translates (same keys as the old launcher), plus arguments.</summary>
        static void Log(string key, params object[] args)
        {
            var a = new JsonArray(args.Select(x => (JsonNode)JsonValue.Create(x?.ToString() ?? "")).ToArray());
            Program.Emit("log", new JsonObject { ["k"] = key, ["a"] = a });
            V("== " + key + (args.Length > 0 ? " " + string.Join(" | ", args) : ""));
        }
        static void LogText(string text) { Program.Emit("log", new JsonObject { ["text"] = text }); V("== " + text); }

        // ------------------------------------------------------------------ run a module (hidden, streamed)
        public static ModuleResult Run(string script, params string[] args)
        {
            string file = Path.Combine(ModulesDir, script);
            string exe = Only51.Contains(script) || Pwsh.Length == 0 ? Ps51 : Pwsh;
            var psi = new ProcessStartInfo(exe)
            {
                UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true,
                StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8, WorkingDirectory = ModulesDir,
            };
            foreach (var a in new[] { "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", file }.Concat(args)) psi.ArgumentList.Add(a);
            // Started from PowerShell 7 / other hosts, an inherited PSModulePath hides Windows PowerShell's own modules.
            psi.Environment.Remove("PSModulePath");
            V("> " + script + " " + string.Join(" ", args.Select(x => x.Contains(' ') ? "\"" + x + "\"" : x)) + "   [" + (exe == Ps51 ? "PowerShell 5.1" : "PowerShell 7") + "]");
            var r = new ModuleResult();
            if (!File.Exists(file)) { r.Code = 99; r.Err = "modulo mancante: " + script; V("ERR " + r.Err); Fail(script); return r; }
            // 2.0.1.3: the report of the previous run goes away first, or a module that fails would leave the old one to be read as new.
            int rp = Array.IndexOf(args, "-ReportPath");
            if (rp >= 0 && rp + 1 < args.Length) try { File.Delete(args[rp + 1]); } catch (Exception ex) { V("rapporto precedente non cancellato: " + ex.Message); }
            var outB = new StringBuilder(); var errB = new StringBuilder();
            bool inJson = false;
            using var p = new Process { StartInfo = psi };
            // Modules print verbose lines, then their JSON report (a line that is just "{" or "["): only the verbose is shown.
            p.OutputDataReceived += (_, e) =>
            {
                if (e.Data == null) return;
                lock (outB) outB.AppendLine(e.Data);
                if (System.Text.RegularExpressions.Regex.IsMatch(e.Data, @"^[\{\[]\s*$")) inJson = true;
                if (!inJson && e.Data.Trim().Length > 0) V(e.Data);
            };
            p.ErrorDataReceived += (_, e) => { if (e.Data == null) return; lock (errB) errB.AppendLine(e.Data); if (e.Data.Trim().Length > 0) V("ERR " + e.Data); };
            try { p.Start(); }
            catch (Exception ex)
            {
                // 2.0.1.3: PowerShell 7 is there but does not start (e.g. set to "run as administrator"): the one of Windows does.
                if (exe != Ps51)
                {
                    V("PowerShell 7 non parte (" + ex.Message + "): uso PowerShell 5.1");
                    pwsh = "";
                    try { psi.FileName = Ps51; p.Start(); ex = null; } catch (Exception ex2) { ex = ex2; }
                }
                if (ex != null) { r.Code = 98; r.Err = ex.Message; V("ERR " + ex.Message); Fail(script); return r; }
            }
            var sw = Stopwatch.StartNew();
            p.BeginOutputReadLine(); p.BeginErrorReadLine();
            p.WaitForExit();
            int act = Array.IndexOf(args, "-Action");
            lock (times) times.Add((Path.GetFileNameWithoutExtension(script) + (act >= 0 && act + 1 < args.Length ? " " + args[act + 1] : ""), sw.Elapsed.TotalSeconds));
            r.Code = p.ExitCode; r.Out = outB.ToString(); r.Err = errB.ToString();
            V($"< {script} exit {r.Code} ({Sec(sw.Elapsed.TotalSeconds)})");
            if (r.Code != 0 && !(script == "Performance-Patch.ps1" && r.Code == 2))
            {
                var first = string.Join(" / ", r.Err.Split('\n').Select(x => x.Trim()).Where(x => x.Length > 0).Take(3));
                LogText($"{script}: exit {r.Code} {Debloater.Clean(first)}".Trim());
                Fail(script);
            }
            return r;
        }
        // 2.0.1.11: how long each step took and which PC this is: a report from a slow PC did not say either.
        static readonly List<(string Name, double Seconds)> times = new();
        static string Sec(double s) => s.ToString("0.0", System.Globalization.CultureInfo.InvariantCulture) + " s";
        static void WriteTimes(string what)
        {
            try
            {
                var pc = PcInfo.Read();
                var steps = new JsonArray();
                lock (times)
                {
                    foreach (var (n, s) in times.OrderByDescending(x => x.Seconds)) steps.Add(new JsonObject { ["step"] = n, ["seconds"] = Math.Round(s, 1) });
                    V("== PC: " + string.Join(" | ", pc.Select(x => x.Key + ": " + x.Value)));
                    V("== Tempi: " + string.Join(", ", times.OrderByDescending(x => x.Seconds).Take(8).Select(x => x.Name + " " + Sec(x.Seconds))));
                }
                File.WriteAllText(RP("tempi-" + what + ".json"), new JsonObject { ["Pc"] = pc, ["Steps"] = steps }.ToJsonString(new JsonSerializerOptions { WriteIndented = true, Encoder = System.Text.Encodings.Web.JavaScriptEncoder.UnsafeRelaxedJsonEscaping }), new UTF8Encoding(false));
            }
            catch (Exception ex) { V("tempi non scritti: " + ex.Message); }
        }
        // 2.0.1.11: "PC legacy". One value, read by the icon guardian, the drive bars and WindhawkTheme.ps1.
        const string RootKey = @"Software\OGD\RetroShell";
        static bool SlowPc()
        {
            try { using var k = Registry.CurrentUser.OpenSubKey(RootKey); return k?.GetValue("SlowPC") is int v && v == 1; } catch { return false; }
        }
        static void SetSlowPc(bool on)
        {
            if (on == SlowPc()) return;
            try
            {
                using var k = Registry.CurrentUser.CreateSubKey(RootKey);
                if (on) k.SetValue("SlowPC", 1, RegistryValueKind.DWord); else k.DeleteValue("SlowPC", false);
                Log(on ? "SlowOn" : "SlowOff");
            }
            catch (Exception ex) { Fail("PC legacy"); V("ERR PC legacy: " + ex.Message); }
        }
        // 2.0.1.3: the modules that failed in this run: "Applica" and "Rimuovi tutto" say so at the end instead of "fatto".
        static readonly List<string> failed = new();
        static void Fail(string script) { lock (failed) if (!failed.Contains(script)) failed.Add(script); }
        static string Failed() { lock (failed) return string.Join(", ", failed); }
        static string RP(string name) => Path.Combine(Reports, name);
        static JsonNode Report(string name)
        {
            try { var f = RP(name); if (File.Exists(f)) return JsonNode.Parse(File.ReadAllText(f).TrimStart('﻿')); } catch { }
            return null;
        }
        static bool B(JsonNode n) => n is JsonValue v && v.TryGetValue<bool>(out var b) && b;
        static string S(JsonNode n) => n?.ToString() ?? "";

        // ------------------------------------------------------------------ state
        public static int State()
        {
            var sw = Stopwatch.StartNew();
            var data = new JsonObject { ["admin"] = Program.IsAdmin(), ["modules"] = ModulesDir, ["reports"] = Reports };
            var miss = Missing().ToList();
            data["missing"] = new JsonArray(miss.Select(m => (JsonNode)JsonValue.Create(m)).ToArray());
            if (miss.Count > 0) { Emit(data); return 2; }

            bool iconsOn = File.Exists(Path.Combine(OgdData, "Icons", "original-state.json"));
            // Read-only checks in parallel: much faster than one after the other.
            var checks = new (string script, string[] args)[]
            {
                ("FlatLook.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-flat.json") }),
                ("ClassicMenu.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-menu.json") }),
                ("OgdStart.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-start.json") }),
                ("DriveBars.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-drivebars.json") }),
                ("WindhawkTheme.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-windhawk.json") }),
                ("Performance-Patch.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-performance.json") }),
                ("Shell-Patch.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-shell.json") }),
                ("Win10Style.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-style.json") }),
                ("Remove-RecallWidgets.ps1", new[] { "-Action", "Inspect", "-ReportPath", RP("check-recallwidgets.json") }),
                ("UxTheme-Compat.ps1", new[] { "-ReportPath", RP("check-uxtheme.json") }),
            };
            Parallel.ForEach(checks, new ParallelOptions { MaxDegreeOfParallelism = 4 }, c => Run(c.script, c.args));
            var unread = checks.Where(c => Report(Path.GetFileName(c.args[^1])) == null).Select(c => c.script).ToList();
            data["unread"] = new JsonArray(unread.Select(x => (JsonNode)JsonValue.Create(x)).ToArray());
            if (unread.Count > 0) Log("CheckUnread", string.Join(", ", unread));

            var fl = Report("check-flat.json");
            data["flat"] = new JsonObject { ["active"] = B(fl?["FlatActive"]), ["mode"] = S(fl?["ModeNow"]) };
            var m = Report("check-menu.json");
            bool menuByMod = B(Report("check-windhawk.json")?["ClassicMenu"]);
            data["menu"] = new JsonObject
            {
                ["active"] = menuByMod || B(m?["ClassicMenuActive"]), ["byMod"] = menuByMod, ["byRegistry"] = B(m?["RegistryActive"]),
                ["byEP"] = B(m?["ProvidedByExplorerPatcher"]), ["backup"] = B(m?["BackupPresent"]),
            };
            var st = Report("check-start.json");
            data["start"] = new JsonObject { ["installed"] = B(st?["Installed"]), ["running"] = B(st?["Running"]), ["windows"] = B(st?["WindowsChosen"]), ["runtime"] = S(st?["RuntimeVersion"]), ["built"] = B(st?["PackageBuilt"]) };
            var db = Report("check-drivebars.json");
            data["drivebars"] = new JsonObject { ["installed"] = B(db?["Installed"]), ["running"] = B(db?["Running"]), ["drives"] = new JsonArray(((db?["Drives"] as JsonArray)?.Select(x => (JsonNode)S(x)) ?? Enumerable.Empty<JsonNode>()).ToArray()) };
            var wh = Report("check-windhawk.json");
            data["skin"] = CurrentSkin();
            data["slow"] = SlowPc();
            data["windhawk"] = new JsonObject
            {
                ["installed"] = B(wh?["WindhawkInstalled"]), ["applied"] = B(wh?["Applied"]), ["canInstall"] = B(wh?["CanInstallWindhawk"]),
                ["space"] = wh?["SpaceInWindows"] == null || B(wh["SpaceInWindows"]),
                ["missing"] = new JsonArray(((wh?["Missing"] as JsonArray)?.Select(x => (JsonNode)S(x)) ?? Enumerable.Empty<JsonNode>()).ToArray()),
                ["conflicts"] = new JsonArray(((wh?["ConflictsOn"] as JsonArray)?.Select(x => (JsonNode)S(x)) ?? Enumerable.Empty<JsonNode>()).ToArray()),
            };
            // 2.0.1.3: ExplorerPatcher works on the same taskbar and windows as our mod: the app says so.
            data["ep"] = File.Exists(EpFile) ? FileVersionInfo.GetVersionInfo(EpFile).ProductVersion ?? "?" : "";
            var p = Report("check-performance.json");
            var items = (p?["Items"] as JsonArray)?.ToList() ?? new List<JsonNode>();
            int diff = items.Count(i => i?["Ok"] != null ? !B(i["Ok"]) : S(i?["Current"]) != S(i?["Target"]));
            data["perf"] = new JsonObject { ["match"] = items.Count - diff, ["total"] = items.Count, ["backup"] = B(p?["UserBackupPresent"]), ["recent"] = p?["RecentFiles"] == null || B(p["RecentFiles"]) };
            object sacV = null;
            try { using var k = Registry.LocalMachine.OpenSubKey(@"SYSTEM\CurrentControlSet\Control\CI\Policy"); sacV = k?.GetValue("VerifiedAndReputablePolicyState"); } catch { }
            data["sac"] = sacV is int sv ? (sv == 0 ? "Off" : sv == 1 ? "On" : sv == 2 ? "Evaluation" : "n/a") : "n/a";
            var sh = Report("check-shell.json");
            string dllPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "dxgi.dll");
            bool oldDll = File.Exists(dllPath) && FileVersionInfo.GetVersionInfo(dllPath).ProductName == "OGD RetroShell";
            data["dll"] = new JsonObject
            {
                ["state"] = S(sh?["InstalledState"]), ["canInstall"] = B(sh?["CanInstall"]), ["ours"] = oldDll,
                ["flatWindows"] = S(sh?["Settings"]?["FlatWindows"]) == "1",
                ["blockers"] = new JsonArray(((sh?["Blockers"] as JsonArray) ?? new JsonArray()).Select(x => (JsonNode)JsonValue.Create(S(x))).ToArray()),
                ["available"] = sh != null && (B(sh["CanInstall"]) || S(sh["InstalledState"]) == "Installed"),
            };
            var sty = Report("check-style.json");
            data["win10style"] = B(sty?["Win10StyleActive"]);
            // 1.7.3.0: the 4K wallpaper pack is optional in the setup: the app lists its wallpapers only if it is there.
            string w4k = ModulesDir.Length > 0 ? Path.Combine(ModulesDir, "Assets", "OGD-Wallpapers-4K") : "";
            data["wall4k"] = w4k.Length > 0 && Directory.Exists(w4k) && Directory.EnumerateFiles(w4k, "*-dark.jpg").Any();
            string curTheme = "";
            try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Themes"); curTheme = k?.GetValue("CurrentTheme") as string ?? ""; } catch { }
            string pcIcon = "";
            try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Explorer\CLSID\{20D04FE0-3AEA-1069-A2D8-08002B30309D}\DefaultIcon"); pcIcon = k?.GetValue("") as string ?? ""; } catch { }
            var ir = Report("icons-apply.json");
            data["look"] = new JsonObject
            {
                ["theme"] = curTheme.Contains(@"\OGD RetroShell\", StringComparison.OrdinalIgnoreCase) ? Path.GetFileNameWithoutExtension(curTheme).Replace("OGD RetroShell - ", "") : "",
                ["icons"] = iconsOn, ["ogdIcons"] = pcIcon.Contains(@"OGD\RetroShell\Icons\Questo-PC", StringComparison.OrdinalIgnoreCase),
                ["iconStyle"] = S(ir?["Style"]), ["systemWide"] = B(ir?["SystemWide"]),
                ["views"] = File.Exists(Path.Combine(OgdData, "FolderViews", "original-state.json")),
            };
            var aw = Report("check-recallwidgets.json");
            data["ai"] = aw == null ? null : new JsonObject { ["widgets"] = B(aw["WidgetsInstalled"]), ["recall"] = S(aw["Recall"]) };
            var ux = Report("check-uxtheme.json");
            data["ux"] = new JsonObject
            {
                ["installed"] = B(ux?["UltraUXThemePatcher"]?["Installed"]), ["version"] = S(ux?["UltraUXThemePatcher"]?["Version"]),
                ["thirdParty"] = B(ux?["Style"]?["ThirdParty"]), ["styleName"] = S(ux?["Style"]?["StyleName"]), ["notLoaded"] = B(ux?["Style"]?["NotLoaded"]),
            };
            if (B(ux?["Style"]?["NotLoaded"])) Log("StStyleNotLoaded");
            data["applied"] = new[] { "FlatLook", "Icons", "Performance", "ClassicMenu" }.Any(x => File.Exists(Path.Combine(OgdData, x, "original-state.json")));
            V("== Controllo completato in " + Sec(sw.Elapsed.TotalSeconds));
            Emit(data);
            // 2.0.1.11: the icons last: the page is already filled in. (Missing .ico copied back, values put back.)
            if (iconsOn && File.Exists(Path.Combine(OgdData, "Icons", "guardiano.json")))
            {
                Run("Win10Icons.ps1", "-Action", "Repair", "-ReportPath", RP("icons-repair.json"));
                var ri = Report("icons-repair.json");
                if (ri?["Repaired"] is JsonArray rp && rp.Count > 0) Log("IconsRepaired", rp.Count);
                if (ri?["Refreshed"] is JsonArray rf && rf.Count > 0) { Log("IconsRefreshed", rf.Count); RestartExplorer("-RebuildIconCache"); }
            }
            WriteTimes("controllo");
            return 0;
        }
        static void Emit(JsonObject data) => Program.Emit("stato", new JsonObject { ["data"] = data });

        // ------------------------------------------------------------------ theme (Windows 10, 8, 7, XP)
        // One value of the user, read by OGD Start and listened to by the Windhawk mod: they change on the fly.
        const string SkinKey = @"Software\OGD\RetroShell\Skin";
        static readonly Dictionary<string, string> Skins = new() { ["win10"] = "Windows 10", ["win8"] = "Windows 8", ["win7"] = "Windows 7", ["winxp"] = "Windows XP" };
        static readonly string[] IconStyles = { "Modern", "Light", "Prisma", "Metro", "Aurora", "Orizzonte" };
        static string CurrentSkin()
        {
            try { using var k = Registry.CurrentUser.OpenSubKey(SkinKey); return k?.GetValue("Skin") is string s && Skins.ContainsKey(s) ? s : ""; } catch { return ""; }
        }
        /// <summary>2.0.1.12: after "Usa lo Start di Windows", the Start button and the Windows key open OGD Start again.</summary>
        public static int BackToOgdStart()
        {
            bool ok = false;
            try
            {
                using (var k = Registry.CurrentUser.CreateSubKey(@"Software\OGD\RetroShell\Start")) k.SetValue("StartWindows", 0, RegistryValueKind.DWord);
                if (EventWaitHandle.TryOpenExisting(@"Local\OGD.RetroShell.Start.Back", out var ev)) { ev.Set(); ev.Dispose(); ok = true; }
            }
            catch (Exception ex) { V("scelta dello Start non cambiata: " + ex.Message); }
            Log(ok ? "StartBack" : "StartNotStarted");
            Done(ok);
            return ok ? 0 : 1;
        }
        public static int SetSkin(string id, bool alone)
        {
            bool ok = false;
            if (Skins.TryGetValue(id, out var name))
            {
                try { using var k = Registry.CurrentUser.CreateSubKey(SkinKey); k.SetValue("Skin", id, RegistryValueKind.String); ok = CurrentSkin() == id; }
                catch (Exception ex) { V("tema non scritto: " + ex.Message); }
            }
            Log(ok ? "SkinSet" : "Failed", ok ? name : "tema " + id);
            if (alone) Done(ok);
            return ok ? 0 : 1;
        }

        // ------------------------------------------------------------------ apply
        static string EpFile => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "ExplorerPatcher", "ep_setup.exe");
        public static int Apply(JsonObject o)
        {
            bool O(string k) => o[k] is JsonValue v && v.TryGetValue<bool>(out var b) && b;
            string Sx(string k, string d) => o[k]?.ToString() ?? d;
            if (Missing().Any()) { Log("MissingFiles", string.Join(", ", Missing())); return 2; }
            string flatMode = Sx("flatMode", "Keep");
            Log("RestorePointStart");
            var r = Run("New-RestorePoint.ps1", "-ReportPath", RP("punto-ripristino.json"));
            var rp = Report("punto-ripristino.json");
            if (r.Code != 0 || rp == null || S(rp["Status"]) != "Verified") { Log("RestoreFail"); Done(false); return 3; }
            Log("RestoreOk", S(rp["SequenceNumber"]));
            // Before the modules: three of them read it.
            if (o.ContainsKey("slow")) SetSlowPc(O("slow"));
            bool dllToVerify = false; string dllSince = null;
            // Flat look first: the other modules save their own originals after it, so "Remove all" (reverse order) ends on the true original.
            // Aero Lite (1.7.1.0-1.7.2.1) has been removed: leftovers of a PC updated from those versions go away first
            // (its backup puts the transparency back as it was), so the flat look can turn the transparency off again.
            UndoAeroLiteLegacy();
            if (O("flat")) { var fr = Run("FlatLook.ps1", "-Action", "Apply", "-Mode", flatMode, "-ReportPath", RP("flat-apply.json")); Log(fr.Code == 0 ? "FlatApplied" : "Failed", "FlatLook.ps1"); }
            if (O("theme"))
            {
                string themeMode = flatMode;
                if (themeMode == "Keep")
                {
                    object light = null;
                    try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize"); light = k?.GetValue("AppsUseLightTheme"); } catch { }
                    themeMode = light is int li && li == 0 ? "Dark" : "Light";
                }
                var targs = new List<string> { "-Action", "Apply", "-Mode", themeMode, "-Wallpaper", Sx("wall", "Onde").Replace(" ", "").Replace(":", ""), "-ReportPath", RP("theme-apply.json") };
                if (O("pack")) targs.Add("-ThemesPack");
                var tr = Run("Install-FlatTheme.ps1", targs.ToArray());
                if (O("pack") && tr.Code == 0) Log("PackInstalled");
                Log(tr.Code == 0 ? "ThemeApplied" : "Failed", "Install-FlatTheme.ps1");
            }
            // The drive bars hold the drives' icons (theirs is drawn from the original): given back first, so the new
            // icon style reaches the drives too; the bars are put on again below.
            bool barsOn = DriveBarsOn(), barsOff = false;
            if (O("icons") && barsOn) barsOff = Run("DriveBars.ps1", "-Action", "Rollback", "-ReportPath", RP("drivebars-rollback.json")).Code == 0;
            if (O("icons"))
            {
                var ia = new List<string> { "-Action", "Apply", "-ReportPath", RP("icons-apply.json") };
                if (O("ogdIcons")) ia.Add("-IncludeOgdBranded");
                if (O("iconsAll")) ia.Add("-SystemWide");
                ia.AddRange(new[] { "-Style", IconStyles.Contains(Sx("iconStyle", "Modern")) ? Sx("iconStyle", "Modern") : "Modern" });
                var icr = Run("Win10Icons.ps1", ia.ToArray());
                Log(icr.Code == 0 ? "IconsApplied" : "Failed", "Win10Icons.ps1");
            }
            // Before OGD Start and the mod, so they start with the chosen theme already.
            if ((O("start") || O("windhawk")) && Skins.ContainsKey(Sx("skin", ""))) SetSkin(Sx("skin", ""), false);
            if (O("menu")) { var mr = Run("ClassicMenu.ps1", "-Action", "Apply", "-ReportPath", RP("menu-apply.json")); Log(mr.Code == 0 ? "MenuApplied" : "Failed", "ClassicMenu.ps1"); }
            if (O("start"))
            {
                var sr = Run("OgdStart.ps1", "-Action", "Install", "-ReportPath", RP("start-install.json"));
                var sj = Report("start-install.json");
                if (S(sj?["Error"]) != "") Fail("OgdStart.ps1");
                if (S(sj?["Error"]) == "RuntimeMissing") Log("StartNoRuntime");
                else if (S(sj?["Error"]) == "PackageMissing") Log("StartNotBuilt");
                else if (S(sj?["Error"]) == "NotStarted") Log("StartNotStarted");
                else Log(sr.Code == 0 ? "StartApplied" : "Failed", "OgdStart.ps1");
            }
            // 1.7.3.0: space bar on the drive icons. Unticked while installed = taken away (original icons back).
            if (O("drivebars"))
            {
                var dr = Run("DriveBars.ps1", "-Action", "Install", "-ReportPath", RP("drivebars-install.json"));
                string de = S(Report("drivebars-install.json")?["Error"]);
                if (de != "") Fail("DriveBars.ps1");
                Log(de == "PackageMissing" ? "StartNotBuilt" : de == "NotStarted" ? "DriveBarsNotStarted" : dr.Code == 0 ? "DriveBarsApplied" : "Failed", "DriveBars.ps1");
            }
            else if (barsOn && barsOff) Log("DriveBarsRemoved");
            else if (barsOn && Run("DriveBars.ps1", "-Action", "Rollback", "-ReportPath", RP("drivebars-rollback.json")).Code == 0) Log("DriveBarsRemoved");
            // 2.0.0.0: "Tema OGD Windows 10" through Windhawk. 22/12/2026 (Luis): OGD Completo is installed and turned on by
            // the module; Windhawk is installed with winget only if the user ticked "Installa Windhawk" (never automatic). Unticked while applied = everything put back.
            if (O("windhawk"))
            {
                // HF1: Windhawk itself is installed only with the user's own tick (whInstall, off by default).
                var wargs = new List<string> { "-Action", "Install", "-ReportPath", RP("windhawk-install.json") };
                if (O("whInstall")) wargs.Add("-InstallWindhawk");
                wargs.AddRange(new[] { "-SpazioFinestre", O("space") ? "1" : "0", "-MenuClassico", O("menu") ? "1" : "0" });
                var wr = Run("WindhawkTheme.ps1", wargs.ToArray());
                var wj = Report("windhawk-install.json");
                var we = S(wj?["Error"]);
                if (we == "WindhawkMissing") Log("WindhawkMissing");
                else if (we == "WindhawkInstallFailed") Log("WindhawkInstallFailed");
                else if (we == "WindhawkNotWorking") Log("WindhawkNotWorking");
                else
                {
                    if (wj?["WindhawkInstalledNow"] != null) Log("WindhawkInstalledNow");
                    if (S(wj?["OgdModInstalled"]) != "") Log("WindhawkModInstalled", S(wj?["OgdModInstalled"]));
                    if (wj?["CompileErrors"] != null) Log("WindhawkModCompileFailed");
                    Log(wr.Code == 0 ? "WindhawkApplied" : "Failed", "WindhawkTheme.ps1");
                    var miss = (wj?["Missing"] as JsonArray)?.Select(x => S(x)).Where(x => x != "").ToList();
                    if (miss != null && miss.Count > 0) Log("WindhawkModsMissing", string.Join(", ", miss));
                }
            }
            else if (File.Exists(WindhawkBackup) && Run("WindhawkTheme.ps1", "-Action", "Rollback", "-ReportPath", RP("windhawk-rollback.json")).Code == 0) Log("WindhawkRemoved");
            // 2.0.1.8: ExplorerPatcher deletes the registry switch at every start of File Explorer: without our mod the menu depends on it.
            if (O("menu") && File.Exists(EpFile))
            {
                Run("WindhawkTheme.ps1", "-Action", "Inspect", "-ReportPath", RP("menu-verify.json"));
                Log(B(Report("menu-verify.json")?["ClassicMenu"]) ? "MenuByMod" : "MenuNeedsMod");
            }
            if (O("perf"))
            {
                var pargs = new List<string> { "-Action", "Apply", "-ReportPath", RP("performance-apply.json") };
                if (O("recent")) pargs.Add("-KeepRecent");
                var pr = Run("Performance-Patch.ps1", pargs.ToArray());
                Log(pr.Code == 0 ? "PerfApplied" : pr.Code == 2 ? "PerfPartial" : "Failed", "Performance-Patch.ps1");
            }
            if (O("ai"))
            {
                var ar = Run("Remove-RecallWidgets.ps1", "-Action", "Apply", "-ReportPath", RP("recallwidgets-apply.json"));
                if (ar.Code == 0) { Log("AIApplied"); if (B(Report("recallwidgets-apply.json")?["RestartNeeded"])) Log("AIRestart"); } else Log("AIPartial");
            }
            if (O("dll"))
            {
                dllSince = DateTime.Now.ToString("o");
                var ir = Run("Shell-Patch.ps1", "-Action", "Install", "-ReportPath", RP("shell-install.json"));
                if (ir.Code == 0)
                {
                    var cfg = new List<string> { "-Action", "Configure", "-Profile", "Flat", "-ReportPath", RP("shell-configure.json") };
                    if (O("accent")) cfg.Add("-AccentBorder");
                    if (O("instant")) cfg.Add("-InstantWindows");
                    if (O("title")) cfg.Add("-AccentTitleBar");
                    if (O("everywhere")) cfg.Add("-FlatEverywhere");
                    var cr = Run("Shell-Patch.ps1", cfg.ToArray());
                    if (cr.Code == 0) { Log("DllApplied"); dllToVerify = true; } else Log("Failed", "Shell-Patch.ps1 Configure");
                }
                else Log("Failed", "Shell-Patch.ps1 Install");
            }
            // 2.0.0.8: the old DLL taken away only when the user ticks it (the Windhawk mod, part "Menu ed Esplora
            // file", does the same things now). Same steps as "Remove all".
            if (O("dllRemove") && !O("dll"))
            {
                string oldPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "dxgi.dll");
                if (File.Exists(oldPath) && FileVersionInfo.GetVersionInfo(oldPath).ProductName == "OGD RetroShell")
                {
                    Run("Shell-Patch.ps1", "-Action", "Configure", "-Profile", "Windows11");
                    var ur = Run("Shell-Patch.ps1", "-Action", "Uninstall", "-ReportPath", RP("old-dll-removal.json"));
                    Log(ur.Code == 0 ? "DllRemoved" : "Failed", "Shell-Patch.ps1 Uninstall");
                }
                else Log("DllNotThere");
            }
            var rx = new List<string>();
            if (O("fast")) rx.Add("-ResetViews");
            if (O("icons")) rx.Add("-RebuildIconCache");
            RestartExplorer(rx.ToArray());
            if (dllToVerify)
            {
                // If Smart App Control / Code Integrity refused the DLL, take it away at once.
                Log("DllCheck");
                Thread.Sleep(6000);
                var vr = Run("Shell-Patch.ps1", "-Action", "Verify", "-Since", dllSince, "-ReportPath", RP("shell-verify.json"));
                if (vr.Code == 4)
                {
                    Log("DllBlocked");
                    Run("Shell-Patch.ps1", "-Action", "Configure", "-Profile", "Windows11");
                    Run("Shell-Patch.ps1", "-Action", "Uninstall", "-ReportPath", RP("shell-uninstall-blocked.json"));
                    RestartExplorer();
                }
                else Log(B(Report("shell-verify.json")?["Loaded"]) ? "DllOk" : "DllUnknown");
            }
            WriteTimes("applica");
            Log("AfterApply");
            return End("EndWithErrors", null);
        }

        // ------------------------------------------------------------------ Aero Lite leftovers (removed feature)
        /// <summary>Aero Lite (1.7.1.0-1.7.2.1) is gone: if its backup or its DLL values are still on this PC,
        /// Remove-All.ps1 -AeroLiteLegacyOnly puts back what it changed and deletes them.</summary>
        static void UndoAeroLiteLegacy()
        {
            bool left = File.Exists(Path.Combine(OgdData, "AeroLite", "original-state.json"));
            if (!left)
            {
                try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\OGD\RetroShell\Shell"); left = k?.GetValue("AeroLite") != null || k?.GetValue("AeroTint") != null || k?.GetValue("AeroAlpha") != null; } catch { }
            }
            if (!left) return;
            var r = Run("Remove-All.ps1", "-AeroLiteLegacyOnly", "-LogPath", RP("aero-legacy.log"));
            Log(r.Code == 0 ? "AeroLegacyRemoved" : "Failed", "Remove-All.ps1 -AeroLiteLegacyOnly");
        }

        // ------------------------------------------------------------------ remove all (same order as before)
        public static int RemoveAll()
        {
            if (Missing().Any()) { Log("MissingFiles", string.Join(", ", Missing())); return 2; }
            string dllPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "dxgi.dll");
            bool oldDll = File.Exists(dllPath) && FileVersionInfo.GetVersionInfo(dllPath).ProductName == "OGD RetroShell";
            if (Run("Win10Style.ps1", "-Action", "Rollback", "-ReportPath", RP("style-rollback.json")).Code == 0) Log("StyleRemoved");
            var er = Run("ExplorerPatcherProfile.ps1", "-Action", "Rollback", "-ReportPath", RP("explorerpatcher-rollback.json"));
            var epb = Report("explorerpatcher-rollback.json");
            if (er.Code == 0 && epb != null && !B(epb["BackupPresent"])) Log("EPRemoved");
            // Theme first: re-applying the old theme also resets mode/transparency, then Flat look restores the exact originals.
            if (Run("Install-FlatTheme.ps1", "-Action", "Remove", "-ReportPath", RP("theme-remove.json")).Code == 0) Log("ThemeRemoved");
            if (Run("Win10Icons.ps1", "-Action", "Rollback", "-ReportPath", RP("icons-rollback.json")).Code == 0) Log("IconsRemoved");
            UndoAeroLiteLegacy();
            Run("ClassicMenu.ps1", "-Action", "Rollback", "-ReportPath", RP("menu-rollback.json"));
            // Bars first: OGD-Start.exe does both, and goes away with the last of the two.
            if ((DriveBarsOn() || Directory.Exists(Path.Combine(OgdData, "DriveBars"))) && Run("DriveBars.ps1", "-Action", "Rollback", "-ReportPath", RP("drivebars-rollback.json")).Code == 0) Log("DriveBarsRemoved");
            if (Directory.Exists(Path.Combine(OgdData, "Start", "bin")) && Run("OgdStart.ps1", "-Action", "Rollback", "-ReportPath", RP("start-rollback.json")).Code == 0) Log("StartRemoved");
            if (File.Exists(WindhawkBackup) && Run("WindhawkTheme.ps1", "-Action", "Rollback", "-ReportPath", RP("windhawk-rollback.json")).Code == 0) Log("WindhawkRemoved");
            if (File.Exists(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), "OGD", "RetroShell", "RecallWidgets", "original-state.json")))
                Log(Run("Remove-RecallWidgets.ps1", "-Action", "Rollback", "-ReportPath", RP("recallwidgets-rollback.json")).Code == 0 ? "AIRemoved" : "AIPartial");
            if (Run("Performance-Patch.ps1", "-Action", "Rollback", "-ReportPath", RP("performance-rollback.json")).Code == 2) Log("PerfPartialRemove");
            if (Run("FlatLook.ps1", "-Action", "Rollback", "-ReportPath", RP("flat-rollback.json")).Code == 0) Log("FlatRemoved");
            if (oldDll)
            {
                Run("Shell-Patch.ps1", "-Action", "Configure", "-Profile", "Windows11");
                if (Run("Shell-Patch.ps1", "-Action", "Uninstall", "-ReportPath", RP("old-dll-removal.json")).Code == 0) Log("DllRemoved");
            }
            try { using var k = Registry.CurrentUser.OpenSubKey(SkinKey, true); k?.DeleteValue("Skin", false); } catch { }
            SetSlowPc(false);
            RestartExplorer("-RestoreViews", "-RebuildIconCache");
            WriteTimes("rimuovi");
            return End("RemovedPartly", "Removed");
        }

        // ------------------------------------------------------------------ File Explorer
        public static void RestartExplorer(params string[] extra)
        {
            Log("Explorer");
            try { using var k = Registry.CurrentUser.OpenSubKey(@"Software\OGD\RetroShell\Shell", true); k?.SetValue("CrashCount", 0, RegistryValueKind.DWord); } catch { }
            var xr = Run("Explorer-Restart.ps1", new[] { "-Action", "Restart", "-ReportPath", RP("explorer-restart.json") }.Concat(extra).ToArray());
            // Safety net: never leave the user without a desktop (and never start File Explorer as administrator).
            int session = Process.GetCurrentProcess().SessionId;
            bool Running() => Process.GetProcessesByName("explorer").Any(x => { try { return x.SessionId == session; } catch { return false; } });
            var t0 = DateTime.Now;
            while (!Running() && (DateTime.Now - t0).TotalSeconds < 3) Thread.Sleep(100);
            if (!Running())
            {
                if (Program.IsAdmin())
                    Debloater.PowerShell("$t='OGD RetroShell - Esplora risorse';" +
                        "Register-ScheduledTask -TaskName $t -Action (New-ScheduledTaskAction -Execute (Join-Path $env:WINDIR 'explorer.exe')) " +
                        "-Principal (New-ScheduledTaskPrincipal -UserId ([Security.Principal.WindowsIdentity]::GetCurrent().Name) -LogonType Interactive -RunLevel Limited) " +
                        // 2.0.1.4: without these settings the task does not start on battery power.
                        "-Settings (New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero)) -Force | Out-Null;" +
                        "Start-ScheduledTask -TaskName $t; Start-Sleep -Seconds 2; Unregister-ScheduledTask -TaskName $t -Confirm:$false -ErrorAction SilentlyContinue");
                else Process.Start(new ProcessStartInfo(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "explorer.exe")) { UseShellExecute = true });
                t0 = DateTime.Now;
                while (!Running() && (DateTime.Now - t0).TotalSeconds < 5) Thread.Sleep(100);
                if (Running()) V("explorer.exe riavviato dal motore");
                else { V("explorer.exe non e ripartito"); Fail("Explorer-Restart.ps1"); Log("ExplorerNotStarted"); }
            }
            if (xr.Code != 0) Log("Failed", "Explorer-Restart.ps1");
        }
        /// <summary>2.0.1.11: "Velocizza Esplora file" alone: saved folder views reset (the originals are backed up once), generic folder type.</summary>
        public static int SpeedUpExplorer()
        {
            RestartExplorer("-ResetViews");
            bool ok = Failed().Length == 0 && (Report("explorer-restart.json")?["Messages"] as JsonArray)?.Count > 0;
            Log(ok ? "ViewsReset" : "Failed", "Explorer-Restart.ps1");
            Done(ok);
            return ok ? 0 : 1;
        }
        public static int ExplorerOnly() { Log("ExplorerTip"); RestartExplorer("-RebuildIconCache"); Log("ExplorerRestarted"); Done(true); return 0; }

        // ------------------------------------------------------------------ measure
        public static int Measure(string label)
        {
            label = System.Text.RegularExpressions.Regex.Replace(label ?? "", @"[^\w-]", "");
            if (label.Length == 0) label = "misura-" + DateTime.Now.ToString("HHmm");
            Log("Measuring");
            var mr = Run("Measure-Responsiveness.ps1", "-Label", label, "-OutFolder", Reports);
            if (mr.Code != 0) { Log("Failed", "Measure-Responsiveness.ps1"); Done(false); return 1; }
            Log("MeasureDone", Reports);
            // After a "dopo" measurement, compare it at once with the latest "prima" one.
            if (label.StartsWith("dopo", StringComparison.OrdinalIgnoreCase) && Directory.GetFiles(Reports, "misura-prima*.json").Length > 0)
            {
                var cr = Run("Compare-Measurements.ps1", "-Folder", Reports, "-Before", "prima", "-After", "dopo");
                if (cr.Code == 0) foreach (var l in cr.Out.Split('\n').Select(x => x.TrimEnd()).Where(x => x.Trim().Length > 0)) LogText(l);
            }
            Done(true);
            return 0;
        }
        public static string SuggestedLabel(string version)
        {
            bool applied = new[] { "FlatLook", "Icons", "Performance", "ClassicMenu" }.Any(x => File.Exists(Path.Combine(OgdData, x, "original-state.json")));
            return (applied ? "dopo" : "prima") + "-" + version.Split(' ')[0] + "-" + DateTime.Now.ToString("HHmm");
        }

        // ------------------------------------------------------------------ PowerShell limits
        /// <summary>2.0.1.3: the app no longer lifts the PowerShell limits: every module is started with its own
        /// "-ExecutionPolicy Bypass", which is enough. Only the leftovers of an older version that was cut short are put right.</summary>
        public static int PolicyCheck() =>
            File.Exists(Path.Combine(OgdData, "PowerShellPolicy", "original-state.json")) ? PolicyRollback() : 0;
        public static int PolicyRollback()
        {
            V("== Limiti di PowerShell: rimessi quelli originali...");
            return Run("Set-PowerShellPolicy.ps1", "-Action", "Rollback", "-ReportPath", RP("powershell-rollback.json")).Code;
        }

        // ------------------------------------------------------------------ disclaimer (same registry key as before)
        const string DisclaimerVersion = "1";
        const string DisclaimerKey = @"Software\OGD\RetroShell\Disclaimer";
        public static int Disclaimer(string action, string lang, string version)
        {
            if (action == "stato")
            {
                bool ok = false;
                try { using var k = Registry.CurrentUser.OpenSubKey(DisclaimerKey); ok = k != null && Convert.ToInt32(k.GetValue("Accepted") ?? 0) == 1 && (k.GetValue("DisclaimerVersion") as string) == DisclaimerVersion; } catch { }
                string file = Path.Combine(ModulesDir, lang == "en" ? "README-FIRST.txt" : "LEGGIMI-PRIMA.txt");
                Program.Emit("liberatoria", new JsonObject { ["accepted"] = ok, ["text"] = File.Exists(file) ? File.ReadAllText(file) : null });
                return 0;
            }
            string now = DateTime.Now.ToString("o");
            using (var k = Registry.CurrentUser.CreateSubKey(DisclaimerKey))
            {
                k.SetValue("Accepted", 1, RegistryValueKind.DWord); k.SetValue("DisclaimerVersion", DisclaimerVersion);
                k.SetValue("AcceptedOn", now); k.SetValue("AppVersion", version ?? ""); k.SetValue("Language", lang ?? "it");
            }
            try
            {
                Directory.CreateDirectory(OgdData);
                var j = new JsonObject { ["Accepted"] = true, ["DisclaimerVersion"] = DisclaimerVersion, ["AcceptedOn"] = now, ["AppVersion"] = version, ["Language"] = lang, ["User"] = Environment.UserName, ["Computer"] = Environment.MachineName };
                File.WriteAllText(Path.Combine(OgdData, "liberatoria-accettata.json"), j.ToJsonString(new JsonSerializerOptions { WriteIndented = true }), new UTF8Encoding(false));
            }
            catch { }
            Program.Emit("liberatoria", new JsonObject { ["accepted"] = true });
            return 0;
        }

        /// <summary>The honest end of a run: with the names of the modules that failed, if any.</summary>
        static int End(string badKey, string okKey)
        {
            string bad = Failed();
            if (bad.Length > 0) Log(badKey, bad); else if (okKey != null) Log(okKey);
            Done(bad.Length == 0);
            return bad.Length == 0 ? 0 : 1;
        }
        static void Done(bool ok) => Program.Emit("done", new JsonObject { ["ok"] = ok });
    }
}
