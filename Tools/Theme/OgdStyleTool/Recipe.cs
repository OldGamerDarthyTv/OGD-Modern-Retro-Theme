// OGD RetroShell - OgdStyleTool: recipes (phase 3 of the "OGD Retro 8/10" theme)
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
//   ricetta <base.msstyles> <ricetta.json> <uscita.msstyles> [--accento auto|#RRGGBB]
//   ricetta-numerica <ricetta.json> <uscita.json>   same recipe with numbers only (for PCs/VMs without the SDK)
//
// A recipe (our own JSON, GPL) is applied to the visual style already present on the PC: the output is
// built locally and contains Microsoft resources, so it is never published or shipped. A recipe can:
//   - set or remove properties of a class/part/state in the VARIANT table ("proprieta");
//   - replace the images of a part with flat images drawn here ("immagini": casella, radio), same sizes,
//     same DPI variants and same state layout as the originals.
// IMAGE resources no longer referenced after the changes are deleted, so the file gets smaller.
// Colors: "#RRGGBB", "accento" (Windows accent colour, or --accento) or "mix(a,b,t)" = a mixed with b by t.

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.Json;
using Microsoft.Win32;

namespace OGD.RetroShell.StyleTool;

internal sealed class VRec
{
    public int Prop, Type, Cls, Part, State, Short, Reserved;
    public byte[] Data = Array.Empty<byte>();

    public static List<VRec> Parse(byte[] d)
    {
        var list = new List<VRec>();
        var o = 0;
        while (o + 32 <= d.Length)
        {
            var r = new VRec
            {
                Prop = BitConverter.ToInt32(d, o), Type = BitConverter.ToInt32(d, o + 4), Cls = BitConverter.ToInt32(d, o + 8),
                Part = BitConverter.ToInt32(d, o + 12), State = BitConverter.ToInt32(d, o + 16), Short = BitConverter.ToInt32(d, o + 20),
                Reserved = BitConverter.ToInt32(d, o + 24),
            };
            var size = BitConverter.ToInt32(d, o + 28);
            o += 32;
            if (r.Short == 0)
            {
                if (size < 0 || o + size > d.Length) throw new InvalidDataException($"record VARIANT non valido a {o - 32}");
                r.Data = d[o..(o + size)];
                o += (size + 7) / 8 * 8;
            }
            else r.Data = new byte[0];
            list.Add(r);
        }
        if (o != d.Length) throw new InvalidDataException($"VARIANT: letti {o} byte su {d.Length}");
        return list;
    }

    // The original size field is kept for short records (FILENAME/FONT); recomputed for the others.
    public int ShortSize;

    public static byte[] Write(List<VRec> list)
    {
        using var ms = new MemoryStream();
        using var w = new BinaryWriter(ms);
        foreach (var r in list)
        {
            w.Write(r.Prop); w.Write(r.Type); w.Write(r.Cls); w.Write(r.Part); w.Write(r.State); w.Write(r.Short); w.Write(r.Reserved);
            if (r.Short != 0) { w.Write(r.ShortSize); continue; }
            w.Write(r.Data.Length);
            w.Write(r.Data);
            var pad = (r.Data.Length + 7) / 8 * 8 - r.Data.Length;
            for (var i = 0; i < pad; i++) w.Write((byte)0);
        }
        w.Flush();
        return ms.ToArray();
    }

    public static List<VRec> ParseKeepingSizes(byte[] d)
    {
        var list = Parse(d);
        var o = 0;
        foreach (var r in list)
        {
            if (r.Short != 0) r.ShortSize = BitConverter.ToInt32(d, o + 28);
            o += 32 + (r.Short == 0 ? (r.Data.Length + 7) / 8 * 8 : 0);
        }
        return list;
    }
}

internal sealed class RecipeProps
{
    public List<string> Classi { get; set; } = new();
    public string Parte { get; set; }
    public string Stato { get; set; }
    public string Palette { get; set; }
    public Dictionary<string, JsonElement> Imposta { get; set; } = new();
    public List<string> Rimuovi { get; set; } = new();
}

internal sealed class RecipeImages
{
    public List<string> Classi { get; set; } = new();
    public string Parte { get; set; }
    public string Disegno { get; set; }
    public string Palette { get; set; }
}

