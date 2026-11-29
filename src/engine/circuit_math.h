// Lyserginum: the small mathematics the circuit model needs: a diode behind a resistor, a pot's two halves, a taper,
// and linear networks of a few capacitors written as state equations and stepped with the trapezoidal rule.
#pragma once

#include "parts.h"

#include <algorithm>
#include <cmath>

#if defined (_M_X64) || defined (__SSE2__)
 #include <emmintrin.h>
#endif

namespace lyserginum
{
    // The exponential, asked for millions of times a second by the junctions of the model. The argument is split
    // into a power of two, one of 64 steps of a 64th of an octave (a table) and a remainder under ln 2 / 128, whose
    // exponential is a short polynomial. Right to a few parts in 1e11: far finer than any part value here.
    struct ExpTable
    {
        double step[64];
        ExpTable()
        {
            for (int i = 0; i < 64; ++i)
                step[i] = std::exp2 (i / 64.0);
        }
    };
    inline const ExpTable kExpTable;

    inline double fastExp (double x)
    {
        x = std::clamp (x, -700.0, 700.0);
        const double scaled = x * 92.33248261689366;            // 64 / ln 2
        const int n = (int) (scaled + (scaled >= 0.0 ? 0.5 : -0.5));
        const double r = (x - n * 0.01083042469326755963) - n * 2.9815648332352628e-12;    // ln 2 / 64, in two parts
        const double p = 1.0 + r + r * r * (0.5 + r * (1.0 / 6.0));
        union { double d; long long i; } two;
        two.i = (long long) ((n >> 6) + 1023) << 52;
        return p * kExpTable.step[n & 63] * two.d;
    }

    // The logarithm of a positive number, the same way: the exponent, one of 128 steps of the mantissa (a table),
    // and a short series for what is left.
    struct LogTable
    {
        double inverse[128], log[128];
        LogTable()
        {
            for (int i = 0; i < 128; ++i)
            {
                const double middle = 1.0 + (i + 0.5) / 128.0;
                inverse[i] = 1.0 / middle;
                log[i] = std::log (middle);
            }
        }
    };
    inline const LogTable kLogTable;

    inline double fastLog (double x)
    {
        union { double d; long long i; } u;
        u.d = x;
        const int exponent = (int) ((u.i >> 52) & 0x7ff) - 1023;
        const int j = (int) ((u.i >> 45) & 127);
        u.i = (u.i & 0x000fffffffffffffLL) | 0x3ff0000000000000LL;
        const double t = u.d * kLogTable.inverse[j] - 1.0;          // under 1 / 256 either way
        return exponent * 0.6931471805599453 + kLogTable.log[j] + t * (1.0 - t * (0.5 - t * (1.0 / 3.0)));
    }

    inline double fastLog1p (double x)
    {
        return std::abs (x) < 1e-4 ? x * (1.0 - 0.5 * x) : fastLog (1.0 + x);
    }

    // tanh through one exponential
    inline double fastTanh (double x)
    {
        if (x > 18.0) return 1.0;
        if (x < -18.0) return -1.0;
        const double e = fastExp (2.0 * x);
        return (e - 1.0) / (e + 1.0);
    }

