using System;
using System.Collections.Generic;

// The pen that draws Lyserginum Panel. A letter is given by its axes: strokes of straight runs, each corner either sharp
// or rounded with a radius. The pen first rounds the corners (an arc touching both runs), then walks along the axis
// with a flat nib `Width` wide and leaves the outline:
//   - at a sharp corner the two edges meet in a point (a mitre) unless the point would stick out further than
//     MitreLimit half-widths: then the corner is cut flat (the apex of A, V, W, M, N);
//   - the end of a slanted stroke is cut level, along the line it stands on, not square to the stroke;
//   - a closed stroke leaves two outlines, the outer one and the hole.
// Units: 1000 to the em, y up, the baseline at 0.
namespace LyserginumFonts
{
    class Stroke
    {
        public readonly List<double[]> Points = new List<double[]>();   // x, y, corner radius
        public bool Closed;
        public bool SquareEnds;                 // ends square to the stroke even when it slants (signs)
        public double Width = Pen.Width;
    }

    static class Pen
    {
        public const double Width = 92;         // the nib: stems and bars alike
        public const double MitreLimit = 3.0;

        static double Len (double x, double y) { return Math.Sqrt (x * x + y * y); }

        // The axis with its corners rounded, as a run of points
        static List<double[]> Rounded (Stroke s)
        {
            var p = s.Points;
            int n = p.Count;
            var result = new List<double[]>();
            for (int i = 0; i < n; ++i)
            {
                bool end = ! s.Closed && (i == 0 || i == n - 1);
                double r = p[i][2];
                if (end || r <= 0)
                {
                    result.Add (new[] { p[i][0], p[i][1] });
                    continue;
                }
                var a = p[(i + n - 1) % n];
                var c = p[(i + 1) % n];
                double d1x = a[0] - p[i][0], d1y = a[1] - p[i][1], d2x = c[0] - p[i][0], d2y = c[1] - p[i][1];
                double l1 = Len (d1x, d1y), l2 = Len (d2x, d2y);
                d1x /= l1; d1y /= l1; d2x /= l2; d2y /= l2;
                double angle = Math.Acos (Math.Max (-1, Math.Min (1, d1x * d2x + d1y * d2y)));
                if (angle > Math.PI * 0.99)
                {
                    result.Add (new[] { p[i][0], p[i][1] });
                    continue;
                }
                // a run shared with another rounded corner gives each of them half of itself
                bool aRound = a[2] > 0 && (s.Closed || (i - 1) > 0);
                bool cRound = c[2] > 0 && (s.Closed || (i + 1) < n - 1);
                double tangent = r / Math.Tan (angle / 2);
                tangent = Math.Min (tangent, Math.Min (l1 * (aRound ? 0.5 : 1.0), l2 * (cRound ? 0.5 : 1.0)));
                double radius = tangent * Math.Tan (angle / 2);
                double bx = d1x + d2x, by = d1y + d2y, bl = Len (bx, by);
                double cx = p[i][0] + bx / bl * radius / Math.Sin (angle / 2), cy = p[i][1] + by / bl * radius / Math.Sin (angle / 2);
                double a0 = Math.Atan2 (p[i][1] + d1y * tangent - cy, p[i][0] + d1x * tangent - cx);
                double a1 = Math.Atan2 (p[i][1] + d2y * tangent - cy, p[i][0] + d2x * tangent - cx);
                double sweep = a1 - a0;
                while (sweep > Math.PI) sweep -= 2 * Math.PI;
                while (sweep < -Math.PI) sweep += 2 * Math.PI;
                int steps = Math.Max (2, (int) Math.Ceiling (Math.Abs (sweep) / (5.0 * Math.PI / 180.0)));
                for (int k = 0; k <= steps; ++k)
                {
                    double t = a0 + sweep * k / steps;
                    result.Add (new[] { cx + radius * Math.Cos (t), cy + radius * Math.Sin (t) });
                }
            }
            // an arc that begins where a run ends repeats that point: a point is kept once
            var clean = new List<double[]>();
            foreach (var q in result)
                if (clean.Count == 0 || Len (q[0] - clean[clean.Count - 1][0], q[1] - clean[clean.Count - 1][1]) > 0.01)
                    clean.Add (q);
            if (s.Closed && clean.Count > 1 && Len (clean[0][0] - clean[clean.Count - 1][0], clean[0][1] - clean[clean.Count - 1][1]) <= 0.01)
                clean.RemoveAt (clean.Count - 1);
            return clean;
        }

