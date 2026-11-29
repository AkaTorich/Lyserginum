#include "control_path.h"

#include "calibration.h"
#include "circuit_math.h"

namespace lyserginum
{
    using namespace part;

    namespace
    {
        constexpr double kNvt = kDiodeN * kVt;
        // the bias R117 puts through D26, the bottom of the discharge path's diode stack
        constexpr double kI117 = (kVref - fit::kD26Drop) / kR117;
        constexpr double kLineLow = 0.1;                    // the CPU's gate line with Q37 on
        constexpr double kRail = kVcc - kVceSat;            // a saturated PNP's collector
        // the VEG's current is nothing once C42 has filled this far: the gate less D35's and Q31's drops
        constexpr double kVegCeiling = kRail - kDiodeDrop - 0.58;

        // The FREQ trimmer TM3 as the service notes set it: with CUT OFF at half the filter rings at 500 Hz, which
        // is R73 carrying fit::kVeb10RefI with Q9's emitter at rest
        double trimmedTM3()
        {
            double ras, rse;
            potHalves (kVR3, taperA (0.5, fit::kCutoffTaper), ras, rse);
            const double r3 = ras + kR47;
            const double rp = 1.0 / (1.0 / r3 + 1.0 / rse);
            const double vth = (fit::kV561 / r3 + kVcc / rse) * rp;
            return std::clamp ((vth - fit::kV561 - fit::kVeb10) / fit::kVeb10RefI - rp - kR73, 0.0, kTM3);
        }

        // R73's current for a CUT OFF position, with the summing node at v134 and Q9's emitter at v561
        double r73Current (double knob, double v561, double v134, double guess)
        {
            double ras, rse;
            potHalves (kVR3, taperA (knob, fit::kCutoffTaper), ras, rse);
            const double r3 = ras + kR47;
            const double rp = 1.0 / (1.0 / r3 + 1.0 / rse);
            const double vth = (v561 / r3 + kVcc / rse) * rp;
            const double rt = rp + trimmedTM3() + kR73;
            double i = guess;
            for (int k = 0; k < 8; ++k)
            {
                const double v147 = v134 + fit::kVeb10 + kVt * fastLog (std::max (i, 1e-9) / fit::kVeb10RefI);
                i = (vth - v147) / rt;
            }
            return i;
        }

        // A capacitor emptied by a junction for a step: the junction's current grows e-fold with every Vt across
        // it, so the step is taken in closed form (a plain step would overshoot)
        double junctionDrain (double volts, double current, double h, double capacitance)
        {
            return volts - kVt * fastLog1p (current * h / (capacitance * kVt));
        }
    }

    void ControlPath::prepare (double sampleRate)
    {
        h_ = 1.0 / sampleRate;
        setSettings (settings_);
        reset();
    }

    void ControlPath::setSettings (const Settings& s)
    {
        settings_ = s;
        // DECAY: R138 and VR6 (a rheostat) empty C62; on an accent a switch of IC12 shorts VR6
        dischargeNormal_ = kR138 + kVR6 * taperA (s.decay, fit::kTaperA);
        dischargeAccent_ = kR138 + kRon4066;

        double ra, rb;                            // RESONANCE section b: R46's side to the wiper, the wiper to C13
        potHalves (kVR4b, s.resonance, ra, rb);
        double lower7, upper7;
        potHalves (kVR7, s.accent, lower7, upper7);
        const double ru = upper7 + kRon4066;
        rth7On_ = lower7 * ru / (lower7 + ru);
        k7On_ = lower7 / (lower7 + ru);
        rth7Off_ = lower7;
        rs1_ = kR46 + ra;
        rbd_ = rb + h_ / kC13;
        r36_ = h_ / kC36;

        double ras5;
        potHalves (kVR5, taperA (s.envMod, fit::kTaperA), ras5, rse5_);
        r1_ = ras5 + kR61;
        rp5_ = 1.0 / (1.0 / r1_ + 1.0 / rse5_);
        rt5_ = rp5_ + kR63;

        double ras3;
        potHalves (kVR3, taperA (s.cutoff, fit::kCutoffTaper), ras3, rse3_);
        r3_ = ras3 + kR47;
        rp3_ = 1.0 / (1.0 / r3_ + 1.0 / rse3_);
        rt3_ = rp3_ + trimmedTM3() + kR73;

        // the slide: the D/A ladder's 100 k into C35
        slideStep_ = 1.0 - fastExp (-h_ / (kRslide * kC35));
    }