    // Two at once, the same arithmetic side by side: the filter asks for six at every pass of its solver
    inline void fastTanhPair (double a, double b, double& ta, double& tb)
    {
       #if defined (_M_X64) || defined (__SSE2__)
        const __m128d limit = _mm_set1_pd (18.0);
        __m128d x = _mm_set_pd (b, a);
        x = _mm_max_pd (_mm_min_pd (x, limit), _mm_sub_pd (_mm_setzero_pd(), limit));
        x = _mm_add_pd (x, x);
        const __m128d scaled = _mm_mul_pd (x, _mm_set1_pd (92.33248261689366));
        const __m128i n = _mm_cvtpd_epi32 (scaled);                         // to the nearest whole number
        const __m128d nd = _mm_cvtepi32_pd (n);
        const __m128d r = _mm_sub_pd (_mm_sub_pd (x, _mm_mul_pd (nd, _mm_set1_pd (0.01083042469326755963))),
                                      _mm_mul_pd (nd, _mm_set1_pd (2.9815648332352628e-12)));
        const __m128d half = _mm_set1_pd (0.5), one = _mm_set1_pd (1.0);
        const __m128d p = _mm_add_pd (_mm_add_pd (one, r),
                                      _mm_mul_pd (_mm_mul_pd (r, r), _mm_add_pd (half, _mm_mul_pd (r, _mm_set1_pd (1.0 / 6.0)))));
        const int n0 = _mm_cvtsi128_si32 (n), n1 = _mm_cvtsi128_si32 (_mm_srli_si128 (n, 4));
        union { double d; long long i; } two0, two1;
        two0.i = (long long) ((n0 >> 6) + 1023) << 52;
        two1.i = (long long) ((n1 >> 6) + 1023) << 52;
        const __m128d e = _mm_mul_pd (p, _mm_set_pd (kExpTable.step[n1 & 63] * two1.d, kExpTable.step[n0 & 63] * two0.d));
        const __m128d t = _mm_div_pd (_mm_sub_pd (e, one), _mm_add_pd (e, one));
        ta = _mm_cvtsd_f64 (t);
        tb = _mm_cvtsd_f64 (_mm_unpackhi_pd (t, t));
       #else
        ta = fastTanh (a);
        tb = fastTanh (b);
       #endif
    }

    // A taper A pot: `half` of the track at half rotation
    inline double taperA (double x, double half)
    {
        x = std::clamp (x, 0.0, 1.0);
        return x <= 0.5 ? 2.0 * half * x : half + 2.0 * (1.0 - half) * (x - 0.5);
    }

    // The two halves of a pot (never below one ohm)
    inline void potHalves (double total, double fraction, double& lower, double& upper)
    {
        fraction = std::clamp (fraction, 0.0, 1.0);
        lower = std::max (total * fraction, 1.0);
        upper = std::max (total * (1.0 - fraction), 1.0);
    }

    // A diode in series with a resistor, with U across both. Returns the current; `slope` is dI/dU; `w` is the
    // junction voltage over nvt, kept by the caller so the next solve starts near the answer (a negative w: no guess).
    inline double diodeSeries (double U, double Rs, double nvt, double& w, double& slope)
    {
        const double Is = part::kDiodeIs;
        if (U <= 0.0)
        {
            const double e = fastExp (std::max (U / nvt, -60.0));
            slope = Is * e / nvt;
            w = -1.0;
            return Is * (e - 1.0);
        }
        // the answer lies under both U / nvt and log (1 + U / (Rs Is)); with a guess kept from the last solve the
        // first bound is enough, without one the search starts from the lower of the two
        double wMax = U / nvt;
        if (! (w > 0.0 && w < wMax))
            wMax = std::min (wMax, fastLog1p (U / (Rs * Is)));
        double x = (w > 0.0 && w < wMax) ? w : wMax;
        for (int k = 0; k < 50; ++k)
        {
            const double ex = fastExp (x);
            const double dx = (Rs * Is * (ex - 1.0) + nvt * x - U) / (Rs * Is * ex + nvt);
            if (dx < -1.0)
            {
                // the guess lay far under the answer (the voltage has jumped since the last solve): a step from
                // there lands far over it, further than the passes left can come back from. The search goes on
                // from the bound that lies just over the answer instead; from above it only ever comes down.
                wMax = std::min (wMax, fastLog1p (U / (Rs * Is)));
                x = wMax;
                continue;
            }
            x = std::min (x - dx, wMax);
            if (std::abs (dx) < 1e-9)
                break;
        }
        const double ex = fastExp (x);
        slope = 1.0 / (Rs + nvt / (Is * ex));
        w = x;
        return Is * (ex - 1.0);
    }

