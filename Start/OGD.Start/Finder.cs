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
            string q = Norm(query), n = Norm(name), x = Norm(extra);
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

        public static List<AppEntry> Apps(string q)
        {
            // Uninstallers, manuals and web links are found too, after the programs.
            var hits = AppCatalog.All.Select(a => (a, s: Score(q, a.Name, a.Extra)))
                .Where(t => t.s > 0).OrderBy(t => t.a.Hidden ? 1 : 0).ThenByDescending(t => t.s + Math.Min(Usage.Count(t.a), 40)).ThenBy(t => t.a.Name).Select(t => t.a).ToList();
            return hits.Count > 0 ? hits : AppCatalog.Apps.Where(a => Near(q, a.Name)).ToList();
        }

        public static List<SettingsEntry> Settings(string q) =>
            SettingsCatalog.All().Select(e => (e, s: Score(q, e.Title, e.Page))).Where(t => t.s > 0).OrderByDescending(t => t.s).Select(t => t.e).Take(6).ToList();
    }

    /// <summary>Names of the files in the user's folders. Our own list: it also works with Windows Search turned off.</summary>
    internal static class FileIndex
    {
        const int Limit = 60000;
        static volatile string[] files = Array.Empty<string>();
        static long builtAt = long.MinValue / 2;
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
                    files = list.Distinct(StringComparer.OrdinalIgnoreCase).ToArray();
                    builtAt = Environment.TickCount64;
                }
                catch (Exception ex) { Log.Write("documenti non letti: " + ex.Message); }
                finally { busy = 0; }
            }) { IsBackground = true, Priority = ThreadPriority.BelowNormal }.Start();
        }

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

        public static List<string> Find(string q, int max = 8) => Finder.Norm(q).Length < 2 ? new() :
            files.Select(f => (f, s: Finder.Score(q, Path.GetFileName(f)))).Where(t => t.s > 0).OrderByDescending(t => t.s).ThenBy(t => t.f.Length).Take(max).Select(t => t.f).ToList();
    }

    /// <summary>What was opened from this menu and what was pinned to it.</summary>
    internal static class Usage
    {
        static readonly string UseFile = Path.Combine(Paths.StartData, "uso.json"), PinFile = Path.Combine(Paths.StartData, "fissate.json");
        static readonly Dictionary<string, int> uses = Read<Dictionary<string, int>>(UseFile) ?? new();
        static readonly List<string> pins = Read<List<string>>(PinFile) ?? new();
        // A sensible first list, before the menu knows the user's habits.
        static readonly string[] First = { "microsoft edge", "google chrome", "firefox", "outlook", "posta", "esplora file", "file explorer", "steam", "discord", "spotify", "blocco note", "notepad", "calcolatrice", "calculator", "terminale", "terminal", "foto", "photos", "microsoft store" };

        static T Read<T>(string file) where T : class { try { return File.Exists(file) ? JsonSerializer.Deserialize<T>(File.ReadAllText(file)) : null; } catch { return null; } }
        static void Save(string file, object data) { try { Directory.CreateDirectory(Paths.StartData); File.WriteAllText(file, JsonSerializer.Serialize(data)); } catch (Exception ex) { Log.Write("non salvato " + file + ": " + ex.Message); } }

        public static int Count(AppEntry a) => uses.TryGetValue(a.Id, out int n) ? n : 0;
        public static void Record(AppEntry a) { uses[a.Id] = Count(a) + 1; Save(UseFile, uses); }
        public static bool Pinned(AppEntry a) => pins.Contains(a.Id);
        public static void Pin(AppEntry a, bool on) { pins.Remove(a.Id); if (on) pins.Add(a.Id); Save(PinFile, pins); }
        public static List<AppEntry> Pins() => pins.Select(p => AppCatalog.Apps.FirstOrDefault(a => a.Id == p)).Where(a => a != null).ToList();

        static int Rank(AppEntry a) { int i = Array.FindIndex(First, f => a.Name.StartsWith(f, StringComparison.OrdinalIgnoreCase)); return i < 0 ? 999 : i; }
        public static IEnumerable<AppEntry> Order(IEnumerable<AppEntry> apps) => apps.OrderByDescending(Count).ThenBy(Rank).ThenBy(a => a.Name, StringComparer.CurrentCultureIgnoreCase);
        public static List<AppEntry> Top(int n) => Order(AppCatalog.Apps.Where(a => !Pinned(a))).Take(n).ToList();
    }
}
