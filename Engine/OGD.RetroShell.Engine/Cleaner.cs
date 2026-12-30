// OGD RetroShell - Engine: temporary files cleanup of the #OGD Retro Debloater (2.0.1.12).
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Browsers are never touched: only the fixed folders in Roots() are read, and no browser keeps its profile there.
// If a profile, a password file or a password manager archive is found in them anyway (portable browsers, copies),
// the whole folder that holds it stays. Deleted files cannot be put back by "Ripristina".
using System;
using System.Collections.Generic;

using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using Microsoft.Win32;
using Microsoft.Win32.SafeHandles;

namespace OGD.RetroShell.Engine
{
    internal static class Cleaner
    {
        public sealed class Result { public long Bytes; public int Files, Kept, Browser; public List<string> Notes = new(); }

        /// <summary>The only places that can be cleaned. The catalog names a target, never a path.</summary>
        static readonly Dictionary<string, Func<string[]>> Targets = new(StringComparer.OrdinalIgnoreCase)
        {
            ["temp-utente"] = () => new[] { Local("Temp") },
            ["temp-windows"] = () => new[] { Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "Temp") },
            ["errori"] = () => new[] { Local("CrashDumps"), Local(@"Microsoft\Windows\WER\ReportArchive"), Local(@"Microsoft\Windows\WER\ReportQueue"),
                                       Common(@"Microsoft\Windows\WER\ReportArchive"), Common(@"Microsoft\Windows\WER\ReportQueue") },
        };
        static string Local(string p) => Under(Environment.SpecialFolder.LocalApplicationData, p);
        static string Common(string p) => Under(Environment.SpecialFolder.CommonApplicationData, p);
        static string Under(Environment.SpecialFolder f, string p) { string b = Environment.GetFolderPath(f); return b.Length == 0 ? null : Path.Combine(b, p); }
        public static bool Known(string target) => target != null && Targets.ContainsKey(target);

        // Signs of a browser profile or of a password archive (Chromium, Firefox, KeePass, Password Safe, wallets).
        static readonly HashSet<string> Secrets = new(StringComparer.OrdinalIgnoreCase)
        {
            "Login Data", "Login Data For Account", "Local State", "Web Data", "Cookies", "Bookmarks", "History", "Preferences", "Secure Preferences",
            "logins.json", "logins-backup.json", "logins.db", "key3.db", "key4.db", "cert9.db", "signons.sqlite", "cookies.sqlite", "places.sqlite",
            "formhistory.sqlite", "profiles.ini", "prefs.js", "wallet.dat",
        };
        static readonly string[] SecretExt = { ".kdbx", ".kdb", ".psafe3", ".1pux", ".opvault", ".agilekeychain" };
        public static bool IsSecret(string name) => Secrets.Contains(name) || SecretExt.Any(e => name.EndsWith(e, StringComparison.OrdinalIgnoreCase))
            || name.Contains("password", StringComparison.OrdinalIgnoreCase);

        public static Result Clean(string target, bool dryRun)
        {
            if (!Known(target)) throw new Exception("pulizia sconosciuta: " + target);
            var r = new Result();
            var pending = PendingRenames();
            foreach (var root in Targets[target]().Where(p => p != null).Distinct(StringComparer.OrdinalIgnoreCase)) CleanRoot(root, DateTime.UtcNow.AddHours(-24), dryRun, pending, r);
            return r;
        }

        /// <summary>Every entry of the folder goes entirely or stays entirely: a folder with something recent, in use or private in it is left alone.</summary>
        internal static void CleanRoot(string root, DateTime limit, bool dryRun, IReadOnlyCollection<string> pending, Result r)
        {
            root = Path.TrimEndingDirectorySeparator(Path.GetFullPath(root));
            var info = new DirectoryInfo(root);
            if (!info.Exists) return;
            string real = RealPath(root);
            // Moved elsewhere with a link (e.g. to another disk): we do not know what is there.
            // The link itself is not followed when opened, so it is looked at first.
            if ((info.Attributes & FileAttributes.ReparsePoint) != 0 || real == null || !string.Equals(real, LongPath(root), StringComparison.OrdinalIgnoreCase)) { r.Notes.Add("cartella collegata altrove, non toccata: " + root); return; }
            FileSystemInfo[] top;
            try { top = info.GetFileSystemInfos(); } catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { r.Notes.Add("cartella non leggibile: " + root); return; }
            foreach (var e in top)
            {
                try
                {
                    if (pending.Any(p => p.Equals(e.FullName, StringComparison.OrdinalIgnoreCase) || p.StartsWith(e.FullName + "\\", StringComparison.OrdinalIgnoreCase))) { r.Kept++; continue; }
                    var files = new List<FileInfo>(); var dirs = new List<DirectoryInfo>(); bool secret = false;
                    bool go = Scan(e, limit, files, dirs, ref secret, 0);
                    if (secret) { r.Browser++; continue; }
                    if (!go || files.Any(f => !Free(f.FullName))) { r.Kept++; continue; }
                    if (dryRun) { r.Files += files.Count; r.Bytes += files.Sum(f => f.Length); continue; }
                    foreach (var f in files) { long n = f.Length; if (Delete(f.FullName, real, false)) { r.Files++; r.Bytes += n; } }
                    for (int i = dirs.Count - 1; i >= 0; i--) Delete(dirs[i].FullName, real, true);   // children first; not empty = stays
                    e.Refresh(); if (e.Exists) r.Kept++;
                }
                catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { r.Kept++; }
            }
        }