    // A linear network: x' = A x + B u, y = C x + D u (up to five capacitors, two inputs, two outputs)
    struct Network
    {
        static constexpr int kMaxStates = 5, kMaxInputs = 2, kMaxOutputs = 2;
        int states = 0, inputs = 0, outputs = 0;
        double A[kMaxStates][kMaxStates] = {};
        double B[kMaxStates][kMaxInputs] = {};
        double C[kMaxOutputs][kMaxStates] = {};
        double D[kMaxOutputs][kMaxInputs] = {};
    };

    // The same network stepped by the trapezoidal rule with the half-step state z = x + (h/2) x':
    //   z' = Ad z + Bd (u_old + u_new) is folded as the model does it:  predicted = Ad x + Bd u_old,
    //   x_new = predicted + Bd u_new,  y = C predicted + K u_new
    struct SteppedNetwork
    {
        int states = 0, inputs = 0, outputs = 0;
        double Ad[Network::kMaxStates][Network::kMaxStates] = {};
        double Bd[Network::kMaxStates][Network::kMaxInputs] = {};
        double C[Network::kMaxOutputs][Network::kMaxStates] = {};
        double K[Network::kMaxOutputs][Network::kMaxInputs] = {};
    };

    // Inverts an n by n matrix in place (Gauss-Jordan with pivoting); n <= 5
    inline void invert (double m[Network::kMaxStates][Network::kMaxStates], int n)
    {
        double a[Network::kMaxStates][2 * Network::kMaxStates] = {};
        for (int i = 0; i < n; ++i)
        {
            for (int j = 0; j < n; ++j)
                a[i][j] = m[i][j];
            a[i][n + i] = 1.0;
        }
        for (int c = 0; c < n; ++c)
        {
            int p = c;
            for (int r = c + 1; r < n; ++r)
                if (std::abs (a[r][c]) > std::abs (a[p][c]))
                    p = r;
            if (p != c)
                for (int k = 0; k < 2 * n; ++k)
                    std::swap (a[c][k], a[p][k]);
            const double d = 1.0 / a[c][c];
            for (int k = 0; k < 2 * n; ++k)
                a[c][k] *= d;
            for (int r = 0; r < n; ++r)
                if (r != c)
                {
                    const double f = a[r][c];
                    if (f != 0.0)
                        for (int k = 0; k < 2 * n; ++k)
                            a[r][k] -= f * a[c][k];
                }
        }
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                m[i][j] = a[i][n + j];
    }

    inline SteppedNetwork stepped (const Network& net, double h)
    {
        const int n = net.states;
        SteppedNetwork s;
        s.states = n;
        s.inputs = net.inputs;
        s.outputs = net.outputs;

        double left[Network::kMaxStates][Network::kMaxStates] = {};
        double right[Network::kMaxStates][Network::kMaxStates] = {};
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
            {
                left[i][j] = (i == j ? 1.0 : 0.0) - 0.5 * h * net.A[i][j];
                right[i][j] = (i == j ? 1.0 : 0.0) + 0.5 * h * net.A[i][j];
            }
        invert (left, n);

        for (int i = 0; i < n; ++i)
        {
            for (int j = 0; j < n; ++j)
            {
                double sum = 0.0;
                for (int k = 0; k < n; ++k)
                    sum += left[i][k] * right[k][j];
                s.Ad[i][j] = sum;
            }
            for (int j = 0; j < net.inputs; ++j)
            {
                double sum = 0.0;
                for (int k = 0; k < n; ++k)
                    sum += left[i][k] * 0.5 * h * net.B[k][j];
                s.Bd[i][j] = sum;
            }
        }
        for (int o = 0; o < net.outputs; ++o)
        {
            for (int j = 0; j < n; ++j)
                s.C[o][j] = net.C[o][j];
            for (int j = 0; j < net.inputs; ++j)
            {
                double sum = net.D[o][j];
                for (int k = 0; k < n; ++k)
                    sum += net.C[o][k] * s.Bd[k][j];
                s.K[o][j] = sum;
            }
        }
        return s;
    }
}
