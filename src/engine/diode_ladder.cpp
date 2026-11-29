#include "diode_ladder.h"

#include "calibration.h"
#include "networks.h"

#include <complex>

namespace acidum
{
    using namespace part;

    namespace
    {
        constexpr double kInv2Vt = 1.0 / (2.0 * kVt);
        constexpr double kQ19EmitterVolts = 5.56;          // Q19's and Q18's emitters at rest (service notes: 5.2 ... 5.8 V)
        constexpr double kQ18EmitterVolts = 4.36;
        constexpr int kMaxPasses = 12;                     // of Newton's method on the four rungs
        constexpr double kSolved = 1e-9;                   // volts left of the step's equations: a nanovolt
        constexpr double kSmallStep = 2e-6;                // or a correction under this (Newton's next one is its square)
    }

    void DiodeLadder::prepare (double step)
    {
        h_ = step;
        resonance_ = -1.0;
        rebuildInput();
        setResonance (0.5);
        reset();
    }

    void DiodeLadder::setLoop (double inputScale, double feedback)
    {
        if (inputScale == inputScale_ && feedback == feedback_)
            return;
        inputScale_ = inputScale;
        feedback_ = feedback;
        rebuildInput();
        const double resonance = resonance_;
        resonance_ = -1.0;
        setResonance (resonance);
    }

    // The loop's constants. The states stay as they are: they are capacitor voltages.
    void DiodeLadder::rebuildInput()
    {
        r97_ = (kR97 + kR98) / feedback_ - kR98;
        r62_ = inputScale_ > 1e-6 ? kR62 / inputScale_ : 1e12;
        // Q21's tail current, from Q20: its base stands on the divider R116 / R112 / R109 off the 5.333 V reference,
        // its emitter on R108
        const double tail = (kVref * kR109 / (kR116 + kR112 + kR109) - fit::kQ20Vbe) / kR108;
        rin_ = 1.0 / (1.0 / kR114 + tail / (2.0 * kHfeQ21 * kVt));             // per side: Q21's base || R114
        a21_ = kR110 * tail / 2.0;                                              // Q21's collector swing
        g19_ = kR96 / (kR96 + kVt / (kQ19EmitterVolts / kR96));                 // the emitter followers
        const double load18 = kR94 * (r97_ + kR98) / (kR94 + r97_ + kR98);
        g18_ = 1.0 / (1.0 + kVt / (kQ18EmitterVolts / kR94) / load18);
        const double gg = h_ / (2.0 * rin_ * kC25);
        g25_ = gg / (1.0 + gg);
        inNet_ = inputNetwork (r62_, r97_);
        in_ = stepped (inNet_, h_);
    }

    void DiodeLadder::setResonance (double resonance)
    {
        if (std::abs (resonance - resonance_) < 1e-4)
            return;
        resonance_ = resonance;
        tapNet_ = tapNetwork (resonance, r97_);
        tap_ = stepped (tapNet_, h_);
    }

    void DiodeLadder::reset()
    {
        for (auto& v : v_) v = 0.0;
        for (auto& v : before_) v = 0.0;
        for (auto& v : earlier_) v = 0.0;
        for (auto& f : f_) f = 0.0;
        for (auto& x : xn_) x = 0.0;
        // C17 charged to the sawtooth's mean, as with the oscillator running
        const double mean = 0.5 * (kVcc - 1.2 + kVref);
        xi_[0] = mean;
        xi_[1] = xi_[2] = 0.0;
        ui1_ = mean;
        ui2_ = 0.0;
        u144_ = 0.0;
        s25_ = 0.0;
        vcaInput_ = 0.0;
    }