        /// <summary>False when the entry must stay. Looks at everything even after a "no", because a private file must always be found.</summary>
        static bool Scan(FileSystemInfo e, DateTime limit, List<FileInfo> files, List<DirectoryInfo> dirs, ref bool secret, int depth)
        {
            if (IsSecret(e.Name)) secret = true;
            if ((e.Attributes & FileAttributes.ReparsePoint) != 0 || depth > 60) return false;   // links are never followed nor deleted
            bool old = e.CreationTimeUtc < limit && e.LastWriteTimeUtc < limit;
            if (e is FileInfo f) { files.Add(f); return old; }
            var d = (DirectoryInfo)e; dirs.Add(d);
            foreach (var c in d.GetFileSystemInfos()) { old &= Scan(c, limit, files, dirs, ref secret, depth + 1); if (secret) return false; }
            return old;
        }

        /// <summary>Files that Windows must still move or delete at the next restart (updates waiting for it).</summary>
        static List<string> PendingRenames()
        {
            using var k = RegistryKey.OpenBaseKey(RegistryHive.LocalMachine, RegistryView.Registry64).OpenSubKey(@"SYSTEM\CurrentControlSet\Control\Session Manager");
            return ((k?.GetValue("PendingFileRenameOperations") as string[]) ?? Array.Empty<string>())
                .Select(s => s.TrimStart('*', '!', '1', '2').Replace(@"\??\", "")).Where(s => s.Length > 0).ToList();
        }

        // ------------------------------------------------------------------ Windows
        // Deletes by handle, after checking where the open file really is: a folder swapped with a link meanwhile cannot send us elsewhere.
        const uint DELETE = 0x10000, READ_ATTRIBUTES = 0x80, BACKUP_SEMANTICS = 0x02000000, OPEN_REPARSE_POINT = 0x00200000;
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern SafeFileHandle CreateFileW(string name, uint access, uint share, IntPtr sec, uint mode, uint flags, IntPtr template);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern uint GetFinalPathNameByHandleW(SafeFileHandle h, StringBuilder path, uint size, uint flags);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool SetFileInformationByHandle(SafeFileHandle h, int cls, ref uint flags, int size);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern uint GetLongPathNameW(string path, StringBuilder longPath, uint size);

        static SafeFileHandle Open(string path, uint access, uint share) =>
            CreateFileW(@"\\?\" + path, access, share, IntPtr.Zero, 3, BACKUP_SEMANTICS | OPEN_REPARSE_POINT, IntPtr.Zero);
        static string Final(SafeFileHandle h)
        {
            var sb = new StringBuilder(32768);
            uint n = GetFinalPathNameByHandleW(h, sb, (uint)sb.Capacity, 0);
            if (n == 0 || n >= sb.Capacity) return null;
            string s = sb.ToString();
            return s.StartsWith(@"\\?\UNC\") ? null : s.StartsWith(@"\\?\") ? s[4..] : s;
        }
        static string RealPath(string path) { using var h = Open(path, READ_ATTRIBUTES, 7); return h.IsInvalid ? null : Final(h); }
        static string LongPath(string path) { var sb = new StringBuilder(32768); uint n = GetLongPathNameW(path, sb, (uint)sb.Capacity); return n == 0 || n >= sb.Capacity ? path : sb.ToString(); }
        /// <summary>Nobody has the file open (share mode 0 fails otherwise) and we may delete it.</summary>
        static bool Free(string path) { using var h = Open(path, DELETE | READ_ATTRIBUTES, 0); return !h.IsInvalid; }
        static bool Delete(string path, string realRoot, bool dir)
        {
            using var h = Open(path, DELETE | READ_ATTRIBUTES, 0);
            if (h.IsInvalid) return false;
            string real = Final(h);
            if (real == null || !real.StartsWith(realRoot + "\\", StringComparison.OrdinalIgnoreCase)) return false;
            uint flags = 0x1 | 0x10;   // FILE_DISPOSITION_DELETE | IGNORE_READONLY_ATTRIBUTE
            return SetFileInformationByHandle(h, 21, ref flags, 4);   // FileDispositionInfoEx
        }

        public static string Say(Result r, bool dryRun)
        {
            string s = $"{(dryRun ? "si libererebbero" : "liberati")} {Size(r.Bytes)} ({r.Files} file)";
            if (r.Kept > 0) s += $"; lasciati {r.Kept} elementi recenti o in uso";
            if (r.Browser > 0) s += $"; lasciati {r.Browser} elementi con dati di browser o password";
            return s + (r.Notes.Count > 0 ? "; " + string.Join("; ", r.Notes) : "");
        }
        static string Size(long b) => b >= 1L << 30 ? (b / (double)(1L << 30)).ToString("0.0") + " GB" : (b / (double)(1L << 20)).ToString("0.0") + " MB";

        /// <summary>Works on a sample folder of its own (for "selftest").</summary>
        public static IEnumerable<string> SelfTest()
        {
            string baseDir = Path.Combine(Path.GetTempPath(), "ogd-pulizia-" + Guid.NewGuid().ToString("N")), root = Path.Combine(baseDir, "Temp"), outside = Path.Combine(baseDir, "fuori");
            var errors = new List<string>();
            try
            {
                var old = DateTime.UtcNow.AddDays(-3);
                void Make(string rel, bool aged = true) { string p = Path.Combine(root, rel); Directory.CreateDirectory(Path.GetDirectoryName(p)); File.WriteAllText(p, "prova"); if (aged) { File.SetCreationTimeUtc(p, old); File.SetLastWriteTimeUtc(p, old); } }
                Make("vecchio.tmp"); Make("solalettura.tmp"); File.SetAttributes(Path.Combine(root, "solalettura.tmp"), FileAttributes.ReadOnly);
                Make("nuovo.tmp", false); Make(@"vecchia\a\b.tmp"); Make(@"mista\vecchio.tmp"); Make(@"mista\nuovo.tmp", false);
                Make(@"chrome\Default\Login Data"); Make(@"chrome\Default\cache.tmp"); Make(@"firefox\x\logins.json"); Make(@"firefox\x\key4.db"); Make("archivio.kdbx"); Make("Chrome Passwords.csv");
                Make(@"usata\libera.tmp"); Make(@"usata\aperta.tmp"); Make("in-attesa.tmp");
                Directory.CreateDirectory(outside); File.WriteAllText(Path.Combine(outside, "mio.txt"), "mio"); File.SetCreationTimeUtc(Path.Combine(outside, "mio.txt"), old); File.SetLastWriteTimeUtc(Path.Combine(outside, "mio.txt"), old);
                string link = Path.Combine(root, "collegata"); Debloater.Run("cmd.exe", $"/c mklink /J \"{link}\" \"{outside}\"");
                if (!Directory.Exists(link)) errors.Add("pulizia: collegamento di prova non creato");
                foreach (var d in Directory.GetDirectories(root, "*", SearchOption.AllDirectories).Where(d => !d.StartsWith(link))) { Directory.SetCreationTimeUtc(d, old); Directory.SetLastWriteTimeUtc(d, old); }
                var pending = new[] { Path.Combine(root, "in-attesa.tmp") };
                string[] Left() => Directory.GetFiles(root, "*", SearchOption.AllDirectories).Select(f => Path.GetRelativePath(root, f)).Where(f => !f.StartsWith("collegata")).OrderBy(f => f, StringComparer.Ordinal).ToArray();
                int before = Left().Length;
                using (File.Open(Path.Combine(root, @"usata\aperta.tmp"), FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                {
                    var limit = DateTime.UtcNow.AddHours(-24);
                    var dry = new Result(); CleanRoot(root, limit, true, pending, dry);
                    if (Left().Length != before || dry.Files != 3) errors.Add($"pulizia: la prova a vuoto ha cancellato o contato male ({dry.Files})");
                    var r = new Result(); CleanRoot(root, limit, false, pending, r);
                    var want = new[] { "nuovo.tmp", @"mista\vecchio.tmp", @"mista\nuovo.tmp", @"chrome\Default\Login Data", @"chrome\Default\cache.tmp", @"firefox\x\logins.json", @"firefox\x\key4.db",
                                       "archivio.kdbx", "Chrome Passwords.csv", @"usata\libera.tmp", @"usata\aperta.tmp", "in-attesa.tmp" }.OrderBy(f => f, StringComparer.Ordinal).ToArray();
                    if (!Left().SequenceEqual(want)) errors.Add("pulizia: rimasti " + string.Join(", ", Left()));
                    if (r.Files != 3 || r.Browser != 4 || Directory.Exists(Path.Combine(root, "vecchia"))) errors.Add($"pulizia: conti sbagliati, file {r.Files}, browser {r.Browser}");
                    if (!File.Exists(Path.Combine(outside, "mio.txt"))) errors.Add("pulizia: seguito un collegamento fuori dalla cartella");
                    var linked = new Result(); CleanRoot(link, limit, false, pending, linked);
                    if (linked.Notes.Count != 1 || !File.Exists(Path.Combine(outside, "mio.txt"))) errors.Add("pulizia: accettata una cartella collegata altrove");
                }
                if (Directory.Exists(link)) Directory.Delete(link);   // the link only
                foreach (var t in Targets) foreach (var p in t.Value()) if (p != null && (p.Split('\\').Length < 4 && t.Key != "temp-windows" || p.Contains("User Data") || p.Contains("Profiles"))) errors.Add("pulizia: cartella troppo ampia " + p);
            }
            catch (Exception ex) { errors.Add("pulizia: " + ex.Message); }
            finally { try { Directory.Delete(baseDir, true); } catch { } }
            return errors;
        }
    }
}
