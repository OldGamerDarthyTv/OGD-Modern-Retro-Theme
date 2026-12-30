// OGD RetroShell - Engine: #OGD Retro Debloater (state, apply with backup, rollback).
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
using System.Text.RegularExpressions;
using Microsoft.Win32;

namespace OGD.RetroShell.Engine
{
    /// <summary>What the debloater must NEVER touch, whatever the catalog says (second safety net).</summary>
    internal static class Protected
    {
        // Sign-in, profile sync, Store, Xbox/gaming, Windows Update, audio, network, security, core system.
        static readonly string[] Services =
        {
            "wlidsvc", "TokenBroker", "OneSyncSvc", "CDPSvc", "CDPUserSvc", "UserDataSvc", "UnistoreSvc", "PimIndexMaintenanceSvc",
            "VaultSvc", "NgcSvc", "NgcCtnrSvc", "WbioSrvc", "KeyIso", "SamSs", "LSM", "ProfSvc", "Netlogon", "LanmanWorkstation", "LanmanServer",
            "InstallService", "ClipSVC", "AppXSvc", "LicenseManager", "StorSvc", "wuauserv", "BITS", "DoSvc", "UsoSvc", "TrustedInstaller", "WaaSMedicSvc",
            "XblAuthManager", "XblGameSave", "XboxNetApiSvc", "XboxGipSvc", "GamingServices", "GamingServicesNet", "BcastDVRUserService",
            "Audiosrv", "AudioEndpointBuilder", "MMCSS", "Dhcp", "Dnscache", "nsi", "NlaSvc", "netprofm", "WlanSvc", "BFE", "mpssvc", "iphlpsvc",
            "WinDefend", "WdNisSvc", "SecurityHealthService", "wscsvc", "EventLog", "Schedule", "RpcSs", "RpcEptMapper", "DcomLaunch", "PlugPlay",
            "Power", "Themes", "UxSms", "FontCache", "ShellHWDetection", "CryptSvc", "Winmgmt", "SENS", "UserManager", "StateRepository", "TimeBrokerSvc",
            "Spotify",
        };
        static readonly string[] AppPrefixes =
        {
            "Microsoft.WindowsStore", "Microsoft.StorePurchaseApp", "Microsoft.Xbox", "Microsoft.GamingApp", "Microsoft.GamingServices", "Microsoft.XboxGamingOverlay",
            "SpotifyAB.SpotifyMusic", "Microsoft.DesktopAppInstaller", "Microsoft.WindowsTerminal", "Microsoft.VCLibs", "Microsoft.NET", "Microsoft.UI.Xaml",
            "Microsoft.AAD.BrokerPlugin", "Microsoft.AccountsControl", "Microsoft.Windows.CloudExperienceHost", "MicrosoftWindows.Client", "Microsoft.SecHealthUI",
            "Microsoft.Windows.ShellExperienceHost", "Microsoft.Windows.StartMenuExperienceHost", "Microsoft.WindowsAppRuntime", "Microsoft.Services.Store",
            "Microsoft.LockApp", "Microsoft.Win32WebViewHost", "Microsoft.MicrosoftEdge", "Microsoft.Windows.ContentDeliveryManager",
        };
        public static bool Service(string name) => Services.Any(s => name.Equals(s, StringComparison.OrdinalIgnoreCase) || name.StartsWith(s + "_", StringComparison.OrdinalIgnoreCase));
        public static bool App(string name) => AppPrefixes.Any(p => name.StartsWith(p, StringComparison.OrdinalIgnoreCase));
    }

    internal sealed class AppInfo { public string Name, FullName, Family; public bool Provisioned, NonRemovable; public string ProvisionedName; }

