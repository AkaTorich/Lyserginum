using System.Collections.Generic;

// Every letter of Lyserginum Panel, as the axes the pen follows (Pen.cs). A squared technical sans of one stroke
// width: bowls are rectangles with rounded corners, diagonals are cut level at the lines they stand on.
// Metrics: capitals 700 high, small letters 500, ascenders 730, descenders -190. An axis runs in the middle of its
// stroke, so a bar on the baseline has its axis at y = 46 and a bar under the cap line at y = 654.
namespace LyserginumFonts
{
    class Glyph
    {
        public char Char;
        public int Advance;
        public readonly List<Stroke> Strokes = new List<Stroke>();
    }

    static class Glyphs
    {
        const double H = Pen.Width / 2;             // half the nib
        const double Cap = 700, X = 500, Asc = 730, Desc = -190;
        const double L = 110;                       // the left stem's axis: 64 of side bearing and half the nib
        const double T = Cap - H, B = H, M = 350;   // axes of the top bar, the bottom bar, the middle bar
        const double TX = X - H;                    // the top bar of a small letter
        const double R = 130, RS = 110;             // corner radii of capitals and of small letters

        // An open stroke through x, y, radius triples
        static Stroke O (params double[] v) { return Make (v, false, false); }
        // A closed one
        static Stroke C (params double[] v) { return Make (v, true, false); }
        // An open one with ends square to it (signs)
        static Stroke Q (params double[] v) { return Make (v, false, true); }

        static Stroke Make (double[] v, bool closed, bool square)
        {
            var s = new Stroke { Closed = closed, SquareEnds = square };
            for (int i = 0; i + 2 < v.Length; i += 3)
                s.Points.Add (new[] { v[i], v[i + 1], v[i + 2] });
            return s;
        }

        // A glyph whose right stem's axis is at r: the advance leaves the same room on both sides
        static Glyph G (char c, double r, params Stroke[] strokes)
        {
            var g = new Glyph { Char = c, Advance = (int) (r + L) };
            g.Strokes.AddRange (strokes);
            return g;
        }

        // A glyph with its advance given outright
        static Glyph A (char c, int advance, params Stroke[] strokes)
        {
            var g = new Glyph { Char = c, Advance = advance };
            g.Strokes.AddRange (strokes);
            return g;
        }