internal sealed class RecipeFile
{
    public string Nome { get; set; }
    public Dictionary<string, Dictionary<string, string>> Palette { get; set; } = new();
    public List<RecipeProps> Proprieta { get; set; } = new();
    public List<RecipeImages> Immagini { get; set; } = new();
}

internal readonly record struct Rgba(byte R, byte G, byte B, byte A = 255)
{
    public static Rgba Parse(string hex)
    {
        hex = hex.Trim().TrimStart('#');
        if (hex.Length != 6) throw new FormatException("colore non valido: #" + hex);
        return new Rgba(Convert.ToByte(hex[..2], 16), Convert.ToByte(hex[2..4], 16), Convert.ToByte(hex[4..], 16));
    }
    public static Rgba Mix(Rgba a, Rgba b, double t) => new((byte)Math.Round(a.R + (b.R - a.R) * t), (byte)Math.Round(a.G + (b.G - a.G) * t), (byte)Math.Round(a.B + (b.B - a.B) * t));
    public override string ToString() => $"#{R:X2}{G:X2}{B:X2}";
}

internal sealed class Palette
{
    readonly Dictionary<string, string> raw;
    readonly Rgba accent;
    readonly string name;
    public Palette(string name, Dictionary<string, string> raw, Rgba accent) { this.name = name; this.raw = raw; this.accent = accent; }

    public Rgba this[string key] => raw.TryGetValue(key, out var v) ? Eval(v, 0) : throw new KeyNotFoundException($"la palette '{name}' non ha il colore '{key}'");

    public Rgba Eval(string expr, int depth)
    {
        if (depth > 8) throw new FormatException("colori annidati troppo: " + expr);
        expr = expr.Trim();
        if (expr.StartsWith('#')) return Rgba.Parse(expr);
        if (expr.Equals("accento", StringComparison.OrdinalIgnoreCase)) return accent;
        if (expr.StartsWith("mix(", StringComparison.OrdinalIgnoreCase) && expr.EndsWith(')'))
        {
            var args = SplitArgs(expr[4..^1]);
            if (args.Count != 3) throw new FormatException("mix vuole 3 argomenti: " + expr);
            return Rgba.Mix(Eval(args[0], depth + 1), Eval(args[1], depth + 1), double.Parse(args[2], CultureInfo.InvariantCulture));
        }
        if (raw.TryGetValue(expr, out var v)) return Eval(v, depth + 1);
        throw new FormatException($"colore sconosciuto '{expr}' nella palette '{name}'");
    }

    static List<string> SplitArgs(string s)
    {
        var list = new List<string>();
        int level = 0, start = 0;
        for (var i = 0; i < s.Length; i++)
        {
            if (s[i] == '(') level++;
            else if (s[i] == ')') level--;
            else if (s[i] == ',' && level == 0) { list.Add(s[start..i]); start = i + 1; }
        }
        list.Add(s[start..]);
        return list;
    }
}

internal static class Png
{
    static readonly uint[] Table = Enumerable.Range(0, 256).Select(n =>
    {
        var c = (uint)n;
        for (var k = 0; k < 8; k++) c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        return c;
    }).ToArray();

    static uint Crc(byte[] data, int start, int len)
    {
        var c = 0xFFFFFFFFu;
        for (var i = start; i < start + len; i++) c = Table[(c ^ data[i]) & 0xFF] ^ (c >> 8);
        return c ^ 0xFFFFFFFFu;
    }

    static void Chunk(Stream s, string type, byte[] data)
    {
        var buf = new byte[data.Length + 4];
        Encoding.ASCII.GetBytes(type).CopyTo(buf, 0);
        data.CopyTo(buf, 4);
        void Be(uint v) { s.WriteByte((byte)(v >> 24)); s.WriteByte((byte)(v >> 16)); s.WriteByte((byte)(v >> 8)); s.WriteByte((byte)v); }
        Be((uint)data.Length);
        s.Write(buf);
        Be(Crc(buf, 0, buf.Length));
    }

