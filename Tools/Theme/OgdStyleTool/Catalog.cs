// OGD RetroShell - OgdStyleTool: catalog of a visual style (phase 2 of the "OGD Retro 8/10" theme)
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Reads the property table of a .msstyles file (CMAP = class names, VARIANT = property records) and
// lists, for every class/part/state, its properties and the IMAGE resources it draws with.
// Record layout (32-byte header, little endian), checked on the Windows 11 style of build 26300:
//   int propId, int typeId, int classIdx, int part, int state, int shortValue, int reserved, int size
//   then, when shortValue == 0, `size` bytes of data padded to 8. For FILENAME (206) and FONT (210)
//   shortValue is the resource id (IMAGE for FILENAME, string in the .mui for FONT) and no data follows.
// Names of properties, parts and states are read at run time from the Windows SDK headers installed on
// the PC (vssym32.h, vsstyle.h): nothing from Microsoft is copied into this file. Without the SDK the
// catalog keeps the numbers.
// Output: catalogo.json, catalogo.csv, catalogo.html (preview) and immagini\<id>.png. They contain
// Microsoft images: local study only, never publish them.

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace OGD.RetroShell.StyleTool;

internal sealed class StyleRecord
{
    public string Classe { get; set; }
    public int ClasseIndice { get; set; }
    public int Parte { get; set; }
    public string ParteNome { get; set; }
    public int Stato { get; set; }
    public string StatoNome { get; set; }
    public int Proprieta { get; set; }
    public string ProprietaNome { get; set; }
    public int Tipo { get; set; }
    public string TipoNome { get; set; }
    public string Valore { get; set; }
    public int? Immagine { get; set; }
    public int? ImmagineByte { get; set; }
    public int? ImmagineLarghezza { get; set; }
    public int? ImmagineAltezza { get; set; }
}

internal sealed class SdkNames
{
    public readonly Dictionary<int, string> Tmt = new();                          // TMT_* number -> name without prefix
    public readonly Dictionary<string, Dictionary<int, string>> Enums = new(StringComparer.OrdinalIgnoreCase);
    public readonly Dictionary<string, string> ClassParts = new(StringComparer.OrdinalIgnoreCase); // class -> XXXPARTS
    public string Source { get; private set; }