        public static IEnumerable<Glyph> All()
        {
            double r;

            // ---- capitals
            r = 530;
            yield return G ('A', r, O (L - 14, 0, 0, 320, 690, 0, r + 14, 0, 0), O (172, 220, 0, 468, 220, 0));
            r = 510;
            yield return G ('B', r, C (L, M, 0, L, T, 0, 470, T, 110, 470, M, 110), C (L, B, 0, L, M, 0, r, M, 120, r, B, 120));
            yield return G ('C', r, O (r, 500, 0, r, T, R, L, T, R, L, B, R, r, B, R, r, 200, 0));
            r = 530;
            yield return G ('D', r, C (L, B, 0, L, T, 0, r, T, 170, r, B, 170));
            r = 480;
            yield return G ('E', r, O (r, T, 0, L, T, 0, L, B, 0, r, B, 0), O (L, M, 0, 440, M, 0));
            r = 470;
            yield return G ('F', r, O (r, T, 0, L, T, 0, L, 0, 0), O (L, M, 0, 430, M, 0));
            r = 520;
            yield return G ('G', r, O (r, 500, 0, r, T, R, L, T, R, L, B, R, r, B, R, r, 330, 0, 330, 330, 0));
            r = 530;
            yield return G ('H', r, O (L, 0, 0, L, Cap, 0), O (r, 0, 0, r, Cap, 0), O (L, M, 0, r, M, 0));
            yield return A ('I', 220, O (L, 0, 0, L, Cap, 0));
            r = 430;
            yield return G ('J', r, O (r, Cap, 0, r, B, R, L - 20, B, R, L - 20, 220, 0));
            r = 510;
            yield return G ('K', r, O (L, 0, 0, L, Cap, 0), O (r + 6, Cap, 0, L + 20, 320, 0), O (250, 410, 0, r + 16, 0, 0));
            r = 450;
            yield return G ('L', r, O (L, Cap, 0, L, B, 0, r, B, 0));
            r = 620;
            yield return G ('M', r, O (L, 0, 0, L, 690, 0, 365, 190, 0, r, 690, 0, r, 0, 0));
            r = 540;
            yield return G ('N', r, O (L, 0, 0, L, 690, 0, r, 10, 0, r, Cap, 0));
            yield return G ('O', r, C (L, B, 140, L, T, 140, r, T, 140, r, B, 140));
            r = 510;
            yield return G ('P', r, O (L, 0, 0, L, T, 0, r, T, 120, r, 300, 120, L, 300, 0));
            r = 540;
            yield return G ('Q', r, C (L, B, 140, L, T, 140, r, T, 140, r, B, 140), O (380, 170, 0, r + 30, -70, 0));
            r = 510;
            yield return G ('R', r, O (L, 0, 0, L, T, 0, r, T, 120, r, 320, 120, L, 320, 0), O (330, 320, 0, r + 12, 0, 0));
            r = 500;
            yield return G ('S', r, O (r, 530, 0, r, T, R, L, T, R, L, M, R, r, M, R, r, B, R, L, B, R, L, 170, 0));
            yield return A ('T', 560, O (40, T, 0, 520, T, 0), O (280, 0, 0, 280, T, 0));
            r = 530;
            yield return G ('U', r, O (L, Cap, 0, L, B, 140, r, B, 140, r, Cap, 0));
            yield return G ('V', r, O (L - 20, Cap, 0, 320, 10, 0, r + 20, Cap, 0));
            r = 770;
            yield return G ('W', r, O (L - 20, Cap, 0, 255, 10, 0, 440, 560, 0, 625, 10, 0, r + 20, Cap, 0));
            r = 510;
            yield return G ('X', r, O (L - 10, Cap, 0, r + 10, 0, 0), O (r + 10, Cap, 0, L - 10, 0, 0));
            yield return G ('Y', r, O (L - 20, Cap, 0, 310, 320, 0, r + 20, Cap, 0), O (310, 0, 0, 310, 330, 0));
            r = 490;
            yield return G ('Z', r, O (L - 10, T, 0, r, T, 0, L, B, 0, r + 10, B, 0));

            // ---- small letters
            r = 440;
            yield return G ('a', r, O (L, 390, 0, L, TX, 100, r, TX, 100, r, 0, 0), C (L, B, 90, L, 290, 90, r, 290, 0, r, B, 0));
            yield return G ('b', r, O (L, 0, 0, L, Asc, 0), C (L, B, 0, L, TX, 0, r, TX, RS, r, B, RS));
            r = 410;
            yield return G ('c', r, O (r, 360, 0, r, TX, RS, L, TX, RS, L, B, RS, r, B, RS, r, 140, 0));
            r = 440;
            yield return G ('d', r, O (r, 0, 0, r, Asc, 0), C (L, B, RS, L, TX, RS, r, TX, 0, r, B, 0));
            yield return G ('e', r, O (L, 250, 0, r, 250, 0, r, TX, RS, L, TX, RS, L, B, RS, r, B, RS, r, 130, 0));
            yield return A ('f', 350, O (170, 0, 0, 170, 684, 100, 330, 684, 0), O (60, TX, 0, 320, TX, 0));
            yield return G ('g', r, C (L, B, RS, L, TX, RS, r, TX, 0, r, B, 0), O (r, X, 0, r, -144, RS, L, -144, RS, L, -50, 0));
            yield return G ('h', r, O (L, 0, 0, L, Asc, 0), O (L, TX, 0, r, TX, RS, r, 0, 0));
            yield return A ('i', 220, O (L, 0, 0, L, X, 0), O (L, 590, 0, L, Cap, 0));
            yield return A ('j', 250, O (140, X, 0, 140, -144, 100, 10, -144, 0), O (140, 590, 0, 140, Cap, 0));
            r = 420;
            yield return G ('k', r, O (L, 0, 0, L, Asc, 0), O (r + 6, X, 0, L + 20, 215, 0), O (235, 290, 0, r + 16, 0, 0));
            yield return A ('l', 220, O (L, 0, 0, L, Asc, 0));
            r = 700;
            yield return G ('m', r, O (L, 0, 0, L, X, 0), O (L, TX, 0, 405, TX, 100, 405, 0, 0), O (405, TX, 0, r, TX, 100, r, 0, 0));
            r = 440;
            yield return G ('n', r, O (L, 0, 0, L, X, 0), O (L, TX, 0, r, TX, RS, r, 0, 0));
            yield return G ('o', r, C (L, B, RS, L, TX, RS, r, TX, RS, r, B, RS));
            yield return G ('p', r, O (L, Desc, 0, L, X, 0), C (L, B, 0, L, TX, 0, r, TX, RS, r, B, RS));
            yield return G ('q', r, O (r, Desc, 0, r, X, 0), C (L, B, RS, L, TX, RS, r, TX, 0, r, B, 0));
            yield return A ('r', 390, O (L, 0, 0, L, X, 0), O (L, TX, 0, 350, TX, 0));
            r = 410;
            yield return G ('s', r, O (r, 370, 0, r, TX, 95, L, TX, 95, L, 250, 95, r, 250, 95, r, B, 95, L, B, 95, L, 130, 0));
            yield return A ('t', 350, O (170, 650, 0, 170, B, 100, 330, B, 0), O (60, TX, 0, 320, TX, 0));
            r = 440;
            yield return G ('u', r, O (L, X, 0, L, B, RS, r, B, 0), O (r, 0, 0, r, X, 0));
            r = 420;
            yield return G ('v', r, O (L - 20, X, 0, 265, 8, 0, r + 20, X, 0));
            r = 640;
            yield return G ('w', r, O (L - 20, X, 0, 222, 8, 0, 375, 400, 0, 528, 8, 0, r + 20, X, 0));
            r = 410;
            yield return G ('x', r, O (L - 10, X, 0, r + 10, 0, 0), O (r + 10, X, 0, L - 10, 0, 0));
            r = 420;
            yield return G ('y', r, O (L - 20, X, 0, 268, 40, 0), O (r + 20, X, 0, 170, Desc, 0));
            r = 400;
            yield return G ('z', r, O (L - 6, TX, 0, r, TX, 0, L, B, 0, r + 10, B, 0));

            // ---- figures: all the same width
            r = 470;
            yield return G ('0', r, C (L, B, 120, L, T, 120, r, T, 120, r, B, 120));
            yield return G ('1', r, O (165, 540, 0, 310, 690, 0, 310, 0, 0));
            yield return G ('2', r, O (L, 540, 0, L, T, 110, r, T, 110, r, M, 110, L, M, 110, L, B, 0, r, B, 0));
            yield return G ('3', r, O (L, 560, 0, L, T, 110, r, T, 110, r, B, 110, L, B, 110, L, 150, 0), O (250, M, 0, r, M, 0));
            yield return G ('4', r, O (400, 690, 0, L - 6, 210, 0, r + 36, 210, 0), O (400, 0, 0, 400, Cap, 0));
            yield return G ('5', r, O (r, T, 0, L, T, 0, L, 400, 0, r, 400, 120, r, B, 120, L, B, 120, L, 160, 0));
            yield return G ('6', r, O (r, 540, 0, r, T, 110, L, T, 110, L, B, 110, r, B, 110, r, 400, 110, L, 400, 0));
            yield return G ('7', r, O (L, T, 0, r, T, 0, 250, 0, 0));
            yield return G ('8', r, C (L + 14, M, 100, L + 14, T, 100, r - 14, T, 100, r - 14, M, 100), C (L, B, 110, L, M, 110, r, M, 110, r, B, 110));
            yield return G ('9', r, O (L, 160, 0, L, B, 110, r, B, 110, r, T, 110, L, T, 110, L, 300, 110, r, 300, 0));

            // ---- signs
            yield return A (' ', 260);
            yield return A ('.', 220, O (L, 0, 0, L, 110, 0));
            yield return A (',', 220, O (L, 110, 0, L, 10, 0, L - 52, -120, 0));
            yield return A (':', 220, O (L, 0, 0, L, 110, 0), O (L, 390, 0, L, X, 0));
            yield return A (';', 220, O (L, 110, 0, L, 10, 0, L - 52, -120, 0), O (L, 390, 0, L, X, 0));
            yield return A ('\'', 200, O (100, 480, 0, 100, Cap, 0));
            yield return A ('"', 360, O (100, 480, 0, 100, Cap, 0), O (260, 480, 0, 260, Cap, 0));
            yield return A ('`', 320, Q (90, 720, 0, 220, 590, 0));
            yield return A ('!', 220, O (L, 230, 0, L, Cap, 0), O (L, 0, 0, L, 110, 0));
            r = 420;
            yield return G ('?', r, O (L, 540, 0, L, T, 110, r, T, 110, r, 390, 100, 265, 390, 60, 265, 240, 0), O (265, 0, 0, 265, 110, 0));
            yield return A ('-', 360, O (60, 270, 0, 300, 270, 0));
            yield return A ('+', 540, O (70, 300, 0, 470, 300, 0), O (270, 100, 0, 270, 500, 0));
            yield return A ('/', 340, O (300, 720, 0, 40, -20, 0));
            yield return A ('\\', 340, O (40, 720, 0, 300, -20, 0));
            yield return A ('%', 770, C (106, 420, 70, 106, 654, 70, 300, 654, 70, 300, 420, 70),
                                     C (470, 46, 70, 470, 280, 70, 664, 280, 70, 664, 46, 70), O (590, 710, 0, 180, -10, 0));
            yield return A ('(', 300, O (250, 750, 0, 120, 600, 90, 120, -40, 90, 250, -190, 0));
            yield return A (')', 300, O (50, 750, 0, 180, 600, 90, 180, -40, 90, 50, -190, 0));
            yield return A ('[', 300, O (250, 704, 0, L, 704, 0, L, -144, 0, 250, -144, 0));
            yield return A (']', 300, O (50, 704, 0, 190, 704, 0, 190, -144, 0, 50, -144, 0));
            yield return A ('<', 540, Q (450, 520, 0, 90, 300, 0, 450, 80, 0));
            yield return A ('>', 540, Q (90, 520, 0, 450, 300, 0, 90, 80, 0));
            yield return A ('=', 540, O (70, 390, 0, 470, 390, 0), O (70, 210, 0, 470, 210, 0));
            yield return A ('_', 560, O (0, -110, 0, 560, -110, 0));
            yield return A ('*', 440, Q (220, 410, 0, 220, 670, 0), Q (107, 475, 0, 333, 605, 0), Q (107, 605, 0, 333, 475, 0));
            yield return A ('#', 610, O (230, Cap, 0, 180, 0, 0), O (430, Cap, 0, 380, 0, 0), O (60, 470, 0, 560, 470, 0), O (40, 230, 0, 540, 230, 0));
            r = 500;
            yield return G ('$', r, O (r, 530, 0, r, 624, 110, L, 624, 110, L, M, 110, r, M, 110, r, 76, 110, L, 76, 110, L, 170, 0),
                                    O (305, -70, 0, 305, 770, 0));
            yield return A ('&', 640, O (560, 0, 0, 180, 470, 0, 180, T, 90, 410, T, 90, 410, 470, 0, L, 210, 0, L, B, 110, 440, B, 110, 560, 300, 0));
            yield return A ('@', 880, O (660, -30, 0, L, -30, 170, L, 690, 170, 770, 690, 170, 770, 150, 90, 580, 150, 0),
                                     C (330, 150, 80, 330, 470, 80, 580, 470, 0, 580, 150, 0));
            yield return A ('^', 500, Q (90, 420, 0, 250, 690, 0, 410, 420, 0));
            yield return A ('|', 220, O (L, Desc, 0, L, Asc, 0));
            yield return A ('~', 500, O (70, 250, 0, 70, 340, 60, 250, 340, 60, 250, 250, 60, 430, 250, 60, 430, 340, 0));
            yield return A ('°', 420, C (116, 470, 70, 116, 654, 70, 300, 654, 70, 300, 470, 70));
            yield return A ('×', 560, Q (120, 130, 0, 440, 450, 0), Q (120, 450, 0, 440, 130, 0));
            r = 440;
            yield return G ('µ', r, O (L, Desc, 0, L, X, 0), O (L, B, 0, r, B, 0), O (r, 0, 0, r, X, 0));
            yield return A ('±', 540, O (70, 380, 0, 470, 380, 0), O (270, 200, 0, 270, 560, 0), O (70, 60, 0, 470, 60, 0));
            yield return A ('·', 220, O (L, 250, 0, L, 360, 0));
        }
    }
}