    // 32-bit RGBA, not premultiplied, filter 0 on every row.
    public static byte[] Encode(int w, int h, Rgba[] px)
    {
        using var ms = new MemoryStream();
        ms.Write(new byte[] { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A });
        var ihdr = new byte[13];
        ihdr[0] = (byte)(w >> 24); ihdr[1] = (byte)(w >> 16); ihdr[2] = (byte)(w >> 8); ihdr[3] = (byte)w;
        ihdr[4] = (byte)(h >> 24); ihdr[5] = (byte)(h >> 16); ihdr[6] = (byte)(h >> 8); ihdr[7] = (byte)h;
        ihdr[8] = 8; ihdr[9] = 6;
        Chunk(ms, "IHDR", ihdr);
        var raw = new byte[h * (w * 4 + 1)];
        for (var y = 0; y < h; y++)
            for (var x = 0; x < w; x++)
            {
                var p = px[y * w + x];
                var o = y * (w * 4 + 1) + 1 + x * 4;
                raw[o] = p.R; raw[o + 1] = p.G; raw[o + 2] = p.B; raw[o + 3] = p.A;
            }
        using (var z = new MemoryStream())
        {
            using (var zs = new ZLibStream(z, CompressionLevel.SmallestSize, true)) zs.Write(raw);
            Chunk(ms, "IDAT", z.ToArray());
        }
        Chunk(ms, "IEND", Array.Empty<byte>());
        return ms.ToArray();
    }
}

// Flat images for check boxes and radio buttons: one frame per state, stacked vertically.
internal static class FlatPainter
{
    const int Samples = 4;  // 4x4 supersampling for round shapes and glyphs

    delegate Rgba? Shader(double x, double y);   // null = transparent

    static Rgba[] Render(int w, int h, Shader shader)
    {
        var px = new Rgba[w * h];
        for (var y = 0; y < h; y++)
            for (var x = 0; x < w; x++)
            {
                double r = 0, g = 0, b = 0, a = 0;
                for (var sy = 0; sy < Samples; sy++)
                    for (var sx = 0; sx < Samples; sx++)
                    {
                        var c = shader(x + (sx + 0.5) / Samples, y + (sy + 0.5) / Samples);
                        if (c is { } v) { r += v.R; g += v.G; b += v.B; a += 1; }
                    }
                px[y * w + x] = a == 0 ? new Rgba(0, 0, 0, 0) : new Rgba((byte)Math.Round(r / a), (byte)Math.Round(g / a), (byte)Math.Round(b / a), (byte)Math.Round(255 * a / (Samples * Samples)));
            }
        return px;
    }

    static double SegDist(double px, double py, double ax, double ay, double bx, double by)
    {
        double dx = bx - ax, dy = by - ay;
        var t = Math.Clamp(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy), 0, 1);
        double cx = ax + t * dx - px, cy = ay + t * dy - py;
        return Math.Sqrt(cx * cx + cy * cy);
    }

    static readonly string[] Phases = { "", "Sopra", "Premuto", "Spento" };   // normal, hot, pressed, disabled

    // CBS_*: unchecked, checked, mixed, implicit, excluded; each normal/hot/pressed/disabled (vsstyle.h order).
    public static byte[] CheckBox(int w, int h, int count, Palette p)
    {
        var fh = h / count;
        var frames = new List<Shader>();
        for (var i = 0; i < count; i++)
        {
            int group = i / 4, phase = i % 4;
            var ph = Phases[phase];
            var bg = p["casella" + ph]; var border = p["casellaBordo" + ph];
            var on = p["attivo" + ph]; var mark = phase == 3 ? p["segnoSpento"] : p["segno"];
            var s = (double)w;
            var t = Math.Max(1, Math.Round(s / 13));
            var th = Math.Max(1.4, s * 0.12);
            Shader f = group switch
            {
                1 or 3 => (x, y) =>
                {
                    var fill = group == 3 ? Rgba.Mix(on, bg, 0.45) : on;
                    var d = Math.Min(SegDist(x, y, s * 0.22, s * 0.52, s * 0.42, s * 0.72), SegDist(x, y, s * 0.42, s * 0.72, s * 0.78, s * 0.30));
                    return d <= th / 2 ? mark : fill;
                },
                2 => (x, y) =>
                {
                    if (x < t || y < t || x >= s - t || y >= s - t) return border;
                    var m = s * 0.28;
                    return x >= m && x < s - m && y >= m && y < s - m ? on : bg;
                },
                4 => (x, y) =>
                {
                    if (x < t || y < t || x >= s - t || y >= s - t) return border;
                    var d = Math.Min(SegDist(x, y, s * 0.3, s * 0.3, s * 0.7, s * 0.7), SegDist(x, y, s * 0.7, s * 0.3, s * 0.3, s * 0.7));
                    return d <= th / 2 ? on : bg;
                },
                _ => (x, y) => x < t || y < t || x >= s - t || y >= s - t ? border : bg,
            };
            frames.Add(f);
        }
        return Strip(w, fh, frames);
    }

    // RBS_*: unchecked, checked; each normal/hot/pressed/disabled.
    public static byte[] Radio(int w, int h, int count, Palette p)
    {
        var fh = h / count;
        var frames = new List<Shader>();
        for (var i = 0; i < count; i++)
        {
            int group = i / 4, phase = i % 4;
            var ph = Phases[phase];
            var bg = p["casella" + ph];
            var border = group == 1 ? p["attivo" + ph] : p["casellaBordo" + ph];
            var dot = p["attivo" + ph];
            double s = w, c = s / 2, outer = s / 2 - 0.25, t = Math.Max(1, Math.Round(s / 13)), inner = s * 0.26;
            frames.Add((x, y) =>
            {
                var d = Math.Sqrt((x - c) * (x - c) + (y - c) * (y - c));
                if (d > outer) return null;
                if (d > outer - t) return border;
                return group == 1 && d <= inner ? dot : bg;
            });
        }
        return Strip(w, fh, frames);
    }

    static byte[] Strip(int w, int fh, List<Shader> frames)
    {
        var all = new Rgba[w * fh * frames.Count];
        for (var i = 0; i < frames.Count; i++)
            Render(w, fh, frames[i]).CopyTo(all, i * w * fh);
        return Png.Encode(w, fh * frames.Count, all);
    }
}