    public static SdkNames Load(string includeDir)
    {
        var names = new SdkNames();
        // test switch: behave as on a PC/VM without the Windows SDK (numeric recipes only)
        if (Environment.GetEnvironmentVariable("OGDSTYLETOOL_SENZA_SDK") == "1") return names;
        includeDir ??= FindSdk();
        if (includeDir == null) return names;
        var sym = Path.Combine(includeDir, "vssym32.h");
        var style = Path.Combine(includeDir, "vsstyle.h");
        if (!File.Exists(sym) || !File.Exists(style)) return names;
        names.Source = includeDir;
        foreach (var file in new[] { sym, style })
        {
            var text = File.ReadAllText(file, Encoding.Latin1);
            foreach (Match m in Regex.Matches(text, @"#define\s+TMT_(\w+)\s+(\d+)"))
                names.Tmt.TryAdd(int.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture), m.Groups[1].Value);
            foreach (Match m in Regex.Matches(text, @"enum\s+(\w+)\s*\{(.*?)\}\s*;", RegexOptions.Singleline))
            {
                var values = new Dictionary<int, string>();
                foreach (Match v in Regex.Matches(m.Groups[2].Value, @"(\w+)\s*=\s*(\d+)"))
                    values.TryAdd(int.Parse(v.Groups[2].Value, CultureInfo.InvariantCulture), v.Groups[1].Value);
                names.Enums.TryAdd(m.Groups[1].Value, values);
            }
            // "#define VSCLASS_X L"NAME"" lines are followed by the enum of their parts.
            var pending = new List<string>();
            foreach (var line in text.Split('\n'))
            {
                var c = Regex.Match(line, @"#define\s+VSCLASS_\w+\s+L""([^""]+)""");
                if (c.Success) { pending.Add(c.Groups[1].Value); continue; }
                var e = Regex.Match(line, @"^\s*enum\s+(\w+PARTS)\b");
                if (e.Success && pending.Count > 0)
                {
                    foreach (var cls in pending) names.ClassParts.TryAdd(cls, e.Groups[1].Value);
                    pending.Clear();
                }
            }
        }
        return names;
    }

    static string FindSdk()
    {
        var root = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Windows Kits", "10", "Include");
        if (!Directory.Exists(root)) return null;
        return Directory.GetDirectories(root)
            .Select(d => (dir: Path.Combine(d, "um"), ver: Version.TryParse(Path.GetFileName(d), out var v) ? v : new Version(0, 0)))
            .Where(x => File.Exists(Path.Combine(x.dir, "vsstyle.h")))
            .OrderByDescending(x => x.ver).Select(x => x.dir).FirstOrDefault();
    }

    static string BaseClass(string cls) => cls.Contains("::") ? cls[(cls.LastIndexOf("::", StringComparison.Ordinal) + 2)..] : cls;

    public string Part(string cls, int part)
    {
        if (part == 0) return "(classe)";
        return ClassParts.TryGetValue(BaseClass(cls), out var e) && Enums.TryGetValue(e, out var v) && v.TryGetValue(part, out var n) ? n : part.ToString(CultureInfo.InvariantCulture);
    }

    public string State(string cls, int part, int state)
    {
        if (state == 0) return "(tutti)";
        var candidates = new List<string>();
        var partName = Part(cls, part);
        var us = partName.IndexOf('_');
        if (us > 0) candidates.Add(partName[(us + 1)..] + "STATES");
        if (ClassParts.TryGetValue(BaseClass(cls), out var e)) candidates.Add(e.Replace("PARTS", "STATES"));
        foreach (var c in candidates)
            if (Enums.TryGetValue(c, out var v) && v.TryGetValue(state, out var n)) return n;
        return state.ToString(CultureInfo.InvariantCulture);
    }

    public string Name(int id) => Tmt.TryGetValue(id, out var n) ? n : id.ToString(CultureInfo.InvariantCulture);

    // Enum properties (type ENUM): BGTYPE -> enum BGTYPE, IMAGELAYOUT -> IMAGELAYOUT, ...
    public string EnumValue(string prop, int value) =>
        Enums.TryGetValue(prop, out var v) && v.TryGetValue(value, out var n) ? n : value.ToString(CultureInfo.InvariantCulture);
}

internal static class Catalog
{
    const int TypeEnum = 200, TypeString = 201, TypeInt = 202, TypeBool = 203, TypeColor = 204, TypeMargins = 205,
              TypeFilename = 206, TypeSize = 207, TypePosition = 208, TypeRect = 209, TypeFont = 210, TypeIntList = 211,
              TypeFloat = 216;

    public static List<string> ReadClasses(byte[] cmap) =>
        Encoding.Unicode.GetString(cmap).Split('\0').Where(s => s.Length > 0).ToList();

    public static (int w, int h) PngSize(byte[] d) =>
        d.Length >= 24 && d[0] == 0x89 && d[1] == (byte)'P' && d[2] == (byte)'N' && d[3] == (byte)'G'
            ? ((d[16] << 24) | (d[17] << 16) | (d[18] << 8) | d[19], (d[20] << 24) | (d[21] << 16) | (d[22] << 8) | d[23])
            : (0, 0);

    static int I32(byte[] d, int o) => BitConverter.ToInt32(d, o);

    static string Ints(byte[] d, int count) =>
        string.Join(", ", Enumerable.Range(0, Math.Min(count, d.Length / 4)).Select(i => I32(d, i * 4).ToString(CultureInfo.InvariantCulture)));

