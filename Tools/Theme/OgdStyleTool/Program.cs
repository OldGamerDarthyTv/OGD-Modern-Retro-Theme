// OGD RetroShell - OgdStyleTool
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Reads and rewrites the resources of a visual style file (.msstyles) with the documented Windows
// resource functions (LoadLibraryEx as data file, EnumResource*, BeginUpdateResource/UpdateResource).
// Phase 1 of the experimental "OGD Retro 8/10" theme (Docs\PROGETTO-TEMA-PIATTO-SPERIMENTALE.md):
//   info      <file.msstyles>                         resource types and counts
//   estrai    <file.msstyles> <folder>                every resource to a file + indice.json
//   ricostruisci <base.msstyles> <folder> <out.msstyles>  copy of base with every resource of the folder written back
//   confronta <a.msstyles> <b.msstyles>               resources byte for byte (exit 0 = identical)
// Phase 2 (Catalog.cs):
//   catalogo  <file.msstyles> <folder> [<SDK um folder>] class/part/state/property catalog + image preview
// Phase 3 (Recipe.cs):
//   ricetta   <base.msstyles> <recipe.json> <out.msstyles> [--accento auto|#RRGGBB]  apply one of our recipes
// It never writes to C:\Windows. Extracted Microsoft resources are for local study only: never publish them.

using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.Json;

namespace OGD.RetroShell.StyleTool;

internal sealed record ResId(ushort? Id, string Name)
{
    public static ResId From(IntPtr p) => ((long)p >> 16) == 0 ? new ResId((ushort)(long)p, null) : new ResId(null, Marshal.PtrToStringUni(p));
    public static ResId Parse(string s) => s.StartsWith('#') && ushort.TryParse(s.AsSpan(1), out var n) ? new ResId(n, null) : new ResId(null, s);
    public override string ToString() => Id.HasValue ? "#" + Id.Value : Name;
    // For the API: an integer resource id or a pinned string (freed by the caller).
    public IntPtr ToPtr(List<IntPtr> toFree)
    {
        if (Id.HasValue) return (IntPtr)Id.Value;
        var p = Marshal.StringToHGlobalUni(Name);
        toFree.Add(p);
        return p;
    }
}

internal sealed record ResEntry(ResId Type, ResId Name, ushort Lang, byte[] Data);

internal static class Native
{
    public delegate bool EnumTypeProc(IntPtr module, IntPtr type, IntPtr param);
    public delegate bool EnumNameProc(IntPtr module, IntPtr type, IntPtr name, IntPtr param);
    public delegate bool EnumLangProc(IntPtr module, IntPtr type, IntPtr name, ushort lang, IntPtr param);

    public const uint LoadAsDataFile = 0x00000002 | 0x00000020;  // LOAD_LIBRARY_AS_DATAFILE | AS_IMAGE_RESOURCE

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr LoadLibraryExW(string file, IntPtr reserved, uint flags);
    [DllImport("kernel32.dll", SetLastError = true)] public static extern bool FreeLibrary(IntPtr module);
    // RESOURCE_ENUM_LN: only the file itself, not its language satellite (it-IT\aero.msstyles.mui).
    public const uint EnumLnOnly = 0x0001;
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool EnumResourceTypesExW(IntPtr module, EnumTypeProc proc, IntPtr param, uint flags, ushort lang);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool EnumResourceNamesExW(IntPtr module, IntPtr type, EnumNameProc proc, IntPtr param, uint flags, ushort lang);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool EnumResourceLanguagesExW(IntPtr module, IntPtr type, IntPtr name, EnumLangProc proc, IntPtr param, uint flags, ushort lang);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr FindResourceExW(IntPtr module, IntPtr type, IntPtr name, ushort lang);
    [DllImport("kernel32.dll", SetLastError = true)] public static extern IntPtr LoadResource(IntPtr module, IntPtr info);
    [DllImport("kernel32.dll", SetLastError = true)] public static extern IntPtr LockResource(IntPtr data);
    [DllImport("kernel32.dll", SetLastError = true)] public static extern uint SizeofResource(IntPtr module, IntPtr info);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr BeginUpdateResourceW(string file, bool deleteExisting);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool UpdateResourceW(IntPtr update, IntPtr type, IntPtr name, ushort lang, byte[] data, uint size);
    [DllImport("kernel32.dll", SetLastError = true)] public static extern bool EndUpdateResourceW(IntPtr update, bool discard);
}