    void DiodeLadder::step (double u126, double I)
    {
        const double hh = 0.5 * h_;
        const double a0 = 1.0 - g25_, b0 = -(1.0 - g25_) * s25_;

        // the linear networks, predicted from their last state and input
        double z[5], bA = 0.0, bB = 0.0;
        for (int i = 0; i < 5; ++i)
        {
            double acc = tap_.Bd[i][0] * u144_;
            for (int j = 0; j < 5; ++j)
                acc += tap_.Ad[i][j] * xn_[j];
            z[i] = acc;
            bA += tap_.C[0][i] * acc;
            bB += tap_.C[1][i] * acc;
        }
        const double k0 = tap_.K[0][0], k1n = tap_.K[1][0];

        double zi[3];
        for (int i = 0; i < 3; ++i)
            zi[i] = in_.Ad[i][0] * xi_[0] + in_.Ad[i][1] * xi_[1] + in_.Ad[i][2] * xi_[2] + in_.Bd[i][0] * ui1_ + in_.Bd[i][1] * ui2_;
        // Q12's input is vin + (the loop's gain) * Vc, Vc being Q21's collector
        const double vin = in_.C[0][0] * zi[0] + in_.C[0][1] * zi[1] + in_.C[0][2] * zi[2] + in_.K[0][0] * u126 + in_.K[0][1] * g18_ * bA;
        const double kfb = -in_.K[0][1] * g18_ * k0 * g19_;

        const double k1 = 1.0 / (2.0 * kC18), k = 1.0 / (2.0 * kC19);
        // the search starts where the rungs would be if they went on moving as in the last two steps
        double v1 = 3.0 * (v_[0] - before_[0]) + earlier_[0], v2 = 3.0 * (v_[1] - before_[1]) + earlier_[1];
        double v3 = 3.0 * (v_[2] - before_[2]) + earlier_[2], v4 = 3.0 * (v_[3] - before_[3]) + earlier_[3];
        double f1 = 0, f2 = 0, f3 = 0, f4 = 0, vc = 0;
        bool solved = false;
        ++steps;
        for (int it = 0; it < kMaxPasses; ++it)
        {
            ++passes;
            const double vb = a0 * v4 + b0;
            double t21, t0, t1, t2, t3, t4;
            fastTanhPair (vb * kInv2Vt, (v2 - v1) * kInv2Vt, t21, t1);
            fastTanhPair ((v3 - v2) * kInv2Vt, (v4 - v3) * kInv2Vt, t2, t3);
            vc = -a21_ * t21;
            const double vd = vin - kfb * vc;
            fastTanhPair (vd * kInv2Vt, -v4 * kInv2Vt, t0, t4);
            f1 = (I * t1 - I * t0) * k1;
            f2 = (I * t2 - I * t1) * k;
            f3 = (I * t3 - I * t2) * k;
            f4 = (I * t4 - I * t3 - vb / rin_) * k;
            const double r1 = v1 - v_[0] - hh * (f_[0] + f1);
            const double r2 = v2 - v_[1] - hh * (f_[1] + f2);
            const double r3 = v3 - v_[2] - hh * (f_[2] + f3);
            const double r4 = v4 - v_[3] - hh * (f_[3] + f4);
            if (std::abs (r1) + std::abs (r2) + std::abs (r3) + std::abs (r4) < kSolved)
            {
                solved = true;
                break;
            }
            const double d0 = I * (1.0 - t0 * t0) * kInv2Vt, d1 = I * (1.0 - t1 * t1) * kInv2Vt, d2 = I * (1.0 - t2 * t2) * kInv2Vt;
            const double d3 = I * (1.0 - t3 * t3) * kInv2Vt, d4 = I * (1.0 - t4 * t4) * kInv2Vt;
            const double dVd4 = kfb * a21_ * (1.0 - t21 * t21) * kInv2Vt * a0;
            // the residual's Jacobian: three diagonals, plus the loop's term in row 1, column 4
            const double j11 = 1.0 + hh * k1 * d1, j12 = -hh * k1 * d1, j14 = hh * k1 * d0 * dVd4;
            const double j21 = -hh * k * d1, j22 = 1.0 + hh * k * (d1 + d2), j23 = -hh * k * d2;
            const double j32 = -hh * k * d2, j33 = 1.0 + hh * k * (d2 + d3), j34 = -hh * k * d3;
            const double j43 = -hh * k * d3, j44 = 1.0 + hh * k * (d3 + d4 + a0 / rin_);
            const double m2 = j21 / j11;
            const double b22 = j22 - m2 * j12, b24 = -m2 * j14, q2 = -r2 + m2 * r1;
            const double m3 = j32 / b22;
            const double b33 = j33 - m3 * j23, b34 = j34 - m3 * b24, q3 = -r3 - m3 * q2;
            const double m4 = j43 / b33;
            const double b44 = j44 - m4 * b34, q4 = -r4 - m4 * q3;
            const double x4 = q4 / b44;
            const double x3 = (q3 - b34 * x4) / b33;
            const double x2 = (q2 - j23 * x3 - b24 * x4) / b22;
            const double x1 = (-r1 - j12 * x2 - j14 * x4) / j11;
            v1 += x1;
            v2 += x2;
            v3 += x3;
            v4 += x4;
            // a correction this small leaves nothing worth another pass
            if (std::abs (x1) + std::abs (x2) + std::abs (x3) + std::abs (x4) < kSmallStep)
            {
                solved = true;
                break;
            }
        }
        if (! solved)
            ++unsolved;
        for (int i = 0; i < 4; ++i)
        {
            earlier_[i] = before_[i];
            before_[i] = v_[i];
        }
        v_[0] = v1; v_[1] = v2; v_[2] = v3; v_[3] = v4;
        f_[0] = f1; f_[1] = f2; f_[2] = f3; f_[3] = f4;

        // move the linear parts on with the solved values
        const double vb25 = (v4 - s25_) * g25_;
        const double lp25 = vb25 + s25_;
        s25_ = lp25 + vb25;
        const double u144 = g19_ * vc;
        for (int i = 0; i < 5; ++i)
            xn_[i] = z[i] + tap_.Bd[i][0] * u144;
        u144_ = u144;
        const double n131 = k0 * u144 + bA;
        vcaInput_ = k1n * u144 + bB;
        const double v130 = g18_ * n131;
        for (int i = 0; i < 3; ++i)
            xi_[i] = zi[i] + in_.Bd[i][0] * u126 + in_.Bd[i][1] * v130;
        ui1_ = u126;
        ui2_ = v130;
    }