    void ControlPath::reset()
    {
        c72_ = c54_ = c41_ = 0.0;
        c42_ = c55_ = kVcc;
        gateVolts_ = 0.0;
        veg_ = 0.0;
        v46_ = fit::kC62Rest;
        iDischarge_ = 0.0;
        wDischarge_ = wStrike_ = w24_ = w27_ = -1.0;
        v161_ = fit::kV561;
        v34_ = 0.0;
        v35_ = 0.0;
        v152_ = fit::kV561;
        v561_ = fit::kV561;
        v134_ = fit::kV561;
        v53_ = fit::kMegMin;
        iR73_ = 8e-6;
        i27_ = 0.0;
        ladderCurrent_ = 7e-6;
        vcaCurrent_ = 0.0;
        gate_ = accent_ = slide_ = false;
        cvDac_ = cv_ = 2.0;

        // let the network find its rest, with C13 and C36 at their rest as well
        for (int i = 0; i < 2000; ++i)
            step();
        v161_ = v152_ = v134_;
        for (int i = 0; i < 2000; ++i)
            step();
        c13Rest_ = v161_;
        quietFor_ = 100.0;
    }

    void ControlPath::setPitchVolts (double volts)
    {
        cvDac_ = volts;
        if (! slide_)
            cv_ = volts;
    }