internal static class Styles
{
    public static List<ResEntry> Read(string file)
    {
        var module = Native.LoadLibraryExW(Path.GetFullPath(file), IntPtr.Zero, Native.LoadAsDataFile);
        if (module == IntPtr.Zero) throw new IOException($"impossibile aprire {file} (errore {Marshal.GetLastWin32Error()})");
        var list = new List<ResEntry>();
        try
        {
            var types = new List<ResId>();
            Native.EnumResourceTypesExW(module, (m, t, p) => { types.Add(ResId.From(t)); return true; }, IntPtr.Zero, Native.EnumLnOnly, 0);
            foreach (var type in types)
            {
                var free = new List<IntPtr>();
                try
                {
                    var tp = type.ToPtr(free);
                    var names = new List<ResId>();
                    Native.EnumResourceNamesExW(module, tp, (m, t, n, p) => { names.Add(ResId.From(n)); return true; }, IntPtr.Zero, Native.EnumLnOnly, 0);
                    foreach (var name in names)
                    {
                        var np = name.ToPtr(free);
                        var langs = new List<ushort>();
                        Native.EnumResourceLanguagesExW(module, tp, np, (m, t, n, l, p) => { langs.Add(l); return true; }, IntPtr.Zero, Native.EnumLnOnly, 0);
                        foreach (var lang in langs)
                        {
                            var info = Native.FindResourceExW(module, tp, np, lang);
                            if (info == IntPtr.Zero) throw new IOException($"risorsa {type}/{name}/{lang} non trovata");
                            var size = Native.SizeofResource(module, info);
                            var data = new byte[size];
                            if (size > 0) Marshal.Copy(Native.LockResource(Native.LoadResource(module, info)), data, 0, (int)size);
                            list.Add(new ResEntry(type, name, lang, data));
                        }
                    }
                }
                finally { free.ForEach(Marshal.FreeHGlobal); }
            }
        }
        finally { Native.FreeLibrary(module); }
        return list;
    }

    public static string Key(ResEntry e) => $"{e.Type}/{e.Name}/{e.Lang}";

    static string Safe(string s) => string.Concat(s.Select(c => Path.GetInvalidFileNameChars().Contains(c) || c == '#' ? '_' : c));

    public static string FileName(ResEntry e)
    {
        var ext = e.Data.Length >= 8 && e.Data[0] == 0x89 && e.Data[1] == (byte)'P' && e.Data[2] == (byte)'N' && e.Data[3] == (byte)'G' ? ".png" : ".bin";
        return Path.Combine(Safe(e.Type.ToString()), $"{Safe(e.Name.ToString())}_{e.Lang}{ext}");
    }
}

internal sealed class IndexEntry
{
    public string Type { get; set; }
    public string Name { get; set; }
    public ushort Lang { get; set; }
    public string File { get; set; }
    public int Size { get; set; }
}

// 1.7.3.0: Windows reads a 16-byte trailer at the end of a .msstyles (magic 0x84692426, offset of the
// 128-byte signature, file size) before it verifies the signature. UpdateResource rewrites the file without
// that trailer, so a style we build is refused before verification. The Windhawk "UXTheme hook" mod (and
// SecureUxTheme) make the verification succeed, but only for a file that has the trailer: we append one with
// a placeholder signature (the 128 bytes before it), the same layout SecureUxTheme's ThemeTool writes
// (format reimplemented here, no code copied). Never applied to files in the Windows folder.
internal static class ThemeSignature
{
    const uint Magic = 0x84692426;
    const int SigSize = 128;

