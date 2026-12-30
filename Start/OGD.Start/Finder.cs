// OGD Modern Retro Theme - OGD Start: search (programs, settings, documents) and the most used programs.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using System.Threading;

namespace OGD.Start
{
    internal static class Finder
    {
        /// <summary>Lower case, no accents, punctuation as spaces: "Attività" and "attivita" are the same word.</summary>
        public static string Norm(string s)
        {
            if (string.IsNullOrEmpty(s)) return "";
            var sb = new StringBuilder(s.Length);
            foreach (char c in s.Normalize(NormalizationForm.FormD))
            {
                if (CharUnicodeInfo.GetUnicodeCategory(c) == UnicodeCategory.NonSpacingMark) continue;
                sb.Append(char.IsLetterOrDigit(c) || c is '+' or '#' ? char.ToLowerInvariant(c) : ' ');
            }
            return string.Join(' ', sb.ToString().Split(' ', StringSplitOptions.RemoveEmptyEntries));
        }

        /// <summary>0 = no match, higher = better. Every word typed must be found, in any order.</summary>
        public static int Score(string query, string name, string extra = "")
        {
            return ScoreNorm(Norm(query), Norm(name), Norm(extra));
        }

        /// <summary>The same, for texts already normalized (the file list is long: done once, not at every key).</summary>
        public static int ScoreNorm(string q, string n, string x = "")
        {
            if (q.Length == 0) return 0;
            if (n == q) return 1000;
            if (n.StartsWith(q)) return 900 - Math.Min(n.Length, 99);
            var words = n.Split(' ');
            if (q.Length > 1 && !q.Contains(' ') && string.Concat(words.Select(w => w[..Math.Min(1, w.Length)])).StartsWith(q)) return 600;   // vsc
            if (n.Replace(" ", "").Contains(q.Replace(" ", ""))) return n.Contains(" " + q) ? 700 : 400;
            int total = 0;
            var other = x.Split(' ', StringSplitOptions.RemoveEmptyEntries);
            foreach (var t in q.Split(' '))
            {
                if (words.Any(w => w.StartsWith(t))) total += 300;
                else if (n.Contains(t)) total += 150;
                else if (other.Any(w => w.StartsWith(t))) total += 120;
                else if (t.Length > 2 && x.Contains(t)) total += 60;
                else return 0;
            }
            return total / q.Split(' ').Length;
        }

        /// <summary>One wrong, missing or extra letter ("discrod", "blendr"). Used only when nothing else matches.</summary>
        public static bool Near(string query, string name)
        {
            string q = Norm(query);
            return q.Length >= 4 && Norm(name).Split(' ').Any(w => Distance(q, w) <= (q.Length >= 7 ? 2 : 1) || (w.Length > q.Length && Distance(q, w[..q.Length]) <= 1));
        }

        static int Distance(string a, string b)
        {
            if (Math.Abs(a.Length - b.Length) > 2) return 9;
            var d = new int[a.Length + 1, b.Length + 1];
            for (int i = 0; i <= a.Length; i++) d[i, 0] = i;
            for (int j = 0; j <= b.Length; j++) d[0, j] = j;
            for (int i = 1; i <= a.Length; i++)
                for (int j = 1; j <= b.Length; j++)
                {
                    d[i, j] = Math.Min(Math.Min(d[i - 1, j] + 1, d[i, j - 1] + 1), d[i - 1, j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1));
                    if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) d[i, j] = Math.Min(d[i, j], d[i - 2, j - 2] + 1);
                }
            return d[a.Length, b.Length];
        }

        public static List<AppEntry> Apps(string q) => ScoredApps(q).Select(t => t.a).ToList();

        public static List<(AppEntry a, int s)> ScoredApps(string q)
        {
            // Uninstallers, manuals and web links are found too, after the programs.
            var hits = AppCatalog.All.Select(a => (a, s: Score(q, a.Name, a.Extra))).Where(t => t.s > 0).ToList();
            // 2.0.1.11: with a program that really has this name, those that only contain the letters somewhere are noise.
            if (hits.Any(t => t.s >= 600)) hits.RemoveAll(t => t.s < 150);
            if (hits.Count > 0)
                return hits.Select(t => (t.a, s: t.s + Math.Min(Usage.Count(t.a) * 3, 90))).OrderBy(t => t.a.Hidden ? 1 : 0).ThenByDescending(t => t.s).ThenBy(t => t.a.Name).ToList();
            var near = AppCatalog.Apps.Where(a => Near(q, a.Name)).Select(a => (a, 200)).ToList();
            if (near.Count > 0) return near;
            // Last: the name of a category ("giochi"). As one more name of every program it filled the results.
            string n = Norm(q);
            return n.Length < 4 ? new() : AppCatalog.Apps.Where(a => Norm(Categories.Title(a.Category)).StartsWith(n)).Select(a => (a, 100)).ToList();
        }