internal static class Recipe
{
    const int TypeEnum = 200, TypeInt = 202, TypeBool = 203, TypeColor = 204, TypeFilename = 206;
    const int TmtImageCount = 2401;   // TMT_IMAGECOUNT (vssym32.h)

    static readonly JsonSerializerOptions ReadOptions = new() { PropertyNameCaseInsensitive = true, ReadCommentHandling = JsonCommentHandling.Skip, AllowTrailingCommas = true };

    static RecipeFile Load(string file) => JsonSerializer.Deserialize<RecipeFile>(File.ReadAllText(file), ReadOptions) ?? throw new InvalidDataException("ricetta vuota: " + file);

    // ricetta-numerica: the same recipe with numbers instead of SDK names, for PCs and VMs without the Windows SDK.
    public static int ToNumeric(string recipeFile, string output)
    {
        var names = SdkNames.Load(null);
        if (names.Source == null) throw new InvalidOperationException("per tradurre i nomi servono gli header del Windows SDK (vsstyle.h, vssym32.h)");
        if (!names.Tmt.TryGetValue(TmtImageCount, out var ic) || ic != "IMAGECOUNT") throw new InvalidDataException("TMT_IMAGECOUNT negli header non vale 2401: aggiornare lo strumento");
        var sym = new RecipeSymbols(names);
        var r = Load(recipeFile);
        static string N(int v) => v.ToString(CultureInfo.InvariantCulture);
        foreach (var op in r.Proprieta)
        {
            op.Parte = N(sym.Symbol(op.Parte, "parte"));
            op.Stato = N(sym.Symbol(op.Stato, "stato"));
            op.Rimuovi = op.Rimuovi.Select(p => N(sym.Prop(p))).ToList();
            var set = new Dictionary<string, JsonElement>();
            foreach (var (k, v) in op.Imposta)
            {
                var pid = sym.Prop(k);
                var value = v;
                if (v.ValueKind == JsonValueKind.String && names.Enums.TryGetValue(names.Name(pid), out var en))
                {
                    var hit = en.FirstOrDefault(kv => kv.Value.Equals(v.GetString(), StringComparison.OrdinalIgnoreCase));
                    if (hit.Value != null) value = JsonDocument.Parse(N(hit.Key)).RootElement.Clone();
                }
                set[N(pid)] = value;
            }
            op.Imposta = set;
        }
        foreach (var op in r.Immagini) op.Parte = N(sym.Symbol(op.Parte, "parte"));
        r.Nome += " (numerica)";
        RefuseWindows(output);
        File.WriteAllText(output, JsonSerializer.Serialize(r, new JsonSerializerOptions { WriteIndented = true, PropertyNamingPolicy = JsonNamingPolicy.CamelCase, Encoder = System.Text.Encodings.Web.JavaScriptEncoder.UnsafeRelaxedJsonEscaping }), new UTF8Encoding(false));
        Console.WriteLine($"scritta {output}: {r.Proprieta.Count} gruppi di proprieta, {r.Immagini.Count} gruppi di immagini, solo numeri");
        return 0;
    }