    public static bool Has(string path)
    {
        using var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        if (f.Length < 16 + SigSize) return false;
        f.Seek(-16, SeekOrigin.End);
        var b = new byte[16];
        f.ReadExactly(b);
        return BitConverter.ToUInt32(b, 0) == Magic && BitConverter.ToUInt64(b, 8) == (ulong)f.Length;
    }

    // true = trailer appended, false = it was already there.
    public static bool Ensure(string path)
    {
        if (Has(path)) return false;
        using var f = new FileStream(path, FileMode.Open, FileAccess.ReadWrite, FileShare.None);
        long size = f.Length;
        f.Seek(0, SeekOrigin.End);
        var t = new byte[16];
        BitConverter.GetBytes(Magic).CopyTo(t, 0);
        BitConverter.GetBytes((uint)SigSize).CopyTo(t, 4);
        BitConverter.GetBytes((ulong)(size + 16)).CopyTo(t, 8);
        f.Write(t);
        return true;
    }
}

internal static class Program
{
    static int Main(string[] args)
    {
        Console.OutputEncoding = Encoding.UTF8;
        try
        {
            switch (args.FirstOrDefault()?.ToLowerInvariant())
            {
                case "info" when args.Length == 2: return Info(args[1]);
                case "estrai" when args.Length == 3: return Extract(args[1], args[2]);
                case "ricostruisci" when args.Length == 4: return Rebuild(args[1], args[2], args[3]);
                case "confronta" when args.Length == 3: return Compare(args[1], args[2]);
                case "firma" when args.Length == 2:
                    RefuseWindowsFolder(args[1]);
                    Console.WriteLine(ThemeSignature.Ensure(args[1]) ? "coda della firma aggiunta: " + args[1] : "coda della firma gia presente: " + args[1]);
                    return 0;
                case "ricetta" when args.Length == 4 || (args.Length == 6 && args[4] == "--accento"):
                    return Recipe.Run(args[1], args[2], args[3], args.Length == 6 ? args[5] : null);
                case "ricetta-numerica" when args.Length == 3: return Recipe.ToNumeric(args[1], args[2]);
                case "catalogo" when args.Length is 3 or 4:
                    RefuseWindowsFolder(args[2]);
                    return Catalog.Run(args[1], args[2], args.Length == 4 ? args[3] : null);
                default:
                    Console.WriteLine("OgdStyleTool - #OGD Productions (GPL-3.0-or-later)");
                    Console.WriteLine("  info <file.msstyles>");
                    Console.WriteLine("  estrai <file.msstyles> <cartella>");
                    Console.WriteLine("  ricostruisci <base.msstyles> <cartella> <uscita.msstyles>");
                    Console.WriteLine("  confronta <a.msstyles> <b.msstyles>");
                    Console.WriteLine("  firma <file.msstyles>   (aggiunge la coda della firma, se manca)");
                    Console.WriteLine("  catalogo <file.msstyles> <cartella> [<cartella um dell'SDK>]");
                    Console.WriteLine("  ricetta <base.msstyles> <ricetta.json> <uscita.msstyles> [--accento auto|#RRGGBB]");
                    Console.WriteLine("  ricetta-numerica <ricetta.json> <uscita.json>");
                    return 2;
            }
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine("ERRORE: " + ex.Message);
            return 1;
        }
    }