        public static List<SettingsEntry> Settings(string q) => ScoredSettings(q).Select(t => t.e).ToList();

        /// <summary>Our list of pages and the classic Control Panel tasks. The words Windows gives to a task count less than titles.</summary>
        public static List<(SettingsEntry e, int s)> ScoredSettings(string q, int max = 6)
        {
            string n = Norm(q);
            if (n.Length < 2) return new();
            return SettingsCatalog.All().Select(e => (e, s: Score(q, e.Title, e.Page) + 5))
                .Concat(ClassicTasks.List.Select(e => (e, s: TaskScore(n, e))))
                .Where(t => t.s > 5).OrderByDescending(t => t.s).DistinctBy(t => Norm(t.e.Title)).Take(max).ToList();
        }
        static int TaskScore(string q, SettingsEntry e)
        {
            int s = ScoreNorm(q, Norm(e.Title));
            if (s > 0) return s;
            // Whole words here, or their beginning from four letters on: the lists of Windows are long and generous.
            var words = Norm(e.Title + " " + e.Words).Split(' ');
            return q.Length >= 3 && q.Split(' ').All(t => words.Any(w => w == t || (t.Length >= 4 && w.StartsWith(t)))) ? 110 : 0;
        }

        internal sealed record Direct(string Title, string File, string Args, bool Exact);