    static string Value(SdkNames n, string prop, int type, int shortValue, byte[] d)
    {
        switch (type)
        {
            case TypeFilename: return "IMAGE #" + shortValue;
            case TypeFont: return "carattere (stringa #" + shortValue + ")";
            case TypeEnum when d.Length >= 4: return n.EnumValue(prop, I32(d, 0));
            case TypeBool when d.Length >= 4: return I32(d, 0) != 0 ? "vero" : "falso";
            case TypeInt when d.Length >= 4: return I32(d, 0).ToString(CultureInfo.InvariantCulture);
            case TypeColor when d.Length >= 3: return $"#{d[0]:X2}{d[1]:X2}{d[2]:X2}";   // COLORREF = R, G, B, 0
            case TypeMargins or TypeRect: return Ints(d, 4);
            case TypeSize or TypePosition: return Ints(d, 2);
            case TypeIntList when d.Length >= 4: return Ints(d.Skip(4).ToArray(), I32(d, 0));
            case TypeFloat when d.Length >= 4: return BitConverter.ToSingle(d, 0).ToString("0.###", CultureInfo.InvariantCulture);
            case TypeString: return Encoding.Unicode.GetString(d).TrimEnd('\0');
            default: return d.Length == 0 ? (shortValue != 0 ? "#" + shortValue : "") : Convert.ToHexString(d.Length > 32 ? d[..32] : d) + (d.Length > 32 ? "..." : "");
        }
    }

    public static List<StyleRecord> Parse(List<ResEntry> all, SdkNames names)
    {
        var cmap = all.FirstOrDefault(e => e.Type.Name == "CMAP") ?? throw new InvalidDataException("risorsa CMAP (nomi delle classi) assente: non e un file di stile");
        var classes = ReadClasses(cmap.Data);
        var images = all.Where(e => e.Type.Name == "IMAGE" && e.Name.Id.HasValue).GroupBy(e => (int)e.Name.Id.Value).ToDictionary(g => g.Key, g => g.First().Data);
        var list = new List<StyleRecord>();
        foreach (var variant in all.Where(e => e.Type.Name == "VARIANT"))
        {
            var d = variant.Data;
            var o = 0;
            while (o + 32 <= d.Length)
            {
                int prop = I32(d, o), type = I32(d, o + 4), cls = I32(d, o + 8), part = I32(d, o + 12), state = I32(d, o + 16),
                    shortValue = I32(d, o + 20), size = I32(d, o + 28);
                o += 32;
                var data = Array.Empty<byte>();
                if (shortValue == 0)
                {
                    if (size < 0 || o + size > d.Length) throw new InvalidDataException($"record non valido in VARIANT/{variant.Name} a {o - 32}");
                    data = d[o..(o + size)];
                    o += (size + 7) / 8 * 8;
                }
                var className = cls >= 0 && cls < classes.Count ? classes[cls] : "#" + cls;
                var propName = names.Name(prop);
                var r = new StyleRecord
                {
                    Classe = className, ClasseIndice = cls, Parte = part, ParteNome = names.Part(className, part),
                    Stato = state, StatoNome = names.State(className, part, state),
                    Proprieta = prop, ProprietaNome = propName, Tipo = type, TipoNome = names.Name(type),
                    Valore = Value(names, propName, type, shortValue, data),
                };
                if (type == TypeFilename && images.TryGetValue(shortValue, out var img))
                {
                    var (w, h) = PngSize(img);
                    r.Immagine = shortValue; r.ImmagineByte = img.Length; r.ImmagineLarghezza = w; r.ImmagineAltezza = h;
                }
                list.Add(r);
            }
            if (o != d.Length) throw new InvalidDataException($"VARIANT/{variant.Name}: letti {o} byte su {d.Length}");
        }
        return list;
    }

    static bool IsDark(string cls) => cls.StartsWith("DarkMode", StringComparison.OrdinalIgnoreCase) || cls.Contains("Dark", StringComparison.OrdinalIgnoreCase);