    double DiodeLadder::response (double hertz, double I) const
    {
        std::complex<double> loop;
        return analyse (hertz, I, loop);
    }

    double DiodeLadder::loopGain (double I) const
    {
        // where the loop's phase passes zero with the gain positive: there the filter rings, and at 1 it would sing
        double best = 0.0;
        std::complex<double> before;
        analyse (20.0, I, before);
        for (double f = 20.2; f < 30000.0; f *= 1.01)
        {
            std::complex<double> now;
            analyse (f, I, now);
            if (now.real() > 0.0 && before.imag() * now.imag() <= 0.0)
                best = std::max (best, now.real());
            before = now;
        }
        return best;
    }

    double DiodeLadder::analyse (double hertz, double I, std::complex<double>& loopOut) const
    {
        using cd = std::complex<double>;
        const cd s (0.0, 2.0 * 3.14159265358979323846 * hertz);
        const double g = I / (2.0 * kVt);

        // a network's transfer C (sI - A)^-1 B + D, from input `in` to output `out`
        auto transfer = [&s] (const Network& net, int out, int in)
        {
            const int n = net.states;
            cd m[5][6];
            for (int i = 0; i < n; ++i)
            {
                for (int j = 0; j < n; ++j)
                    m[i][j] = (i == j ? s : cd (0.0)) - net.A[i][j];
                m[i][n] = net.B[i][in];
            }
            for (int c = 0; c < n; ++c)
            {
                int p = c;
                for (int r = c + 1; r < n; ++r)
                    if (std::abs (m[r][c]) > std::abs (m[p][c]))
                        p = r;
                for (int q = 0; q <= n; ++q)
                    std::swap (m[c][q], m[p][q]);
                for (int r = 0; r < n; ++r)
                    if (r != c)
                    {
                        const cd f = m[r][c] / m[c][c];
                        for (int q = c; q <= n; ++q)
                            m[r][q] -= f * m[c][q];
                    }
            }
            cd y = net.D[out][in];
            for (int i = 0; i < n; ++i)
                y += net.C[out][i] * m[i][n] / m[i][i];
            return y;
        };

        const cd st = s * (rin_ * kC25);
        const cd h25 = st / (1.0 + st);
        const cd c1 = s * (2.0 * kC18), c = s * (2.0 * kC19);
        // the ladder with Q21's load, driven by Vd = 1: a tridiagonal system
        cd a[4][5] = {};
        a[0][0] = c1 + g;       a[0][1] = -g;                                      a[0][4] = -g;
        a[1][0] = -g;           a[1][1] = c + 2.0 * g;   a[1][2] = -g;
        a[2][1] = -g;           a[2][2] = c + 2.0 * g;   a[2][3] = -g;
        a[3][2] = -g;           a[3][3] = c + 2.0 * g + h25 / rin_;
        for (int col = 0; col < 4; ++col)
            for (int r = 0; r < 4; ++r)
                if (r != col)
                {
                    const cd f = a[r][col] / a[col][col];
                    for (int q = col; q < 5; ++q)
                        a[r][q] -= f * a[col][q];
                }
        const cd ladder = a[3][4] / a[3][3];
        const cd forward = h25 * (-a21_ * kInv2Vt * g19_);              // top rung -> Q19's emitter
        const cd toBase = transfer (tapNet_, 0, 0), toVca = transfer (tapNet_, 1, 0);
        const cd fromOsc = transfer (inNet_, 0, 0), fromLoop = transfer (inNet_, 0, 1);
        const cd loop = ladder * forward * toBase * fromLoop * g18_;
        loopOut = loop;
        const cd v4 = ladder * fromOsc / (1.0 - loop);
        return std::abs (v4 * forward * toVca);
    }
}