    static Rgba ReadAccent(string arg)
    {
        if (arg != null && !arg.Equals("auto", StringComparison.OrdinalIgnoreCase)) return Rgba.Parse(arg);
        // HKCU\Software\Microsoft\Windows\DWM\AccentColor = 0xAABBGGRR
        if (Registry.GetValue(@"HKEY_CURRENT_USER\Software\Microsoft\Windows\DWM", "AccentColor", null) is int v)
            return new Rgba((byte)v, (byte)(v >> 8), (byte)(v >> 16));
        return Rgba.Parse("#0078D4");
    }

    public static int Run(string baseFile, string recipeFile, string output, string accentArg)
    {
        var names = SdkNames.Load(null);
        var sym = new RecipeSymbols(names);
        var recipe = Load(recipeFile);
        var accent = ReadAccent(accentArg);
        var palettes = recipe.Palette.ToDictionary(kv => kv.Key, kv => new Palette(kv.Key, kv.Value, accent), StringComparer.OrdinalIgnoreCase);

        var all = Styles.Read(baseFile);
        var classes = Catalog.ReadClasses(all.First(e => e.Type.Name == "CMAP").Data);
        var classIndex = classes.Select((c, i) => (c, i)).GroupBy(x => x.c, StringComparer.OrdinalIgnoreCase).ToDictionary(g => g.Key, g => g.First().i, StringComparer.OrdinalIgnoreCase);
        var variantEntry = all.Single(e => e.Type.Name == "VARIANT");
        var recs = VRec.ParseKeepingSizes(variantEntry.Data);
        var images = all.Where(e => e.Type.Name == "IMAGE" && e.Name.Id.HasValue).ToDictionary(e => (int)e.Name.Id.Value);

        var typeOf = recs.GroupBy(r => r.Prop).ToDictionary(g => g.Key, g => g.First().Type);
        int Sym(string s, string what) => sym.Symbol(s, what);
        int Cls(string c) => classIndex.TryGetValue(c, out var i) ? i : throw new FormatException("classe assente nello stile: " + c);

        var log = new List<string>();
        int changed = 0, added = 0, removed = 0;

        foreach (var op in recipe.Proprieta)
        {
            var part = Sym(op.Parte, "parte");
            var state = Sym(op.Stato, "stato");
            var paletteName = op.Palette;
            if (paletteName != null && !palettes.ContainsKey(paletteName)) throw new FormatException("palette sconosciuta: " + paletteName);
            foreach (var cname in op.Classi)
            {
                var ci = Cls(cname);
                if (!recs.Any(r => r.Cls == ci && r.Part == part)) { log.Add($"  saltato {cname} parte {op.Parte}: lo stile non la definisce"); continue; }
                foreach (var pname in op.Rimuovi)
                {
                    var pid = sym.Prop(pname);
                    removed += recs.RemoveAll(r => r.Cls == ci && r.Part == part && r.State == state && r.Prop == pid);
                }
                foreach (var (pname, value) in op.Imposta)
                {
                    var pid = sym.Prop(pname);
                    var type = typeOf.TryGetValue(pid, out var t) ? t : throw new FormatException($"tipo di {pname} non noto (lo stile non la usa mai)");
                    var data = Encode(type, pid, value, sym, paletteName == null ? null : palettes[paletteName]);
                    var existing = recs.FindIndex(r => r.Cls == ci && r.Part == part && r.State == state && r.Prop == pid);
                    if (existing >= 0)
                    {
                        if (recs[existing].Short != 0) throw new InvalidOperationException($"{pname} in {cname} e un riferimento: non si cambia cosi");
                        recs[existing].Data = data;
                        changed++;
                        continue;
                    }
                    var rec = new VRec { Prop = pid, Type = type, Cls = ci, Part = part, State = state, Data = data };
                    // after the last record of the same class/part with state <= this one, else after the class
                    var at = recs.FindLastIndex(r => r.Cls == ci && r.Part == part && r.State <= state);
                    if (at < 0) at = recs.FindLastIndex(r => r.Cls == ci && r.Part < part);
                    if (at < 0) at = recs.FindLastIndex(r => r.Cls == ci);
                    recs.Insert(at + 1, rec);
                    added++;
                }
            }
        }

        // flat images
        var replaced = new Dictionary<int, byte[]>();
        var owner = new Dictionary<int, string>();
        var targeted = new HashSet<(int cls, int part)>();
        foreach (var op in recipe.Immagini)
            foreach (var c in op.Classi) targeted.Add((Cls(c), Sym(op.Parte, "parte")));
        foreach (var op in recipe.Immagini)
        {
            var part = Sym(op.Parte, "parte");
            var pal = palettes.TryGetValue(op.Palette ?? "", out var pp) ? pp : throw new FormatException("palette sconosciuta: " + op.Palette);
            foreach (var cname in op.Classi)
            {
                var ci = Cls(cname);
                var countRec = recs.FirstOrDefault(r => r.Cls == ci && r.Part == part && r.State == 0 && r.Prop == TmtImageCount);
                var refs = recs.Where(r => r.Cls == ci && r.Part == part && r.Type == TypeFilename && images.ContainsKey(r.Short)).ToList();
                if (refs.Count == 0 || countRec == null) { log.Add($"  saltate immagini {cname} {op.Parte}: nessuna immagine"); continue; }
                var count = BitConverter.ToInt32(countRec.Data, 0);
                foreach (var r in refs)
                {
                    var users = recs.Where(u => u.Type == TypeFilename && u.Short == r.Short).Select(u => (u.Cls, u.Part)).Distinct().ToList();
                    var outside = users.Where(u => !targeted.Contains(u)).ToList();
                    if (outside.Count > 0) throw new InvalidOperationException($"IMAGE #{r.Short} e usata anche da {string.Join(", ", outside.Select(u => classes[u.Cls] + "/" + u.Part))}: aggiungile alla ricetta");
                    var key = op.Disegno + "/" + op.Palette;
                    if (owner.TryGetValue(r.Short, out var prev) && prev != key) throw new InvalidOperationException($"IMAGE #{r.Short} chiesta con due disegni diversi ({prev}, {key})");
                    owner[r.Short] = key;
                    var (w, h) = Catalog.PngSize(images[r.Short].Data);
                    if (w == 0 || h % count != 0) throw new InvalidDataException($"IMAGE #{r.Short}: misura {w}x{h} non divisibile in {count} stati");
                    replaced[r.Short] = op.Disegno switch
                    {
                        "casella" => FlatPainter.CheckBox(w, h, count, pal),
                        "radio" => FlatPainter.Radio(w, h, count, pal),
                        _ => throw new FormatException("disegno sconosciuto: " + op.Disegno),
                    };
                }
            }
        }

        var stillUsed = recs.Where(r => r.Type == TypeFilename).Select(r => r.Short).ToHashSet();
        var drop = images.Keys.Where(id => !stillUsed.Contains(id)).OrderBy(i => i).ToList();

        // write: copy of the base, then VARIANT, new images, deleted images
        RefuseWindows(output);
        File.Copy(baseFile, output, true);
        File.SetAttributes(output, FileAttributes.Normal);
        var update = Native.BeginUpdateResourceW(Path.GetFullPath(output), false);
        if (update == IntPtr.Zero) throw new IOException($"BeginUpdateResource fallito ({Marshal.GetLastWin32Error()})");
        var ok = false;
        try
        {
            void Put(ResEntry e, byte[] data)
            {
                var free = new List<IntPtr>();
                try
                {
                    if (!Native.UpdateResourceW(update, e.Type.ToPtr(free), e.Name.ToPtr(free), e.Lang, data, data == null ? 0u : (uint)data.Length))
                        throw new IOException($"UpdateResource fallito su {Styles.Key(e)} ({Marshal.GetLastWin32Error()})");
                }
                finally { free.ForEach(Marshal.FreeHGlobal); }
            }
            Put(variantEntry, VRec.Write(recs));
            foreach (var (id, png) in replaced.Where(kv => !drop.Contains(kv.Key))) Put(images[id], png);
            foreach (var id in drop) Put(images[id], null);
            ok = true;
        }
        finally
        {
            if (!Native.EndUpdateResourceW(update, !ok) && ok) throw new IOException($"EndUpdateResource fallito ({Marshal.GetLastWin32Error()})");
        }

        ThemeSignature.Ensure(output);
        Console.WriteLine($"ricetta: {recipe.Nome}");
        Console.WriteLine($"  accento {accent}{(accentArg == null || accentArg == "auto" ? " (da Windows)" : "")}");
        Console.WriteLine($"  proprieta: {changed} cambiate, {added} aggiunte, {removed} tolte");
        Console.WriteLine($"  immagini: {replaced.Count} ridisegnate, {drop.Count} tolte perche non piu usate ({string.Join(", ", drop.Select(i => "#" + i))})");
        foreach (var l in log) Console.WriteLine(l);
        Console.WriteLine($"scritto {output} ({new FileInfo(baseFile).Length:N0} -> {new FileInfo(output).Length:N0} byte). Contiene risorse Microsoft: solo uso locale, non pubblicarlo.");
        return 0;
    }

    static void RefuseWindows(string path)
    {
        var full = Path.GetFullPath(path);
        var win = Environment.GetFolderPath(Environment.SpecialFolder.Windows);
        if (full.StartsWith(win + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
            throw new InvalidOperationException("non scrivo mai nella cartella di Windows: " + full);
    }

    static byte[] Encode(int type, int pid, JsonElement v, RecipeSymbols sym, Palette pal)
    {
        var prop = sym.Names.Name(pid);
        var names = sym.Names;
        switch (type)
        {
            case TypeColor:
                if (pal == null && !(v.GetString() ?? "").StartsWith('#')) throw new FormatException($"{prop}: per i colori della palette serve \"palette\"");
                var c = pal != null ? pal.Eval(v.GetString(), 0) : Rgba.Parse(v.GetString());
                return new byte[] { c.R, c.G, c.B, 0 };
            case TypeBool:
                var b = v.ValueKind == JsonValueKind.True || (v.ValueKind == JsonValueKind.String && v.GetString() is "vero" or "true" or "1");
                return BitConverter.GetBytes(b ? 1 : 0);
            case TypeInt:
                return BitConverter.GetBytes(v.ValueKind == JsonValueKind.Number ? v.GetInt32() : int.Parse(v.GetString(), CultureInfo.InvariantCulture));
            case TypeEnum:
                if (v.ValueKind == JsonValueKind.Number) return BitConverter.GetBytes(v.GetInt32());
                var e = names.Enums.TryGetValue(prop, out var values) ? values.FirstOrDefault(kv => kv.Value.Equals(v.GetString(), StringComparison.OrdinalIgnoreCase)) : default;
                if (e.Value == null) throw new FormatException($"{prop}: valore sconosciuto {v}");
                return BitConverter.GetBytes(e.Key);
            default:
                throw new NotSupportedException($"{prop}: tipo {names.Name(type)} non ancora gestito dalle ricette");
        }
    }
}

// Names of parts, states and properties: from the SDK headers when present, numbers always accepted.
internal sealed class RecipeSymbols
{
    public readonly SdkNames Names;
    readonly Dictionary<string, int> symbols = new(StringComparer.OrdinalIgnoreCase);
    readonly HashSet<string> ambiguous = new(StringComparer.OrdinalIgnoreCase);
    readonly Dictionary<string, int> props = new(StringComparer.OrdinalIgnoreCase);

    public RecipeSymbols(SdkNames names)
    {
        Names = names;
        // a part/state name with two different values in the headers is refused
        foreach (var e in names.Enums.Values)
            foreach (var (v, n) in e)
                if (symbols.TryGetValue(n, out var old) && old != v) ambiguous.Add(n); else symbols[n] = v;
        foreach (var (k, v) in names.Tmt) props.TryAdd(v, k);
    }

    string NoSdk => Names.Source == null ? " (Windows SDK non trovato: usa la ricetta numerica)" : "";

    public int Symbol(string s, string what)
    {
        if (string.IsNullOrEmpty(s) || s == "0") return 0;
        if (int.TryParse(s, NumberStyles.Integer, CultureInfo.InvariantCulture, out var n)) return n;
        if (ambiguous.Contains(s)) throw new FormatException($"{what} '{s}' ambiguo negli header: usa il numero");
        return symbols.TryGetValue(s, out var v) ? v : throw new FormatException($"{what} sconosciuto: {s}{NoSdk}");
    }

    public int Prop(string s)
    {
        if (int.TryParse(s, NumberStyles.Integer, CultureInfo.InvariantCulture, out var n)) return n;
        return props.TryGetValue(s, out var v) ? v : throw new FormatException($"proprieta sconosciuta: {s}{NoSdk}");
    }
}