    static string BaseClass(string cls) => cls.Contains("::") ? cls[(cls.LastIndexOf("::", StringComparison.Ordinal) + 2)..] : cls;

    static string Csv(string s) => s != null && (s.Contains(';') || s.Contains('"') || s.Contains('\n')) ? "\"" + s.Replace("\"", "\"\"") + "\"" : s;

    public static int Run(string file, string folder, string sdk)
    {
        var all = Styles.Read(file);
        var names = SdkNames.Load(sdk);
        var records = Parse(all, names);
        var images = all.Where(e => e.Type.Name == "IMAGE" && e.Name.Id.HasValue).ToList();
        var used = records.Where(r => r.Immagine.HasValue).Select(r => r.Immagine.Value).ToHashSet();

        Directory.CreateDirectory(Path.Combine(folder, "immagini"));
        foreach (var img in images)
            File.WriteAllBytes(Path.Combine(folder, "immagini", img.Name.Id.Value + (PngSize(img.Data).w > 0 ? ".png" : ".bin")), img.Data);

        var json = new JsonSerializerOptions { WriteIndented = true, DefaultIgnoreCondition = System.Text.Json.Serialization.JsonIgnoreCondition.WhenWritingNull };
        File.WriteAllText(Path.Combine(folder, "catalogo.json"), JsonSerializer.Serialize(records, json), new UTF8Encoding(false));

        var csv = new StringBuilder("classe;parte;parte_nome;stato;stato_nome;proprieta;proprieta_nome;tipo;valore;immagine;byte;larghezza;altezza\r\n");
        foreach (var r in records)
            csv.Append(string.Join(';', Csv(r.Classe), r.Parte, Csv(r.ParteNome), r.Stato, Csv(r.StatoNome), r.Proprieta, Csv(r.ProprietaNome), Csv(r.TipoNome), Csv(r.Valore), r.Immagine, r.ImmagineByte, r.ImmagineLarghezza, r.ImmagineAltezza)).Append("\r\n");
        File.WriteAllText(Path.Combine(folder, "catalogo.csv"), csv.ToString(), new UTF8Encoding(true));

        File.WriteAllText(Path.Combine(folder, "catalogo.html"), Html(file, records, names), new UTF8Encoding(false));

        // Summary for the redesign: what draws with images and what already uses fills.
        var imgRefs = records.Where(r => r.Immagine.HasValue).ToList();
        var bgtypes = records.Where(r => r.ProprietaNome == "BGTYPE").GroupBy(r => r.Valore).OrderByDescending(g => g.Count());
        Console.WriteLine($"{file}");
        Console.WriteLine($"  nomi dall'SDK: {(names.Source ?? "SDK non trovato, restano i numeri")}");
        Console.WriteLine($"  classi {records.Select(r => r.ClasseIndice).Distinct().Count()}, record {records.Count}, riferimenti a immagini {imgRefs.Count}");
        Console.WriteLine($"  immagini {images.Count} ({images.Sum(i => (long)i.Data.Length):N0} byte), usate {used.Count}, mai usate {images.Count(i => !used.Contains(i.Name.Id.Value))}");
        Console.WriteLine($"  parti con nome {imgRefs.Count(r => r.Parte == 0 || r.ParteNome != r.Parte.ToString(CultureInfo.InvariantCulture))}/{imgRefs.Count}, classi scure con immagini {imgRefs.Where(r => IsDark(r.Classe)).Select(r => r.Classe).Distinct().Count()}");
        Console.WriteLine("  BGTYPE: " + string.Join(", ", bgtypes.Select(g => $"{g.Key} {g.Count()}")));
        Console.WriteLine("  classi base con piu byte di immagini:");
        foreach (var g in imgRefs.GroupBy(r => r.Immagine.Value).Select(g => g.First()).GroupBy(r => BaseClass(r.Classe)).Select(g => (g.Key, n: g.Count(), b: g.Sum(r => (long)r.ImmagineByte))).OrderByDescending(x => x.b).Take(12))
            Console.WriteLine($"    {g.Key,-24} {g.n,5} immagini {g.b,10:N0} byte");
        Console.WriteLine($"catalogo scritto in {folder} (contiene immagini Microsoft: solo studio locale)");
        return 0;
    }