    internal static class Debloater
    {
        public static string DataDir => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), "OGD", "RetroShell", "Debloater");
        static Dictionary<string, AppInfo> apps;

        public static JsonObject LoadCatalog()
        {
            string f = Path.Combine(AppContext.BaseDirectory, "catalogo-debloater.json");
            return JsonNode.Parse(File.ReadAllText(f)).AsObject();
        }

        // ------------------------------------------------------------------ choices and requirements (2.0.1.7)
        /// <summary>Every action an item can do: its own, or those of all its choices (drop-down items).</summary>
        public static IEnumerable<JsonObject> Acts(JsonNode it) =>
            ((it["actions"] as JsonArray) ?? new JsonArray()).Concat(((it["choices"] as JsonArray) ?? new JsonArray()).SelectMany(c => c["actions"].AsArray())).Cast<JsonObject>();

        /// <summary>Why an item makes no sense on this PC, or null: Windows too old, or the program it is for is not installed.</summary>
        static string NotForThisPc(JsonObject it)
        {
            if (it["minBuild"] is JsonNode b && Environment.OSVersion.Version.Build < (int)b) return "serve una versione piu recente di Windows";
            if (it["needs"] is JsonArray n && !n.Any(f => File.Exists(Environment.ExpandEnvironmentVariables((string)f)))) return "programma non installato";
            return null;
        }

        /// <summary>The choice in use: the one whose values are all there; the Windows default when nothing was ever set; null when it is something else.</summary>
        static string CurrentChoice(JsonObject it, Func<JsonObject, bool> equal, Func<JsonObject, bool> exists)
        {
            foreach (var c in it["choices"].AsArray()) if (c["actions"].AsArray().All(a => equal(a.AsObject()))) return (string)c["id"];
            return Acts(it).Any(exists) ? null : (string)it["default"];
        }

        /// <summary>Turns "id" and "id=choice" into items with their actions; what is wrong goes to <paramref name="bad"/>.</summary>
        static List<JsonObject> Resolve(JsonObject cat, IEnumerable<string> tokens, List<string> bad)
        {
            var want = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var t in tokens) { int i = t.IndexOf('='); want[i < 0 ? t : t[..i]] = i < 0 ? null : t[(i + 1)..]; }
            var list = new List<JsonObject>();
            foreach (JsonObject it in cat["items"].AsArray())
            {
                string id = (string)it["id"];
                if (!want.TryGetValue(id, out var choice)) continue;
                var actions = it["actions"] as JsonArray;
                if (it["choices"] is JsonArray cs) actions = cs.FirstOrDefault(c => string.Equals((string)c["id"], choice, StringComparison.OrdinalIgnoreCase))?["actions"] as JsonArray;
                if (actions == null) { bad.Add(id); continue; }
                list.Add(new JsonObject { ["id"] = id, ["actions"] = actions.DeepClone() });
            }
            return list;
        }

        // ------------------------------------------------------------------ registry helpers
        static RegistryKey Root(string key, out string sub)
        {
            int i = key.IndexOf('\\');
            string hive = key[..i]; sub = key[(i + 1)..];
            var view = RegistryView.Registry64;
            return hive.ToUpperInvariant() switch
            {
                "HKCU" => RegistryKey.OpenBaseKey(RegistryHive.CurrentUser, view),
                "HKLM" => RegistryKey.OpenBaseKey(RegistryHive.LocalMachine, view),
                _ => throw new ArgumentException("hive non supportato: " + hive),
            };
        }
        public static (bool exists, object value, string kind) RegGet(string key, string name)
        {
            using var r = Root(key, out var sub);
            using var k = r.OpenSubKey(sub);
            if (k == null || !k.GetValueNames().Contains(name, StringComparer.OrdinalIgnoreCase)) return (false, null, null);
            var v = k.GetValue(name, null, RegistryValueOptions.DoNotExpandEnvironmentNames);
            string kind = k.GetValueKind(name) switch { RegistryValueKind.DWord => "dword", RegistryValueKind.QWord => "qword", RegistryValueKind.ExpandString => "expand", RegistryValueKind.MultiString => "multi", RegistryValueKind.Binary => "binary", _ => "string" };
            if (v is int iv) v = (long)unchecked((uint)iv);   // DWORD as unsigned: 0xFFFFFFFF round-trips
            if (v is byte[] b) v = Convert.ToHexString(b);
            if (v is string[] m) v = string.Join("\n", m);
            return (true, v, kind);
        }
        public static void RegSet(string key, string name, string kind, JsonNode value)
        {
            using var r = Root(key, out var sub);
            using var k = r.CreateSubKey(sub, true);
            switch (kind)
            {
                case "dword": k.SetValue(name, unchecked((int)Convert.ToUInt32(Num(value))), RegistryValueKind.DWord); break;
                case "qword": k.SetValue(name, Convert.ToInt64(Num(value)), RegistryValueKind.QWord); break;
                case "expand": k.SetValue(name, value.ToString(), RegistryValueKind.ExpandString); break;
                case "multi": k.SetValue(name, value.ToString().Split('\n'), RegistryValueKind.MultiString); break;
                case "binary": k.SetValue(name, Convert.FromHexString(value.ToString()), RegistryValueKind.Binary); break;
                default: k.SetValue(name, value.ToString(), RegistryValueKind.String); break;
            }
        }
        static long Num(JsonNode n) => n is JsonValue v && v.TryGetValue<long>(out var l) ? l : long.Parse(n.ToString());
        public static void RegDelete(string key, string name)
        {
            using var r = Root(key, out var sub);
            using var k = r.OpenSubKey(sub, true);
            k?.DeleteValue(name, false);
        }
        static bool RegEquals(JsonObject a)
        {
            var (ex, v, _) = RegGet((string)a["key"], (string)a["name"]);
            if (!ex) return false;
            string kind = (string)a["kind"];
            if (kind == "dword" || kind == "qword") return Convert.ToInt64(v) == Num(a["value"]);
            return string.Equals(v?.ToString(), a["value"].ToString(), StringComparison.OrdinalIgnoreCase);
        }

        // ------------------------------------------------------------------ services
        static string SvcKey(string n) => @"HKLM\SYSTEM\CurrentControlSet\Services\" + n;
        public static (bool exists, int start, bool delayed) SvcGet(string name)
        {
            var (ex, v, _) = RegGet(SvcKey(name), "Start");
            if (!ex) return (false, -1, false);
            // 1.7.1.0: a leftover key without the program (e.g. Fax removed by Windows) is not an installed service.
            var (ix, _, _) = RegGet(SvcKey(name), "ImagePath");
            if (!ix) return (false, -1, false);
            var (dx, dv, _) = RegGet(SvcKey(name), "DelayedAutostart");
            return (true, Convert.ToInt32(v), dx && Convert.ToInt32(dv) == 1);
        }
        static string ScStart(int start, bool delayed) => start switch { 2 => delayed ? "delayed-auto" : "auto", 3 => "demand", 4 => "disabled", 0 => "boot", 1 => "system", _ => "demand" };
        static int Want(string s) => s == "disabled" ? 4 : s == "auto" ? 2 : 3;
        static void SvcSet(string name, int start, bool delayed)
        {
            var (code, outp) = Run("sc.exe", $"config \"{name}\" start= {ScStart(start, delayed)}");
            if (code == 1060 || outp.Contains("1060")) throw new NotPresentException();
            if (code != 0) throw new Exception("sc config " + name + ": " + outp.Trim());
            if (start == 4) Run("sc.exe", $"stop \"{name}\"");
        }

        // ------------------------------------------------------------------ scheduled tasks
        static bool? TaskEnabled(string path)
        {
            var (code, outp) = Run("schtasks.exe", $"/Query /TN \"{path}\" /FO CSV /NH");
            if (code != 0) return null;
            return !outp.Contains("\"Disabled\"", StringComparison.OrdinalIgnoreCase) && !outp.Contains("\"Disabilitato\"", StringComparison.OrdinalIgnoreCase)
                   && !outp.Contains("\"Disattivato\"", StringComparison.OrdinalIgnoreCase);
        }
        static void TaskSet(string path, bool enable)
        {
            var (code, outp) = Run("schtasks.exe", $"/Change /TN \"{path}\" {(enable ? "/ENABLE" : "/DISABLE")}");
            if (code != 0) throw new Exception("schtasks " + path + ": " + outp.Trim());
        }

        // ------------------------------------------------------------------ power plan
        static string ActivePlan()
        {
            var (_, o) = Run("powercfg.exe", "/getactivescheme");
            var m = Regex.Match(o, "[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}");
            return m.Success ? m.Value.ToLowerInvariant() : null;
        }
        static void SetPlan(string guid)
        {
            var (code, _) = Run("powercfg.exe", "/setactive " + guid);
            if (code == 0) return;
            // Hidden on some PCs (Modern Standby): make it available, then activate.
            Run("powercfg.exe", "-duplicatescheme " + guid + " " + guid);
            var (c2, o2) = Run("powercfg.exe", "/setactive " + guid);
            if (c2 != 0) throw new Exception("piano energetico non disponibile su questo PC: " + o2.Trim());
        }

        // ------------------------------------------------------------------ apps (Windows PowerShell 5.1: Appx module)
        public static Dictionary<string, AppInfo> Apps(bool refresh = false)
        {
            if (apps != null && !refresh) return apps;
            apps = new Dictionary<string, AppInfo>(StringComparer.OrdinalIgnoreCase);
            string script = "$ErrorActionPreference='SilentlyContinue';" +
                "$p=@(Get-AppxProvisionedPackage -Online | Select-Object DisplayName,PackageName);" +
                "$a=@(Get-AppxPackage -AllUsers | Select-Object Name,PackageFullName,PackageFamilyName,NonRemovable);" +
                "[pscustomobject]@{P=$p;A=$a} | ConvertTo-Json -Depth 3 -Compress";
            var (code, outp) = PowerShell(script);
            if (code != 0 || string.IsNullOrWhiteSpace(outp)) { Program.Log("elenco app non letto: " + outp); return apps; }
            int b0 = outp.IndexOf('{'), b1 = outp.LastIndexOf('}');
            if (b0 < 0 || b1 < b0) { Program.Log("elenco app: risposta senza JSON: " + outp); return apps; }
            JsonNode j;
            try { j = JsonNode.Parse(outp[b0..(b1 + 1)]); } catch (Exception ex) { Program.Log("elenco app non valido: " + ex.Message); return apps; }
            var prov = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var p in AsArray(j["P"])) if (p?["DisplayName"] != null) prov[(string)p["DisplayName"]] = (string)p["PackageName"];
            foreach (var a in AsArray(j["A"]))
            {
                string n = (string)a?["Name"]; if (n == null || apps.ContainsKey(n)) continue;
                apps[n] = new AppInfo { Name = n, FullName = (string)a["PackageFullName"], Family = (string)a["PackageFamilyName"], NonRemovable = a["NonRemovable"]?.GetValue<bool>() ?? false,
                                        Provisioned = prov.ContainsKey(n), ProvisionedName = prov.GetValueOrDefault(n) };
            }
            foreach (var kv in prov) if (!apps.ContainsKey(kv.Key)) apps[kv.Key] = new AppInfo { Name = kv.Key, Provisioned = true, ProvisionedName = kv.Value };
            return apps;
        }
        static IEnumerable<JsonNode> AsArray(JsonNode n) => n is JsonArray a ? a : n == null ? Array.Empty<JsonNode>() : new[] { n };

        /// <summary>"assente" | "preinstallata" (Windows/OEM) | "utente" (installed by the user or by a Store promo) | "protetta"</summary>
        public static string AppState(string name)
        {
            if (Protected.App(name)) return "protetta";
            if (!Apps().TryGetValue(name, out var a) || (a.FullName == null && !a.Provisioned)) return "assente";
            if (a.NonRemovable) return "protetta";
            return a.Provisioned ? "preinstallata" : "utente";
        }
        /// <summary>Removes an app: all users, then (if Windows refuses, e.g. 0x80070005) your account; always the
        /// copy for new accounts. Returns a note when the result is partial, throws when the app is still yours.</summary>
        static string RemoveApp(string name)
        {
            if (Protected.App(name)) throw new Exception("app protetta: " + name);
            string n = name.Replace("'", "''");
            var (code, outp) = PowerShell(
                "$n='" + n + "'; $msg=@();" +
                "try { Get-AppxPackage -AllUsers -Name $n | Remove-AppxPackage -AllUsers -ErrorAction Stop } catch { $msg += ('tutti gli utenti: ' + $_.Exception.Message.Trim());" +
                "  try { Get-AppxPackage -Name $n | Remove-AppxPackage -ErrorAction Stop } catch { $msg += ('il tuo account: ' + $_.Exception.Message.Trim()) } }" +
                "try { Get-AppxProvisionedPackage -Online | Where-Object DisplayName -eq $n | ForEach-Object { Remove-AppxProvisionedPackage -Online -PackageName $_.PackageName -ErrorAction Stop | Out-Null } } catch { $msg += ('nuovi account: ' + $_.Exception.Message.Trim()) }" +
                "if (Get-AppxPackage -Name $n) { [Console]::Out.WriteLine(($msg -join ' | ')); exit 3 }" +
                "if (Get-AppxPackage -AllUsers -Name $n) { [Console]::Out.WriteLine('PARZIALE'); exit 0 }" +
                "exit 0");
            if (code != 0) throw new Exception("app non tolta: " + Clean(outp));
            return outp.Contains("PARZIALE") ? "tolta per il tuo account; resta installata per un altro account di questo PC" : null;
        }

        // ------------------------------------------------------------------ state of every item
        public static JsonObject State()
        {
            var cat = LoadCatalog();
            Apps();
            var activePlan = ActivePlan();
            foreach (JsonObject it in cat["items"].AsArray())
            {
                string no = NotForThisPc(it);
                if (it["choices"] is JsonArray)
                {
                    it["choice"] = CurrentChoice(it, RegEquals, a => RegGet((string)a["key"], (string)a["name"]).exists);
                    it["applied"] = false; it["partial"] = false; it["available"] = no == null;
                    if (no != null) it["note"] = no;
                    continue;
                }
                int total = 0, done = 0; string note = no; bool available = no == null;
                foreach (JsonObject a in it["actions"].AsArray())
                {
                    string t = (string)a["type"];
                    if (AppGone(a)) { if (it["actions"].AsArray().Count == 1) { available = false; note = "non serve: app gia disinstallata"; } continue; }
                    total++;
                    switch (t)
                    {
                        case "reg": if (RegEquals(a)) done++; break;
                        case "service":
                            var (ex, st, _) = SvcGet((string)a["name"]);
                            if (!ex) { total--; if (it["actions"].AsArray().Count == 1) { available = false; note = "servizio non presente"; } }
                            else if (st == Want((string)a["start"]) || (Want((string)a["start"]) == 3 && st == 4)) done++;
                            if (Protected.Service((string)a["name"])) { available = false; note = "protetto"; }
                            break;
                        case "task":
                            var en = TaskEnabled((string)a["path"]);
                            if (en == null) total--; else if (en == false) done++;
                            break;
                        case "appx":
                            var s = AppState((string)a["name"]);
                            it["appState"] = s;
                            if (s == "assente") { available = false; note = "non installata"; }
                            else if (s == "protetta") { available = false; note = "protetta"; }
                            else if (s == "utente") note = "installata da te o dallo Store: non tolta dai profili";
                            break;
                        case "clean": break;   // never "applied": it can be done again every time
                        case "powerplan": if (activePlan == ((string)a["plan"]).ToLowerInvariant()) done++; break;
                    }
                }
                it["applied"] = total > 0 && done == total;
                it["partial"] = done > 0 && done < total;
                it["available"] = available;
                if (note != null) it["note"] = note;
            }
            cat["admin"] = Program.IsAdmin();
            cat["backups"] = new JsonArray(ListBackups().Select(b => (JsonNode)b).ToArray());
            return cat;
        }

        // ------------------------------------------------------------------ apply
        sealed class NotPresentException : Exception { }
        // 1.7.1.0: an action that is pointless because the app it controls is already uninstalled
        // (e.g. the Widgets policy after "Disinstalla davvero Widget e Recall").
        static bool AppGone(JsonObject a) => a["ifApp"] is JsonNode n && AppState((string)n) == "assente";

        public static int Apply(IEnumerable<string> ids, bool restorePoint, bool dryRun)
        {
            var cat = LoadCatalog();
            var bad = new List<string>();
            var items = Resolve(cat, ids, bad);
            if (bad.Count > 0) { Program.Emit("error", new JsonObject { ["msg"] = "scelta non valida: " + string.Join(", ", bad) }); return 2; }
            Program.Emit("start", new JsonObject { ["count"] = items.Count, ["dryRun"] = dryRun });
            if (items.Count == 0) { Program.Emit("done", new JsonObject { ["ok"] = 0, ["errors"] = 0 }); return 0; }
            if (!dryRun && !Program.IsAdmin()) { Program.Emit("error", new JsonObject { ["msg"] = "serve l'amministratore" }); return 5; }

            if (restorePoint && !dryRun)
            {
                Program.Emit("phase", new JsonObject { ["msg"] = "Creo il punto di ripristino di Windows..." });
                var (ok, msg) = CreateRestorePoint();
                Program.Emit(ok ? "restorepoint" : "error", new JsonObject { ["ok"] = ok, ["msg"] = msg });
                if (!ok) { Program.Emit("done", new JsonObject { ["ok"] = 0, ["errors"] = 1, ["aborted"] = true }); return 4; }
            }

            var backup = new JsonObject { ["version"] = (string)cat["version"], ["createdUtc"] = DateTime.UtcNow.ToString("o"), ["user"] = Environment.UserName, ["items"] = new JsonArray() };
            string file = Path.Combine(DataDir, "backup-" + DateTime.Now.ToString("yyyyMMdd-HHmmss") + ".json");
            int ok2 = 0, err = 0;
            if (items.Any(i => i["actions"].AsArray().Any(a => (string)a["type"] == "appx"))) Apps(true);
            foreach (var it in items)
            {
                string id = (string)it["id"];
                var done = new JsonArray();
                var problems = new List<string>(); var facts = new List<string>(); bool failed = false;
                foreach (JsonObject a in it["actions"].AsArray())
                {
                    if (AppGone(a)) { problems.Add("non serve: " + (string)a["ifApp"] + " e gia disinstallata"); continue; }
                    try
                    {
                        // 2.0.1.12: deleted files cannot be put back, so nothing goes in the backup.
                        if ((string)a["type"] == "clean") { facts.Add(Cleaner.Say(Cleaner.Clean((string)a["target"], dryRun), dryRun)); continue; }
                        var before = Snapshot(a);
                        if (before == null) continue;   // not present on this PC
                        string note = dryRun ? null : Do(a);
                        var rec = a.DeepClone().AsObject(); rec["before"] = before; done.Add(rec);
                        if (note != null) problems.Add(note);
                    }
                    catch (NotPresentException) { problems.Add(Describe(a) + ": non presente su questo PC, niente da fare"); }
                    catch (Exception ex)
                    {
                        // One blocked setting (e.g. protected by Windows) must not stop the others of the same item.
                        failed = true;
                        problems.Add(Describe(a) + ": " + (ex is UnauthorizedAccessException ? "bloccato da Windows (valore protetto)" : ex.Message));
                    }
                }
                bool itemOk = done.Count > 0 || facts.Count > 0 || !failed;
                bool onlyInfo = itemOk && problems.All(x => x.StartsWith("non serve") || x.Contains("non presente su questo PC"));
                if (itemOk) ok2++; else err++;
                var ev = new JsonObject { ["id"] = id, ["ok"] = itemOk };
                if (problems.Count + facts.Count > 0) { ev["msg"] = string.Join(" | ", facts.Concat(problems)); ev["partial"] = itemOk && !onlyInfo; }
                Program.Emit("item", ev);
                if (done.Count > 0) backup["items"].AsArray().Add(new JsonObject { ["id"] = id, ["actions"] = done });
                // Saved after every item: a crash halfway never loses what was already changed.
                if (!dryRun && done.Count > 0) Save(file, backup);
            }
            bool saved = !dryRun && backup["items"].AsArray().Count > 0;
            bool onlyClean = items.All(i => i["actions"].AsArray().All(a => (string)a["type"] == "clean"));
            if (!dryRun) Run("rundll32.exe", "user32.dll,UpdatePerUserSystemParameters");
            Program.Emit("done", new JsonObject { ["ok"] = ok2, ["errors"] = err, ["backup"] = saved ? file : null, ["restartSuggested"] = !onlyClean });
            return err == 0 ? 0 : 1;
        }

        static JsonObject Snapshot(JsonObject a)
        {
            switch ((string)a["type"])
            {
                case "reg":
                    var (ex, v, k) = RegGet((string)a["key"], (string)a["name"]);
                    return new JsonObject { ["exists"] = ex, ["value"] = v == null ? null : JsonValue.Create(v.ToString()), ["kind"] = k };
                case "service":
                    if (Protected.Service((string)a["name"])) throw new Exception("servizio protetto: " + a["name"]);
                    var (sx, st, dl) = SvcGet((string)a["name"]);
                    return sx ? new JsonObject { ["start"] = st, ["delayed"] = dl } : null;
                case "task":
                    var en = TaskEnabled((string)a["path"]);
                    return en == null ? null : new JsonObject { ["enabled"] = en };
                case "appx":
                    var s = AppState((string)a["name"]);
                    if (s == "assente") return null;
                    if (s == "protetta") throw new Exception("app protetta");
                    var info = Apps()[(string)a["name"]];
                    return new JsonObject { ["family"] = info.Family, ["provisioned"] = info.Provisioned };
                case "powerplan":
                    return new JsonObject { ["plan"] = ActivePlan() };
            }
            throw new Exception("tipo di azione sconosciuto: " + a["type"]);
        }

        static string Do(JsonObject a)
        {
            switch ((string)a["type"])
            {
                case "reg": RegSet((string)a["key"], (string)a["name"], (string)a["kind"], a["value"]); break;
                case "service": var (_, _, dl) = SvcGet((string)a["name"]); SvcSet((string)a["name"], Want((string)a["start"]), dl); break;
                case "task": TaskSet((string)a["path"], false); break;
                case "appx": return RemoveApp((string)a["name"]);
                case "powerplan": SetPlan((string)a["plan"]); break;
            }
            return null;
        }
        static string Describe(JsonObject a) => (string)a["type"] switch
        {
            "reg" => (string)a["name"], "service" => "servizio " + a["name"], "task" => "attivita " + ((string)a["path"]).Split('\\').Last(),
            "appx" => "app " + a["name"], "clean" => "pulizia " + a["target"], _ => (string)a["type"],
        };

        // ------------------------------------------------------------------ rollback
        public static int Rollback(string file)
        {
            if (!Program.IsAdmin()) { Program.Emit("error", new JsonObject { ["msg"] = "serve l'amministratore" }); return 5; }
            // 2.0.1.3: only our own backups, from the protected folder.
            if (!string.Equals(Path.GetDirectoryName(Path.GetFullPath(file)), Path.GetFullPath(DataDir), StringComparison.OrdinalIgnoreCase))
            { Program.Emit("error", new JsonObject { ["msg"] = "il backup non e nella cartella dell'app: " + file }); return 6; }
            var b = JsonNode.Parse(File.ReadAllText(file)).AsObject();
            var known = CatalogTargets(LoadCatalog());
            Program.Emit("start", new JsonObject { ["count"] = b["items"].AsArray().Count, ["backup"] = file });
            var reinstall = new JsonArray();
            var (ok, err, left) = RollbackItems(b, known, a => Undo(a, reinstall), ev => Program.Emit("item", ev));
            Run("rundll32.exe", "user32.dll,UpdatePerUserSystemParameters");
            // 2.0.1.3: what could not be put back stays in the backup, so "Ripristina" can be tried again. The whole one is kept too.
            if (err == 0) { try { File.Move(file, file + ".ripristinato", true); } catch { } }
            else
            {
                if (!File.Exists(file + ".completo")) File.Copy(file, file + ".completo");
                b["items"] = left;
                Save(file, b);
            }
            Program.Emit("done", new JsonObject { ["ok"] = ok, ["errors"] = err, ["reinstall"] = reinstall, ["kept"] = err > 0 });
            return err == 0 ? 0 : 1;
        }

        /// <summary>Undoes every action by itself (one that fails does not stop the others) and returns what is left to undo.</summary>
        static (int ok, int err, JsonArray left) RollbackItems(JsonObject backup, HashSet<string> known, Action<JsonObject> undo, Action<JsonObject> tell)
        {
            int ok = 0, err = 0;
            var left = new List<JsonNode>();
            foreach (var it in backup["items"].AsArray().Cast<JsonObject>().Reverse())
            {
                var bad = new List<JsonNode>(); var why = new List<string>();
                foreach (JsonObject a in it["actions"].AsArray().Cast<JsonObject>().Reverse())
                {
                    try
                    {
                        if (!known.Contains(Target(a))) throw new Exception("non e una voce del Debloater, ignorata");
                        undo(a);
                    }
                    catch (NotPresentException) { }   // the service is gone: nothing to put back
                    catch (Exception ex) { bad.Insert(0, a.DeepClone()); why.Add(Describe(a) + ": " + ex.Message); }
                }
                var ev = new JsonObject { ["id"] = (string)it["id"], ["ok"] = bad.Count == 0 };
                if (bad.Count == 0) ok++;
                else
                {
                    err++; ev["msg"] = string.Join(" | ", why);
                    left.Insert(0, new JsonObject { ["id"] = (string)it["id"], ["actions"] = new JsonArray(bad.ToArray()) });
                }
                tell(ev);
            }
            return (ok, err, new JsonArray(left.ToArray()));
        }

        // What an action touches, without its values. A backup may only name things that are in the catalog.
        static string Target(JsonObject a) => ((string)a["type"] switch
        {
            "reg" => "reg|" + (string)a["key"] + "|" + (string)a["name"],
            "service" => "service|" + (string)a["name"], "task" => "task|" + (string)a["path"],
            "appx" => "appx|" + (string)a["name"], "powerplan" => "powerplan", _ => "?",
        }).ToLowerInvariant();
        static HashSet<string> CatalogTargets(JsonObject cat) =>
            cat["items"].AsArray().SelectMany(Acts).Select(Target)
                // In the catalog of 1.6.0.0 only: its backups must still work.
                .Append(@"reg|hkcu\software\microsoft\windows\currentversion\explorer\advanced|taskbarda").ToHashSet();

        static void Undo(JsonObject a, JsonArray reinstall)
        {
            var bf = a["before"].AsObject();
            switch ((string)a["type"])
            {
                case "reg":
                    if ((bool)bf["exists"]) RegSet((string)a["key"], (string)a["name"], (string)bf["kind"] ?? "string", bf["value"]);
                    else RegDelete((string)a["key"], (string)a["name"]);
                    break;
                case "service":
                    if (Protected.Service((string)a["name"])) throw new Exception("servizio protetto");
                    SvcSet((string)a["name"], (int)bf["start"], (bool)bf["delayed"]);
                    if ((int)bf["start"] == 2) Run("sc.exe", $"start \"{a["name"]}\"");
                    break;
                case "task": if ((bool)bf["enabled"]) TaskSet((string)a["path"], true); break;
                case "powerplan": if (bf["plan"] != null) { if (!Guid.TryParse((string)bf["plan"], out var g)) throw new Exception("piano non valido"); SetPlan(g.ToString()); } break;
                case "appx":
                    // A removed app cannot be "put back" from a backup: it is reinstalled from the Microsoft Store.
                    reinstall.Add(new JsonObject { ["name"] = (string)a["name"], ["family"] = (string)bf["family"],
                        ["store"] = bf["family"] == null ? null : "ms-windows-store://pdp/?PFN=" + (string)bf["family"] });
                    break;
            }
        }

        /// <summary>Checks of the rollback logic that change nothing in Windows (for "selftest").</summary>
        public static IEnumerable<string> SelfTest(JsonObject cat)
        {
            var reg = cat["items"].AsArray().SelectMany(Acts).Where(a => (string)a["type"] == "reg").Take(3).Select(a => a.DeepClone()).ToArray();
            var fake = new JsonObject { ["type"] = "reg", ["key"] = "HKLM\\SOFTWARE\\OGD-prova", ["name"] = "x", ["before"] = new JsonObject() };
            var backup = new JsonObject { ["items"] = new JsonArray(
                new JsonObject { ["id"] = "due", ["actions"] = new JsonArray(reg[0], reg[1]) },
                new JsonObject { ["id"] = "una", ["actions"] = new JsonArray(reg[2]) },
                new JsonObject { ["id"] = "falsa", ["actions"] = new JsonArray(fake) }) };
            var undone = new List<string>(); string fails = Target(reg[1].AsObject());
            var (ok, err, left) = RollbackItems(backup, CatalogTargets(cat), a => { if (Target(a) == fails) throw new Exception("prova"); undone.Add(Target(a)); }, _ => { });
            if (ok != 1 || err != 2) yield return $"ripristino: attesi 1 riuscito e 2 con errori, trovati {ok} e {err}";
            if (undone.Count != 2 || undone.Contains(Target(fake))) yield return "ripristino: una voce non riuscita ha fermato le altre, o una estranea e stata applicata";
            if (left.Count != 2 || (string)left[0]["id"] != "due" || left[0]["actions"].AsArray().Count != 1 || Target(left[0]["actions"][0].AsObject()) != fails)
                yield return "ripristino: nel backup non resta esattamente cio che non e riuscito";

            // 2.0.1.7: drop-down items.
            var drop = cat["items"].AsArray().Cast<JsonObject>().First(i => i["choices"] is JsonArray);
            string id = (string)drop["id"], second = (string)drop["choices"][1]["id"];
            var bad = new List<string>();
            var one = Resolve(cat, new[] { id + "=" + second }, bad);
            if (bad.Count != 0 || one.Count != 1 || one[0]["actions"].ToJsonString() != drop["choices"][1]["actions"].ToJsonString()) yield return "tendina: la scelta non diventa le sue azioni";
            if (Resolve(cat, new[] { id, id + "=inventata" }, bad).Count != 0 || bad.Count != 1) yield return "tendina: accettata una scelta che non esiste";
            string v2 = drop["choices"][1]["actions"][0]["value"].ToJsonString();
            if (CurrentChoice(drop, a => a["value"].ToJsonString() == v2, _ => true) != second) yield return "tendina: scelta attuale non riconosciuta";
            if (CurrentChoice(drop, _ => false, _ => false) != (string)drop["default"]) yield return "tendina: senza valori non vale quella di Windows";
            if (CurrentChoice(drop, _ => false, _ => true) != null) yield return "tendina: un valore sconosciuto preso per buono";
        }

        public static IEnumerable<JsonObject> ListBackups()
        {
            if (!Directory.Exists(DataDir)) yield break;
            foreach (var f in Directory.GetFiles(DataDir, "backup-*.json").OrderByDescending(f => f))
            {
                JsonObject o = null;
                try
                {
                    var j = JsonNode.Parse(File.ReadAllText(f));
                    o = new JsonObject { ["file"] = f, ["createdUtc"] = (string)j["createdUtc"], ["items"] = j["items"].AsArray().Count,
                                         ["ids"] = new JsonArray(j["items"].AsArray().Select(i => (JsonNode)JsonValue.Create((string)i["id"])).ToArray()) };
                }
                catch { }
                if (o != null) yield return o;
            }
        }

        // ------------------------------------------------------------------ restore point
        static (bool, string) CreateRestorePoint()
        {
            var (code, outp) = PowerShell(
                "$ErrorActionPreference='Stop';" +
                "$k='HKLM:\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\SystemRestore';" +
                "$old=(Get-ItemProperty -Path $k -Name SystemRestorePointCreationFrequency -ErrorAction SilentlyContinue).SystemRestorePointCreationFrequency;" +
                "try { Enable-ComputerRestore -Drive \"$env:SystemDrive\\\";" +
                " New-ItemProperty -Path $k -Name SystemRestorePointCreationFrequency -Value 0 -PropertyType DWord -Force | Out-Null;" +
                " Checkpoint-Computer -Description '#OGD Retro Debloater - prima delle modifiche' -RestorePointType MODIFY_SETTINGS; 'ok' }" +
                " finally { if ($null -eq $old) { Remove-ItemProperty -Path $k -Name SystemRestorePointCreationFrequency -ErrorAction SilentlyContinue } else { Set-ItemProperty -Path $k -Name SystemRestorePointCreationFrequency -Value $old } }", 300);
            return code == 0 ? (true, "Punto di ripristino creato") : (false, "Punto di ripristino NON creato: " + outp.Trim());
        }

        // ------------------------------------------------------------------ process helpers
        static void Save(string file, JsonObject o)
        {
            Directory.CreateDirectory(Path.GetDirectoryName(file));
            File.WriteAllText(file + ".tmp", o.ToJsonString(new JsonSerializerOptions { WriteIndented = true }), new UTF8Encoding(false));
            File.Move(file + ".tmp", file, true);
        }
        /// <summary>PowerShell 5.1 error records arrive as "#&lt; CLIXML" XML: keep only the text, readable.</summary>
        public static string Clean(string s)
        {
            if (string.IsNullOrEmpty(s)) return "";
            if (s.Contains("#< CLIXML"))
            {
                var parts = Regex.Matches(s, "<S S=\"Error\">(.*?)</S>", RegexOptions.Singleline).Select(m => m.Groups[1].Value);
                s = string.Join(" ", parts);
                s = Regex.Replace(s, "_x000D__x000A_|_x000A_|_x000D_", " ").Replace("_x005F_", "_");
                s = System.Net.WebUtility.HtmlDecode(s);
                // Keep the message, drop the "In riga:1 car:193 + ~~~" position lines.
                int cut = Regex.Match(s, "\\s(In riga:|At line:)").Index;
                if (cut > 0) s = s[..cut];
            }
            return Regex.Replace(s, "\\s+", " ").Trim();
        }

        public static (int, string) Run(string exe, string args, int timeoutSec = 120)
        {
            var (c, o, e) = RunSplit(exe, args, timeoutSec);
            return (c, o + e);
        }
        static (int, string, string) RunSplit(string exe, string args, int timeoutSec)
        {
            try
            {
                var psi = new ProcessStartInfo(exe, args) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
                using var p = Process.Start(psi);
                var o = p.StandardOutput.ReadToEndAsync(); var e = p.StandardError.ReadToEndAsync();
                if (!p.WaitForExit(timeoutSec * 1000)) { try { p.Kill(true); } catch { } return (-1, "", "timeout"); }
                p.WaitForExit();
                return (p.ExitCode, o.Result, e.Result);
            }
            catch (Exception ex) { return (-2, "", ex.Message); }
        }
        /// <summary>Windows PowerShell 5.1 (Appx module). Returns stdout only on success; stdout+stderr on failure.
        /// No progress records: with redirected output 5.1 writes them as "#&lt; CLIXML" blocks.</summary>
        public static (int, string) PowerShell(string script, int timeoutSec = 180)
        {
            string ps = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.System), "WindowsPowerShell", "v1.0", "powershell.exe");
            string enc = Convert.ToBase64String(Encoding.Unicode.GetBytes("$ProgressPreference='SilentlyContinue';[Console]::OutputEncoding=[Text.Encoding]::UTF8;" + script));
            var (c, o, e) = RunSplit(ps, "-NoProfile -NonInteractive -ExecutionPolicy Bypass -OutputFormat Text -EncodedCommand " + enc, timeoutSec);
            return c == 0 ? (c, o) : (c, Clean(o + e));
        }
    }
}