        /// <summary>What Win+R would open: a path, an address, a command with its arguments.</summary>
        public static Direct Command(string text)
        {
            string q = Environment.ExpandEnvironmentVariables(text.Trim());
            if (q.Length < 2) return null;
            try
            {
                string path = q.Trim('"');
                if (path.Length >= 2 && (path[1] == ':' || path.StartsWith(@"\\")) && !path.StartsWith("::"))
                {
                    if (path.Length == 2) path += "\\";
                    // Only local paths are looked at while typing: a server that does not answer would stop the menu.
                    return path.StartsWith(@"\\") ? new Direct(path, path, "", false) : File.Exists(path) || Directory.Exists(path) ? new Direct(path, path, "", true) : null;
                }
                foreach (var p in new[] { "http://", "https://", "ms-settings:", "shell:" })
                    if (q.StartsWith(p, StringComparison.OrdinalIgnoreCase) && q.Length > p.Length) return new Direct(q, q, "", true);
                int sp = q.IndexOf(' ');
                string cmd = sp < 0 ? q : q[..sp], args = sp < 0 ? "" : q[(sp + 1)..];
                if (cmd.Length < 2 || cmd.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0) return null;
                foreach (var dir in new[] { Environment.SystemDirectory, Environment.GetFolderPath(Environment.SpecialFolder.Windows) })
                    foreach (var ext in new[] { "", ".exe", ".msc", ".cpl" })
                    {
                        string f = Path.Combine(dir, cmd + ext);
                        if (Path.GetExtension(f).ToLowerInvariant() is ".exe" or ".msc" or ".cpl" && File.Exists(f)) return new Direct(q, f, args, false);
                    }
            }
            catch { }
            return null;
        }
    }

    /// <summary>Names of the files in the user's folders. Our own list: it also works with Windows Search turned off.</summary>
    internal static class FileIndex
    {
        const int Limit = 60000;
        const int DriveLimit = 30000, DriveDepth = 3;
        // Path and normalized name, side by side.
        static volatile (string path, string name)[] files = Array.Empty<(string, string)>();
        static List<string> drives = new();
        static long builtAt = long.MinValue / 2, drivesAt = long.MinValue / 2;
        static int busy;

        public static void Refresh()
        {
            if (Environment.TickCount64 - builtAt < 10 * 60 * 1000 || Interlocked.Exchange(ref busy, 1) == 1) return;
            new Thread(() =>
            {
                try
                {
                    var list = new List<string>();
                    string home = Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
                    var dirs = new[] { Environment.SpecialFolder.DesktopDirectory, Environment.SpecialFolder.MyDocuments, Environment.SpecialFolder.MyPictures, Environment.SpecialFolder.MyMusic, Environment.SpecialFolder.MyVideos }
                        .Select(Environment.GetFolderPath).Append(Path.Combine(home, "Downloads")).Where(d => d.Length > 0 && Directory.Exists(d)).Distinct(StringComparer.OrdinalIgnoreCase);
                    var opt = new EnumerationOptions { IgnoreInaccessible = true, AttributesToSkip = FileAttributes.Hidden | FileAttributes.System | FileAttributes.ReparsePoint };
                    foreach (var d in dirs) Walk(d, 0, opt, list);
                    Publish(list);   // the user's own folders first, the rest when it is ready
                    // 2.0.1.11: the first levels of every fixed drive, once an hour. Not on a slow PC.
                    if (DriveBars.SlowPc()) drives = new();
                    else if (Environment.TickCount64 - drivesAt > 60 * 60 * 1000) { drives = Drives(home, opt); drivesAt = Environment.TickCount64; }
                    if (drives.Count > 0) { list.AddRange(drives); Publish(list); }
                    builtAt = Environment.TickCount64;
                }
                catch (Exception ex) { Log.Write("documenti non letti: " + ex.Message); }
                finally { busy = 0; }
            }) { IsBackground = true, Priority = ThreadPriority.BelowNormal }.Start();
        }

        static void Publish(List<string> list) => files = list.Distinct(StringComparer.OrdinalIgnoreCase).Select(f => (f, Finder.Norm(Path.GetFileName(f)))).ToArray();

        /// <summary>Level by level, so that one full drive does not use up the places of the others.</summary>
        static List<string> Drives(string home, EnumerationOptions opt)
        {
            var list = new List<string>();
            string users = Path.GetDirectoryName(home) ?? "";
            var next = DriveInfo.GetDrives().Where(d => { try { return d.DriveType == DriveType.Fixed && d.IsReady; } catch { return false; } }).Select(d => d.RootDirectory.FullName).ToList();
            for (int depth = 1; depth <= DriveDepth && next.Count > 0; depth++)
            {
                var now = next; next = new();
                foreach (var dir in now)
                {
                    try
                    {
                        foreach (var f in Directory.EnumerateFiles(dir, "*", opt)) { if (list.Count >= DriveLimit) return list; if (!f.EndsWith(".lnk", StringComparison.OrdinalIgnoreCase)) list.Add(f); }
                        foreach (var d in Directory.EnumerateDirectories(dir, "*", opt))
                        {
                            if (list.Count >= DriveLimit) return list;
                            string n = Path.GetFileName(d);
                            if (n.StartsWith('.') || n.StartsWith('$') || d.Equals(users, StringComparison.OrdinalIgnoreCase) || Skip.Contains(n)) continue;
                            list.Add(d); next.Add(d);
                        }
                    }
                    catch { }   // a drive taken away in the meantime
                }
            }
            return list;
        }
        static readonly HashSet<string> Skip = new(StringComparer.OrdinalIgnoreCase) { "Windows", "Windows.old", "Program Files", "Program Files (x86)", "ProgramData", "Recovery", "PerfLogs", "System Volume Information", "WindowsApps", "node_modules", "bin", "obj" };

        static void Walk(string dir, int depth, EnumerationOptions opt, List<string> list)
        {
            foreach (var f in Directory.EnumerateFiles(dir, "*", opt)) { if (list.Count >= Limit) return; if (!f.EndsWith(".lnk", StringComparison.OrdinalIgnoreCase)) list.Add(f); }
            if (depth >= 6) return;
            foreach (var d in Directory.EnumerateDirectories(dir, "*", opt))
            {
                if (list.Count >= Limit) return;
                string n = Path.GetFileName(d);
                if (n.StartsWith('.') || n is "node_modules" or "bin" or "obj") continue;
                list.Add(d);
                Walk(d, depth + 1, opt, list);
            }
        }

        public static List<string> Find(string q, int max = 8) => Scored(q, max).Select(t => t.f).ToList();
        public static List<(string f, int s)> Scored(string q, int max = 8)
        {
            string n = Finder.Norm(q);
            return n.Length < 2 ? new() : files.Select(f => (f: f.path, s: Finder.ScoreNorm(n, f.name))).Where(t => t.s > 0).OrderByDescending(t => t.s).ThenBy(t => t.f.Length).Take(max).ToList();
        }
    }

    /// <summary>What was opened from this menu and what was pinned to it.</summary>
    internal static class Usage
    {
        static readonly string UseFile = Path.Combine(Paths.StartData, "uso.json"), PinFile = Path.Combine(Paths.StartData, "fissate.json");
        static readonly Dictionary<string, int> uses = Read<Dictionary<string, int>>(UseFile) ?? new();
        static readonly List<string> pins = Read<List<string>>(PinFile) ?? new();
        // A sensible first list, before the menu knows the user's habits.
        static readonly string[] First = { "microsoft edge", "google chrome", "firefox", "outlook", "posta", "esplora file", "file explorer", "steam", "discord", "spotify", "blocco note", "notepad", "calcolatrice", "calculator", "terminale", "terminal", "foto", "photos", "microsoft store" };

        // 2.0.1.12: the order given by hand to each section (and to the sections themselves), the size of the tiles, when a program was first seen.
        public const string PinKey = "#fissate", SectionKey = "#sezioni";
        static readonly string OrderFile = Path.Combine(Paths.StartData, "ordine.json"), SizeFile = Path.Combine(Paths.StartData, "riquadri.json"), SeenFile = Path.Combine(Paths.StartData, "visti.json");
        static readonly Dictionary<string, List<string>> orders = Read<Dictionary<string, List<string>>>(OrderFile) ?? new();
        static readonly Dictionary<string, string> sizes = Read<Dictionary<string, string>>(SizeFile) ?? new();
        static Dictionary<string, long> seen = Read<Dictionary<string, long>>(SeenFile);

        public static bool HasOrder(string key) => orders.ContainsKey(key);
        public static void SetOrder(string key, IEnumerable<string> ids) { if (ids == null) orders.Remove(key); else orders[key] = ids.ToList(); Save(OrderFile, orders); }
        static int Place(string key, string id) { int i = orders.TryGetValue(key, out var l) ? l.IndexOf(id) : -1; return i < 0 ? int.MaxValue : i; }
        /// <summary>The programs of a section: first as the user put them, then the others by use.</summary>
        public static List<AppEntry> In(string key, IEnumerable<AppEntry> apps) => Order(apps).OrderBy(a => Place(key, a.Id)).ToList();
        public static IEnumerable<string> Sections() => Categories.Keys.OrderBy(k => Place(SectionKey, k));

        public static string TileSize(string skin, AppEntry a) => sizes.TryGetValue(skin + "|" + a.Id, out var s) ? s : null;
        public static void SetTileSize(string skin, AppEntry a, string size) { sizes[skin + "|" + a.Id] = size; Save(SizeFile, sizes); }

        /// <summary>Called with the full list: what was not there before is new. The first time everything is already known.</summary>
        public static void Seen(List<AppEntry> apps)
        {
            if (apps.Count == 0) return;
            bool first = seen == null; var now = first ? new() : new Dictionary<string, long>(seen); long t = first ? 0 : DateTimeOffset.UtcNow.ToUnixTimeSeconds();
            bool changed = false;
            foreach (var a in apps) if (now.TryAdd(a.Id, t)) changed = true;
            if (!changed) return;
            seen = now; Save(SeenFile, now);
        }
        /// <summary>Installed in the last week and not opened from here yet, the newest first.</summary>
        public static List<AppEntry> Recent(int n)
        {
            var s = seen; if (s == null) return new();
            long week = DateTimeOffset.UtcNow.AddDays(-7).ToUnixTimeSeconds();
            return AppCatalog.Apps.Where(a => s.TryGetValue(a.Id, out long t) && t > week && Count(a) == 0).OrderByDescending(a => s[a.Id]).Take(n).ToList();
        }

        static T Read<T>(string file) where T : class { try { return File.Exists(file) ? JsonSerializer.Deserialize<T>(File.ReadAllText(file)) : null; } catch { return null; } }
        static void Save(string file, object data) { try { Directory.CreateDirectory(Paths.StartData); File.WriteAllText(file, JsonSerializer.Serialize(data)); } catch (Exception ex) { Log.Write("non salvato " + file + ": " + ex.Message); } }

        public static int Count(AppEntry a) => uses.TryGetValue(a.Id, out int n) ? n : 0;
        public static void Record(AppEntry a) { uses[a.Id] = Count(a) + 1; Save(UseFile, uses); }
        public static bool Pinned(AppEntry a) => pins.Contains(a.Id);
        public static void Pin(AppEntry a, bool on) { pins.Remove(a.Id); if (on) pins.Add(a.Id); Save(PinFile, pins); }
        /// <summary>The pinned ones in a new order; those of programs not in the list now are kept at the end.</summary>
        public static void SetPins(List<AppEntry> apps) { var ids = apps.Select(a => a.Id).ToList(); ids.AddRange(pins.Where(p => !ids.Contains(p)).ToList()); pins.Clear(); pins.AddRange(ids); Save(PinFile, pins); }
        public static List<AppEntry> Pins() => pins.Select(p => AppCatalog.Apps.FirstOrDefault(a => a.Id == p)).Where(a => a != null).ToList();

        static int Rank(AppEntry a) { int i = Array.FindIndex(First, f => a.Name.StartsWith(f, StringComparison.OrdinalIgnoreCase)); return i < 0 ? 999 : i; }
        public static IEnumerable<AppEntry> Order(IEnumerable<AppEntry> apps) => apps.OrderByDescending(Count).ThenBy(Rank).ThenBy(a => a.Name, StringComparer.CurrentCultureIgnoreCase);
        public static List<AppEntry> Top(int n) => Order(AppCatalog.Apps.Where(a => !Pinned(a))).Take(n).ToList();
    }
}