    static string Html(string file, List<StyleRecord> records, SdkNames names)
    {
        static string E(string s) => WebUtility.HtmlEncode(s ?? "");
        var sb = new StringBuilder();
        sb.Append("<!DOCTYPE html><html lang=\"it\"><head><meta charset=\"utf-8\"><title>Catalogo stile - OgdStyleTool</title><style>")
          .Append("body{font:13px Segoe UI,sans-serif;margin:16px;background:#f4f4f4;color:#111}h1{font-size:18px}h2{font-size:15px;margin:24px 0 6px;border-bottom:2px solid #c8a2c8}")
          .Append("table{border-collapse:collapse;background:#fff}td,th{border:1px solid #ddd;padding:3px 6px;vertical-align:top;text-align:left}th{background:#eee}")
          .Append(".img{background:repeating-conic-gradient(#ccc 0 25%,#fff 0 50%) 0 0/12px 12px;max-width:160px;max-height:160px;image-rendering:pixelated}.dark{background:#202020;color:#eee}")
          .Append(".n{color:#777}nav a{margin-right:8px}</style></head><body>")
          .Append("<h1>Catalogo stile: ").Append(E(Path.GetFileName(file))).Append("</h1>")
          .Append("<p class=\"n\">OgdStyleTool (#OGD Productions, GPL-3.0-or-later). Nomi da: ").Append(E(names.Source ?? "SDK non trovato")).Append(". Le immagini sono di Microsoft: solo studio locale, non pubblicare.</p><nav>");
        var groups = records.GroupBy(r => BaseClass(r.Classe)).OrderBy(g => g.Key, StringComparer.OrdinalIgnoreCase).ToList();
        foreach (var g in groups) sb.Append("<a href=\"#").Append(E(g.Key)).Append("\">").Append(E(g.Key)).Append("</a>");
        sb.Append("</nav>");
        foreach (var g in groups)
        {
            sb.Append("<h2 id=\"").Append(E(g.Key)).Append("\">").Append(E(g.Key)).Append("</h2><table><tr><th>classe</th><th>parte</th><th>stato</th><th>proprieta</th><th>valore</th><th>immagine</th></tr>");
            foreach (var r in g.OrderBy(r => r.Classe, StringComparer.OrdinalIgnoreCase).ThenBy(r => r.Parte).ThenBy(r => r.Stato).ThenBy(r => r.Proprieta))
            {
                sb.Append("<tr").Append(IsDark(r.Classe) ? " class=\"dark\"" : "").Append("><td>").Append(E(r.Classe)).Append("</td><td>").Append(E(r.ParteNome))
                  .Append(" <span class=\"n\">").Append(r.Parte).Append("</span></td><td>").Append(E(r.StatoNome)).Append(" <span class=\"n\">").Append(r.Stato)
                  .Append("</span></td><td>").Append(E(r.ProprietaNome)).Append("</td><td>").Append(E(r.Valore)).Append("</td><td>");
                if (r.Immagine.HasValue)
                    sb.Append("<img class=\"img\" loading=\"lazy\" src=\"immagini/").Append(r.Immagine).Append(".png\"> <span class=\"n\">")
                      .Append(r.ImmagineLarghezza).Append('x').Append(r.ImmagineAltezza).Append(", ").Append(r.ImmagineByte).Append(" B</span>");
                sb.Append("</td></tr>");
            }
            sb.Append("</table>");
        }
        return sb.Append("</body></html>").ToString();
    }
}
