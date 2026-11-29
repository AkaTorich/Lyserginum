using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace LyserginumFonts
{
    // A plain TrueType file: straight outlines only, no hinting. Tables: cmap glyf head hhea hmtx loca maxp name OS/2 post.
    class TrueType
    {
        public class Outline
        {
            public List<List<int[]>> Contours = new List<List<int[]>>();
            public int Advance;
        }

        public string Family = "Lyserginum Panel", Style = "Regular", Version = "Version 1.000";
        public List<Outline> Glyphs = new List<Outline>();          // glyph 0 is .notdef
        public Dictionary<int, int> CharToGlyph = new Dictionary<int, int>();
        public int Ascent = 905, Descent = 212, CapHeight = 716;

        // ---- big-endian writing

        class Writer
        {
            public readonly MemoryStream S = new MemoryStream();
            public void U8 (int v) { S.WriteByte ((byte) v); }
            public void U16 (int v) { U8 (v >> 8); U8 (v); }
            public void I16 (int v) { U16 (v & 0xffff); }
            public void U32 (uint v) { U16 ((int) (v >> 16)); U16 ((int) (v & 0xffff)); }
            public void I64 (long v) { U32 ((uint) (v >> 32)); U32 ((uint) v); }
            public void Tag (string t) { foreach (var c in t) U8 (c); }
            public void Pad() { while (S.Length % 4 != 0) U8 (0); }
            public byte[] Bytes() { return S.ToArray(); }
        }

        static uint Checksum (byte[] data)
        {
            uint sum = 0;
            for (int i = 0; i < data.Length; i += 4)
            {
                uint v = 0;
                for (int k = 0; k < 4; ++k)
                    v = (v << 8) | (i + k < data.Length ? data[i + k] : (uint) 0);
                sum += v;
            }
            return sum;
        }

        int XMin (Outline o) { return o.Contours.Count == 0 ? 0 : o.Contours.SelectMany (c => c).Min (p => p[0]); }
        int XMax (Outline o) { return o.Contours.Count == 0 ? 0 : o.Contours.SelectMany (c => c).Max (p => p[0]); }
        int YMin (Outline o) { return o.Contours.Count == 0 ? 0 : o.Contours.SelectMany (c => c).Min (p => p[1]); }
        int YMax (Outline o) { return o.Contours.Count == 0 ? 0 : o.Contours.SelectMany (c => c).Max (p => p[1]); }

        public byte[] Build()
        {
            var tables = new SortedDictionary<string, byte[]> (StringComparer.Ordinal);
            List<int> offsets;
            tables["glyf"] = Glyf (out offsets);
            tables["loca"] = Loca (offsets);
            tables["cmap"] = Cmap();
            tables["head"] = Head();
            tables["hhea"] = Hhea();
            tables["hmtx"] = Hmtx();
            tables["maxp"] = Maxp();
            tables["name"] = Name();
            tables["OS/2"] = Os2();
            tables["post"] = Post();

            var w = new Writer();
            int n = tables.Count, power = 1, log = 0;
            while (power * 2 <= n) { power *= 2; ++log; }
            w.U32 (0x00010000);
            w.U16 (n);
            w.U16 (power * 16);
            w.U16 (log);
            w.U16 (n * 16 - power * 16);
            long offset = 12 + 16 * n;
            foreach (var kv in tables)
            {
                w.Tag (kv.Key);
                w.U32 (Checksum (kv.Value));
                w.U32 ((uint) offset);
                w.U32 ((uint) kv.Value.Length);
                offset += (kv.Value.Length + 3) & ~3;
            }
            foreach (var kv in tables)
            {
                w.S.Write (kv.Value, 0, kv.Value.Length);
                w.Pad();
            }
            var file = w.Bytes();

            // head.checkSumAdjustment makes the whole file sum to B1B0AFBA
            uint adjust = 0xB1B0AFBA - Checksum (file);
            int headOffset = 0;
            for (int i = 0; i < n; ++i)
                if (Encoding.ASCII.GetString (file, 12 + 16 * i, 4) == "head")
                    headOffset = (int) ((uint) file[12 + 16 * i + 8] << 24 | (uint) file[12 + 16 * i + 9] << 16 | (uint) file[12 + 16 * i + 10] << 8 | file[12 + 16 * i + 11]);
            file[headOffset + 8] = (byte) (adjust >> 24);
            file[headOffset + 9] = (byte) (adjust >> 16);
            file[headOffset + 10] = (byte) (adjust >> 8);
            file[headOffset + 11] = (byte) adjust;
            return file;
        }

        byte[] Glyf (out List<int> offsets)
        {
            var w = new Writer();
            offsets = new List<int>();
            foreach (var g in Glyphs)
            {
                offsets.Add ((int) w.S.Length);
                if (g.Contours.Count == 0)
                    continue;
                w.I16 (g.Contours.Count);
                w.I16 (XMin (g)); w.I16 (YMin (g)); w.I16 (XMax (g)); w.I16 (YMax (g));
                int end = -1;
                foreach (var c in g.Contours) { end += c.Count; w.U16 (end); }
                w.U16 (0);   // no instructions
                var points = g.Contours.SelectMany (c => c).ToList();
                foreach (var p in points) w.U8 (0x01);   // on the curve, full 16-bit deltas
                int last = 0;
                foreach (var p in points) { w.I16 (p[0] - last); last = p[0]; }
                last = 0;
                foreach (var p in points) { w.I16 (p[1] - last); last = p[1]; }
                w.Pad();
            }
            offsets.Add ((int) w.S.Length);
            return w.Bytes();
        }

        byte[] Loca (List<int> offsets)
        {
            var w = new Writer();
            foreach (var o in offsets) w.U32 ((uint) o);
            return w.Bytes();
        }

        byte[] Cmap()
        {
            var chars = CharToGlyph.Keys.Where (c => c < 0xffff).OrderBy (c => c).ToList();
            int segs = chars.Count + 1;
            var w = new Writer();
            w.U16 (0); w.U16 (1);              // version, one encoding
            w.U16 (3); w.U16 (1); w.U32 (12);  // Windows, Unicode BMP
            int length = 16 + segs * 8;
            int power = 1, log = 0;
            while (power * 2 <= segs) { power *= 2; ++log; }
            w.U16 (4); w.U16 (length); w.U16 (0);
            w.U16 (segs * 2); w.U16 (power * 2); w.U16 (log); w.U16 (segs * 2 - power * 2);
            foreach (var c in chars) w.U16 (c);
            w.U16 (0xffff);
            w.U16 (0);
            foreach (var c in chars) w.U16 (c);
            w.U16 (0xffff);
            foreach (var c in chars) w.U16 ((CharToGlyph[c] - c) & 0xffff);
            w.U16 (1);
            foreach (var c in chars) w.U16 (0);
            w.U16 (0);
            return w.Bytes();
        }

        byte[] Head()
        {
            var w = new Writer();
            long seconds = (long) (new DateTime (2026, 11, 10) - new DateTime (1904, 1, 1)).TotalSeconds;
            w.U32 (0x00010000); w.U32 (0x00010000); w.U32 (0); w.U32 (0x5F0F3CF5);
            w.U16 (0x000B); w.U16 (1000);
            w.I64 (seconds); w.I64 (seconds);
            w.I16 (Glyphs.Min (g => XMin (g))); w.I16 (Glyphs.Min (g => YMin (g)));
            w.I16 (Glyphs.Max (g => XMax (g))); w.I16 (Glyphs.Max (g => YMax (g)));
            w.U16 (0); w.U16 (8); w.I16 (2); w.I16 (1); w.I16 (0);
            return w.Bytes();
        }

        byte[] Hhea()
        {
            var w = new Writer();
            w.U32 (0x00010000);
            w.I16 (Ascent); w.I16 (-Descent); w.I16 (0);
            w.U16 (Glyphs.Max (g => g.Advance));
            w.I16 (Glyphs.Where (g => g.Contours.Count > 0).Min (g => XMin (g)));
            w.I16 (Glyphs.Where (g => g.Contours.Count > 0).Min (g => g.Advance - XMax (g)));
            w.I16 (Glyphs.Max (g => XMax (g)));
            w.I16 (100); w.I16 (12); w.I16 (0);   // the caret leans like the letters
            for (int i = 0; i < 4; ++i) w.I16 (0);
            w.I16 (0);
            w.U16 (Glyphs.Count);
            return w.Bytes();
        }

        byte[] Hmtx()
        {
            var w = new Writer();
            foreach (var g in Glyphs) { w.U16 (g.Advance); w.I16 (XMin (g)); }
            return w.Bytes();
        }

        byte[] Maxp()
        {
            var w = new Writer();
            w.U32 (0x00010000);
            w.U16 (Glyphs.Count);
            w.U16 (Glyphs.Max (g => g.Contours.Sum (c => c.Count)));
            w.U16 (Glyphs.Max (g => g.Contours.Count));
            w.U16 (0); w.U16 (0); w.U16 (2);
            for (int i = 0; i < 7; ++i) w.U16 (0);
            w.U16 (0); w.U16 (0);
            return w.Bytes();
        }

        byte[] Name()
        {
            var names = new[] {
                Tuple.Create (0, "Drawn for the O.V.K plugins"), Tuple.Create (1, Family), Tuple.Create (2, Style),
                Tuple.Create (3, Family + " " + Style + " 1.0"), Tuple.Create (4, Family), Tuple.Create (5, Version),
                Tuple.Create (6, Family + "-" + Style) };
            var w = new Writer();
            var strings = new MemoryStream();
            w.U16 (0); w.U16 (names.Length); w.U16 (6 + 12 * names.Length);
            foreach (var n in names)
            {
                var bytes = Encoding.BigEndianUnicode.GetBytes (n.Item2);
                w.U16 (3); w.U16 (1); w.U16 (0x0409); w.U16 (n.Item1);
                w.U16 (bytes.Length); w.U16 ((int) strings.Length);
                strings.Write (bytes, 0, bytes.Length);
            }
            var s = strings.ToArray();
            w.S.Write (s, 0, s.Length);
            return w.Bytes();
        }

        byte[] Os2()
        {
            var w = new Writer();
            var codes = CharToGlyph.Keys.ToList();
            w.U16 (4);
            w.I16 ((int) Glyphs.Where (g => g.Advance > 0).Average (g => g.Advance));
            w.U16 (400); w.U16 (5); w.U16 (0);
            w.I16 (650); w.I16 (600); w.I16 (0); w.I16 (75);     // subscript
            w.I16 (650); w.I16 (600); w.I16 (0); w.I16 (350);    // superscript
            w.I16 (50); w.I16 (380);                             // strikeout
            w.I16 (0);
            for (int i = 0; i < 10; ++i) w.U8 (0);              // panose
            w.U32 (1); w.U32 (0); w.U32 (0); w.U32 (0);        // Basic Latin
            w.Tag ("OVK ");
            w.U16 (0x0040);                                      // regular
            w.U16 (codes.Min()); w.U16 (codes.Max());
            w.I16 (Ascent - 100); w.I16 (-Descent); w.I16 (100);
            w.U16 (Ascent); w.U16 (Descent);
            w.U32 (1); w.U32 (0);                                // Latin 1
            w.I16 (CapHeight); w.I16 (CapHeight);
            w.U16 (0); w.U16 (32); w.U16 (1);
            return w.Bytes();
        }

        byte[] Post()
        {
            var w = new Writer();
            w.U32 (0x00030000);
            w.U32 (unchecked ((uint) (int) (-6.84 * 65536)));   // the lean, in degrees
            w.I16 (-100); w.I16 (50);
            w.U32 (0); w.U32 (0); w.U32 (0); w.U32 (0); w.U32 (0);
            return w.Bytes();
        }
    }
}