    static void RefuseWindowsFolder(string path)
    {
        var full = Path.GetFullPath(path);
        var win = Environment.GetFolderPath(Environment.SpecialFolder.Windows);
        if (full.StartsWith(win + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
            throw new InvalidOperationException("non scrivo mai nella cartella di Windows: " + full);
    }

    static int Info(string file)
    {
        var all = Styles.Read(file);
        Console.WriteLine($"{file}: {all.Count} risorse, {all.Sum(e => (long)e.Data.Length):N0} byte");
        foreach (var g in all.GroupBy(e => e.Type.ToString()).OrderBy(g => g.Key, StringComparer.Ordinal))
        {
            var png = g.Count(e => Styles.FileName(e).EndsWith(".png"));
            Console.WriteLine($"  {g.Key,-22} {g.Count(),5} risorse  {g.Sum(e => (long)e.Data.Length),12:N0} byte{(png > 0 ? $"  ({png} PNG)" : "")}");
        }
        return 0;
    }

    static int Extract(string file, string folder)
    {
        RefuseWindowsFolder(folder);
        var all = Styles.Read(file);
        Directory.CreateDirectory(folder);
        var index = new List<IndexEntry>();
        foreach (var e in all)
        {
            var rel = Styles.FileName(e);
            var path = Path.Combine(folder, rel);
            Directory.CreateDirectory(Path.GetDirectoryName(path));
            File.WriteAllBytes(path, e.Data);
            index.Add(new IndexEntry { Type = e.Type.ToString(), Name = e.Name.ToString(), Lang = e.Lang, File = rel, Size = e.Data.Length });
        }
        File.WriteAllText(Path.Combine(folder, "indice.json"), JsonSerializer.Serialize(index, new JsonSerializerOptions { WriteIndented = true }));
        Console.WriteLine($"estratte {all.Count} risorse in {folder}");
        return 0;
    }

    static int Rebuild(string baseFile, string folder, string output)
    {
        RefuseWindowsFolder(output);
        var index = JsonSerializer.Deserialize<List<IndexEntry>>(File.ReadAllText(Path.Combine(folder, "indice.json")));
        File.Copy(baseFile, output, overwrite: true);
        File.SetAttributes(output, FileAttributes.Normal);
        var update = Native.BeginUpdateResourceW(Path.GetFullPath(output), false);
        if (update == IntPtr.Zero) throw new IOException($"BeginUpdateResource fallito ({Marshal.GetLastWin32Error()})");
        var ok = false;
        try
        {
            foreach (var e in index)
            {
                var data = File.ReadAllBytes(Path.Combine(folder, e.File));
                var free = new List<IntPtr>();
                try
                {
                    if (!Native.UpdateResourceW(update, ResId.Parse(e.Type).ToPtr(free), ResId.Parse(e.Name).ToPtr(free), e.Lang, data, (uint)data.Length))
                        throw new IOException($"UpdateResource fallito su {e.Type}/{e.Name}/{e.Lang} ({Marshal.GetLastWin32Error()})");
                }
                finally { free.ForEach(Marshal.FreeHGlobal); }
            }
            ok = true;
        }
        finally
        {
            if (!Native.EndUpdateResourceW(update, !ok) && ok) throw new IOException($"EndUpdateResource fallito ({Marshal.GetLastWin32Error()})");
        }
        ThemeSignature.Ensure(output);
        Console.WriteLine($"scritto {output} ({new FileInfo(output).Length:N0} byte, {index.Count} risorse)");
        return 0;
    }

    static int Compare(string a, string b)
    {
        var ra = Styles.Read(a).ToDictionary(Styles.Key);
        var rb = Styles.Read(b).ToDictionary(Styles.Key);
        var missing = ra.Keys.Except(rb.Keys).ToList();
        var extra = rb.Keys.Except(ra.Keys).ToList();
        var different = ra.Keys.Intersect(rb.Keys).Where(k => !ra[k].Data.AsSpan().SequenceEqual(rb[k].Data)).ToList();
        Console.WriteLine($"A: {ra.Count} risorse, B: {rb.Count} risorse; mancano in B {missing.Count}, in piu in B {extra.Count}, diverse {different.Count}");
        foreach (var k in missing.Take(10)) Console.WriteLine("  manca: " + k);
        foreach (var k in extra.Take(10)) Console.WriteLine("  in piu: " + k);
        foreach (var k in different.Take(10)) Console.WriteLine("  diversa: " + k);
        return missing.Count + extra.Count + different.Count == 0 ? 0 : 3;
    }
}
