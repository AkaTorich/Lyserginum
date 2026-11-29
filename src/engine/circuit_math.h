// Acidum: the small mathematics the circuit model needs: a diode behind a resistor, a pot's two halves, a taper,
// and linear networks of a few capacitors written as state equations and stepped with the trapezoidal rule.
#pragma once

#include "parts.h"

#include <algorithm>
#include <cmath>

namespace acidum
{
    // tanh through one exponential: the ladder asks for it millions of times a second
    inline double fastTanh (double x)
    {
        if (x > 18.0) return 1.0;
        if (x < -18.0) return -1.0;
        const double e = std::exp (2.0 * x);
        return (e - 1.0) / (e + 1.0);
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
            const double e = std::exp (std::max (U / nvt, -60.0));
            slope = Is * e / nvt;
            w = -1.0;
            return Is * (e - 1.0);
        }
        const double wMax = std::min (U / nvt, std::log1p (U / (Rs * Is)));
        double x = (w > 0.0 && w < wMax) ? w : wMax;
        for (int k = 0; k < 50; ++k)
        {
            const double ex = std::exp (x);
            const double dx = (Rs * Is * (ex - 1.0) + nvt * x - U) / (Rs * Is * ex + nvt);
            x = std::min (x - dx, wMax);
            if (std::abs (dx) < 1e-10)
                break;
        }
        const double ex = std::exp (x);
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