    void ControlPath::step()
    {
        const double h = h_;
        quietFor_ = gate_ ? 0.0 : quietFor_ + h;

        // ---- the CPU's gate line, the one-shot Q38 and the gate Q36
        double i143 = 0.0, ib38 = 0.0;
        if (gate_)
        {
            // Q38's emitter (on C55) -> its base (R149 beside it, to +12 V) -> R148 -> C54 -> the line, held low: a
            // pulse of base current
            const double drive = c55_ - kLineLow - c54_;
            double i148 = (drive - 0.65) / kR148;
            if (i148 > 0.65 / kR149)
                ib38 = i148 - 0.65 / kR149;
            else
                i148 = std::max (0.0, drive / (kR148 + kR149));
            c54_ += h * i148 / kC54;
            i143 = (kVcc - c72_ - kLineLow) / kR143;
        }
        else
        {
            // the line floats: C54 empties round R148, R149 and R143, through Q36's base
            i143 = c54_ / (kR148 + kR149 + kR143);
            c54_ -= h * i143 / kC54;
        }
        // Q36: C72 across its base and emitter fills through R143 and empties through R142 and the base itself
        c72_ += h * (i143 - c72_ / kR142) / kC72;
        if (c72_ > 0.3)
        {
            const double e = fastExp (c72_ / kVt);
            c72_ = junctionDrain (c72_, kIsSmall / kBetaPnp * e, h, kC72);
            gateVolts_ = std::min (kIsSmall * e * kR145, kRail);
        }
        else
            gateVolts_ = 0.0;                       // under 0.3 V the junction passes picoamperes: Q36 is off

        // Q38's collector while the pulse lasts: as high as its base current lets its loads go, and no higher than
        // its emitter, which stands on the reservoir C55 (R150 refills it from +12 V)
        double strike = 0.0;
        if (ib38 > 0.0)
        {
            const double available = kBetaPnp * ib38;
            auto loads = [&] (double v)
            {
                return v / kR151 + std::max (0.0, (v - kDiodeDrop - v46_) / kR152) + std::max (0.0, (v - kDiodeDrop - c41_) / kR134);
            };
            const double top = c55_ - kVceSat;
            strike = top;
            if (loads (strike) > available)
            {
                double lo = 0.0, hi = top;
                for (int k = 0; k < 24; ++k)
                {
                    const double mid = 0.5 * (lo + hi);
                    (loads (mid) > available ? hi : lo) = mid;
                }
                strike = lo;
            }
        }
        strike_ = strike;

        // ---- MEG: C62 struck through D37 and R152, discharged through R138 (+ DECAY) into D28, D27, D26
        const double discharge = accent_ ? dischargeAccent_ : dischargeNormal_;
        {
            double slope;
            const double v50 = kNvt * fastLog1p ((kI117 + iDischarge_) / kDiodeIs);
            iDischarge_ = std::max (diodeSeries (v46_ - v50, discharge, 2.0 * kNvt, wDischarge_, slope), 0.0);
            double charge = 0.0;
            if (strike > 0.0)
            {
                const double kh = h / kC62;
                charge = std::max (diodeSeries (strike - v46_ + kh * iDischarge_, kR152 + kh, kNvt, wStrike_, slope), 0.0);
            }
            v46_ += h / kC62 * (charge - iDischarge_);
            // what the pulse took comes out of C55: Q38's base current, R151, C62's charge and Q32's base network
            const double taken = strike > 0.0 ? ib38 + strike / kR151 + charge + std::max (0.0, (strike - kDiodeDrop - c41_) / kR134) : 0.0;
            c55_ = std::clamp (c55_ + h * ((kVcc - c55_) / kR150 - taken) / kC55, 0.0, kVcc);
        }
        {
            const double x = (v46_ - fit::kMegDrop) / fit::kMegSoft;
            // log (1 + e^x): x itself far above nought, e^x far below it
            v53_ = fit::kMegMin + fit::kMegSoft * (x > 30.0 ? x : x < -20.0 ? fastExp (x) : fastLog1p (fastExp (x)));
        }

        // ---- VEG: the pulse through D36 and R134 fills C41 at Q32's base; Q32 (R130 in its emitter, R132 in its
        // collector) empties C42; afterwards C41 drains through the base and R123 fills C42 again
        {
            c41_ += h * std::max (0.0, (strike - kDiodeDrop - c41_) / kR134) / kC41;
            double ic32 = 0.0;
            if (c41_ > 0.35)
            {
                const double room = std::max (0.0, (c42_ - kVceSat) / (kR132 + kR130));    // all C42 can give
                double vbe = c41_;
                if (c41_ > 0.6)
                {
                    // currents large enough for R130's drop to count: the base-emitter voltage is searched for
                    double lo = 0.0, hi = std::min (c41_, 0.95);
                    for (int k = 0; k < 22; ++k)
                    {
                        const double mid = 0.5 * (lo + hi);
                        const double e = kIsSmall * fastExp (mid / kVt);
                        (mid + kR130 * (std::min (e, room) + e / kBetaNpn) > c41_ ? hi : lo) = mid;
                    }
                    vbe = lo;
                }
                const double e = kIsSmall * fastExp (vbe / kVt);
                ic32 = std::min (e, room);
                c41_ = junctionDrain (c41_, e / kBetaNpn, h, kC41);
            }
            // Q31: its emitter from the gate through D35, R133 and R131, its base on C42
            veg_ = std::max (0.0, (gateVolts_ - kDiodeDrop - 0.58 - std::min (c42_, kVegCeiling)) / (kR133 + kR131));
            c42_ += h * ((kVcc - c42_) / kR123 + veg_ / kBetaPnp - ic32) / kC42;
            c42_ = std::clamp (c42_, 0.0, kVcc);
        }

        // ---- the accent network (backward Euler): unknowns a (ACCENT's wiper), c (RESONANCE b's wiper), e (C36)
        const double rth7 = accent_ ? rth7On_ : rth7Off_;
        const double vth7 = accent_ ? v53_ * k7On_ : 0.0;
        double a = v35_, c = v152_, e = v34_;
        double i24 = 0.0, g24 = 0.0, i27 = 0.0, g27 = 0.0;
        // with no accent and the network run down, both diodes are shut and what is left is plain resistors
        const bool atRest = ! accent_ && v35_ < 1e-3 && v34_ < 1e-3;
        if (atRest)
            c = (v134_ / kR72 + v161_ / rbd_) / (1.0 / kR72 + 1.0 / rbd_);
        for (int it = 0; it < 30 && ! atRest; ++it)
        {
            i24 = diodeSeries (a - c, rs1_, kNvt, w24_, g24);
            i27 = diodeSeries (e - fit::kV69, kR120, kNvt, w27_, g27);
            const double fa = (vth7 - a) / rth7 + (e - a) / kR119 - i24;
            const double fc = i24 + (v134_ - c) / kR72 + (v161_ - c) / rbd_;
            const double fe = (a - e) / kR119 + (v34_ - e) / r36_ - i27;
            if (std::abs (fa) + std::abs (fc) + std::abs (fe) < 1e-12)
                break;
            const double jaa = -1.0 / rth7 - 1.0 / kR119 - g24, jac = g24, jae = 1.0 / kR119;
            const double jca = g24, jcc = -g24 - 1.0 / kR72 - 1.0 / rbd_;
            const double jea = 1.0 / kR119, jee = -1.0 / kR119 - 1.0 / r36_ - g27;
            const double da = (-fa + jac * fc / jcc + jae * fe / jee) / (jaa - jac * jca / jcc - jae * jea / jee);
            a += da;
            c += (-fc - jca * da) / jcc;
            e += (-fe - jea * da) / jee;
            if (std::abs (da) < 1e-10)
                break;
        }
        v161_ += (c - v161_) / rbd_ * (h / kC13);
        v35_ = a;
        v152_ = c;
        v34_ = e;
        i27_ = std::max (i27, 0.0);
        const double iR72 = (c - v134_) / kR72;

        // ---- ENV MOD: VR5 between R61 (to Q9's emitter) and the MEG, its wiper through R63 into the summing node
        const double v561 = v561_;
        const double vth5 = (v561 / r1_ + v53_ / rse5_) * rp5_;
        const double rt5 = rt5_;
        const double vs = kR71 * ((vth5 - v561) / rt5 + iR72) / (1.0 + kR71 / rt5);
        v134_ = v561 + vs;

        // ---- CUT OFF: VR3 between R47 (to Q9's emitter) and +12 V, its wiper through TM3 and R73 into Q10
        const double vth3 = (v561 / r3_ + kVcc / rse3_) * rp3_;
        double i = iR73_;
        for (int it = 0; it < 2; ++it)
        {
            const double v147 = v134_ + fit::kVeb10 + kVt * fastLog (std::max (i, 1e-9) / fit::kVeb10RefI);
            i = (vth3 - v147) / rt3_;
        }
        iR73_ = i;
        const double iq10 = std::max (i, 1e-9);
        // Q11's collector current is K * I(Q10) * exp(Vs / Vt), and I(Q10) is R73's current less Q11's base current
        const double ke = fit::kExpGain * fastExp (vs / kVt);
        double ladder = ke * iq10 / (1.0 + ke / kBetaNpn);
        // the ladder cannot take more than R69 lets through: Q11 bottoms when its collector, under R69 from Q12's
        // emitters (one junction under the 5.333 V reference), comes down to its own emitter on Q9's line
        const double ceiling = std::max (1e-6, (kVref - 0.65 - v561 - kVceSat) / kR69);
        ladder = std::min (ladder, ceiling);

        // Q9 sinks the CUT OFF divider, the ENV MOD path, R71, Q10 and Q11: its Veb, and so its emitter, follow
        const double iR63 = (vth5 - v134_) / rt5;
        const double i61 = (vth5 - iR63 * rp5_ - v561) / r1_;
        const double i47 = (vth3 - i * rp3_ - v561) / r3_;
        const double iE9 = std::max (i47 + i61 + vs / kR71 + i + ladder, 1e-6);
        const double rBase = kR64 * kR65 / (kR64 + kR65);
        v561_ = kVref / 2.0 + rBase * iE9 / (kBetaQ9 + 1.0)
            + kVt * fastLog (iE9 * kBetaQ9 / (kBetaQ9 + 1.0) / (kIsQ9 * (1.0 + v561 / kVafQ9)));

        // ---- slide: the pitch voltage reaches the oscillator through the slide capacitor while SLIDE is on
        if (slide_)
            cv_ += (cvDac_ - cv_) * slideStep_;
        else
            cv_ = cvDac_;

        ladderCurrent_ = std::max (ladder, 1e-9);

        // ---- IC15's control current: Q31's, plus the accent's through D27
        vcaCurrent_ = veg_ + i27_;
    }
}