        // The outlines the nib leaves along a stroke
        public static void Draw (Stroke s, List<List<int[]>> contours)
        {
            var p = Rounded (s);
            int n = p.Count;
            if (n < 2)
                return;
            double h = s.Width / 2;
            var left = new List<double[]>();
            var right = new List<double[]>();

            for (int i = 0; i < n; ++i)
            {
                bool first = ! s.Closed && i == 0, last = ! s.Closed && i == n - 1;
                var prev = p[(i + n - 1) % n];
                var next = p[(i + 1) % n];
                double inx = p[i][0] - prev[0], iny = p[i][1] - prev[1], outx = next[0] - p[i][0], outy = next[1] - p[i][1];
                if (first) { inx = outx; iny = outy; }
                if (last) { outx = inx; outy = iny; }
                double li = Len (inx, iny), lo = Len (outx, outy);
                inx /= li; iny /= li; outx /= lo; outy /= lo;

                if (first || last)
                {
                    double nx = -iny, ny = inx;
                    double shift = 0;
                    // a slanted stroke's end is cut level: the corners slide along the stroke to the end's height
                    if (! s.SquareEnds && Math.Abs (iny) > 0.5 && Math.Abs (inx) > 1e-6)
                        shift = ny * h / iny;
                    left.Add (new[] { p[i][0] + nx * h - shift * inx, p[i][1] + ny * h - shift * iny });
                    right.Add (new[] { p[i][0] - nx * h + shift * inx, p[i][1] - ny * h + shift * iny });
                    continue;
                }

                double n1x = -iny, n1y = inx, n2x = -outy, n2y = outx;
                double mx = n1x + n2x, my = n1y + n2y, ml = Len (mx, my);
                if (ml < 1e-9)
                {
                    left.Add (new[] { p[i][0] + n1x * h, p[i][1] + n1y * h });
                    right.Add (new[] { p[i][0] - n1x * h, p[i][1] - n1y * h });
                    continue;
                }
                mx /= ml; my /= ml;
                double factor = 1.0 / Math.Max (1e-6, mx * n1x + my * n1y);
                double cross = inx * outy - iny * outx;        // > 0: a turn to the left, the right side is the outer one
                var mitreLeft = new[] { p[i][0] + mx * h * factor, p[i][1] + my * h * factor };
                var mitreRight = new[] { p[i][0] - mx * h * factor, p[i][1] - my * h * factor };
                if (factor <= MitreLimit)
                {
                    left.Add (mitreLeft);
                    right.Add (mitreRight);
                }
                else if (cross > 0)
                {
                    left.Add (mitreLeft);
                    right.Add (new[] { p[i][0] - n1x * h, p[i][1] - n1y * h });
                    right.Add (new[] { p[i][0] - n2x * h, p[i][1] - n2y * h });
                }
                else
                {
                    left.Add (new[] { p[i][0] + n1x * h, p[i][1] + n1y * h });
                    left.Add (new[] { p[i][0] + n2x * h, p[i][1] + n2y * h });
                    right.Add (mitreRight);
                }
            }

            if (s.Closed)
            {
                bool leftOuter = Math.Abs (Area (left)) > Math.Abs (Area (right));
                contours.Add (Place (leftOuter ? left : right, false));
                contours.Add (Place (leftOuter ? right : left, true));
            }
            else
            {
                right.Reverse();
                left.AddRange (right);
                contours.Add (Place (left, false));
            }
        }

        static double Area (List<double[]> points)
        {
            double area = 0;
            for (int i = 0; i < points.Count; ++i)
            {
                var a = points[i];
                var b = points[(i + 1) % points.Count];
                area += a[0] * b[1] - b[0] * a[1];
            }
            return area / 2;
        }

        // Rounded to font units; filled outlines clockwise and holes anticlockwise (TrueType's rule)
        static List<int[]> Place (List<double[]> shape, bool hole)
        {
            var points = new List<int[]>();
            foreach (var p in shape)
            {
                var q = new[] { (int) Math.Round (p[0]), (int) Math.Round (p[1]) };
                if (points.Count == 0 || points[points.Count - 1][0] != q[0] || points[points.Count - 1][1] != q[1])
                    points.Add (q);
            }
            if (points.Count > 1 && points[0][0] == points[points.Count - 1][0] && points[0][1] == points[points.Count - 1][1])
                points.RemoveAt (points.Count - 1);
            double area = 0;
            for (int i = 0; i < points.Count; ++i)
            {
                var a = points[i];
                var b = points[(i + 1) % points.Count];
                area += (double) a[0] * b[1] - (double) b[0] * a[1];
            }
            if ((area > 0) != hole)
                points.Reverse();
            return points;
        }
    }
}
