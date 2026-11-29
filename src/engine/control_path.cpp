#include "control_path.h"

#include "calibration.h"
#include "circuit_math.h"

namespace acidum
{
    using namespace part;

    namespace
    {
        constexpr double kNvt = kDiodeN * kVt;
        // the bias R117 puts through D26, the bottom of the discharge path's diode stack
        constexpr double kI117 = (kVref - fit::kD26Drop) / kR117;

        // R73's current for a CUT OFF position, with the summing node at v134 and Q9's emitter at v561
        double r73Current (double knob, double v561, double v134, double guess)
        {
            double ras, rse;
            potHalves (kVR3, taperA (knob, fit::kCutoffTaper), ras, rse);
            const double r3 = ras + kR47;
            const double rp = 1.0 / (1.0 / r3 + 1.0 / rse);
            const double vth = (v561 / r3 + kVcc / rse) * rp;
            const double rt = rp + fit::kTM3Set + kR73;
            double i = guess;
            for (int k = 0; k < 8; ++k)
            {
                const double v147 = v134 + fit::kVeb10 + kVt * std::log (std::max (i, 1e-9) / fit::kVeb10RefI);
                i = (vth - v147) / rt;
            }
            return i;
        }
    }

    void ControlPath::prepare (double sampleRate)
    {
        h_ = 1.0 / sampleRate;
        // RANGE WIDE stretches CUT OFF's span of current about its middle until the top is that much higher
        const double top = r73Current (1.0, fit::kV561, fit::kV561, 8e-6);
        const double middle = r73Current (0.5, fit::kV561, fit::kV561, 8e-6);
        wideExponent_ = 1.0 + mod::kWideCutoffOctaves * std::log (2.0) / std::log (top / middle);
        setSettings (settings_);
        reset();
    }

    void ControlPath::setSettings (const Settings& s)
    {
        settings_ = s;
        dischargeNormal_ = kR138 + kVR6 * taperA (s.decay, fit::kTaperA);
        dischargeAccent_ = kR138 + kRon4066 + mod::kAccentDecayPot * taperA (s.accentDecay, fit::kTaperA);

        double ra, rb;                            // RESONANCE section b: R46's side to the wiper, the wiper to C13
        potHalves (kVR4b, s.resonance, ra, rb);
        double lower7, upper7;
        potHalves (kVR7, s.accent, lower7, upper7);
        const double ru = upper7 + kRon4066;
        rth7On_ = lower7 * ru / (lower7 + ru);
        k7On_ = lower7 / (lower7 + ru);
        rth7Off_ = lower7;
        rs1_ = kR46 + ra;
        c13_ = s.sweepSpeed == 0 ? mod::kSweepFastC13 : s.sweepSpeed == 2 ? mod::kSweepSlowC13 : kC13;
        rbd_ = rb + h_ / c13_;
        r36_ = h_ / kC36;

        double ras5;
        potHalves (kVR5, taperA (s.envMod, fit::kTaperA), ras5, rse5_);
        r1_ = ras5 + kR61;
        rp5_ = 1.0 / (1.0 / r1_ + 1.0 / rse5_);
        rt5_ = rp5_ + kR63;
        envDepth_ = mod::kWideEnvMod * taperA (s.envMod, fit::kTaperA);

        double ras3;
        potHalves (kVR3, taperA (s.cutoff, fit::kCutoffTaper), ras3, rse3_);
        r3_ = ras3 + kR47;
        rp3_ = 1.0 / (1.0 / r3_ + 1.0 / rse3_);
        rt3_ = rp3_ + fit::kTM3Set + kR73;

        const double slideTau = (kRslide + mod::kSlidePot * s.slideTime) * kC35;
        slideStep_ = 1.0 - std::exp (-h_ / slideTau);
        softTau_ = mod::kSoftAttackMin * std::pow (mod::kSoftAttackMax / mod::kSoftAttackMin, s.softAttack);
        if (s.ampDecay <= 0.5)
        {
            vegTau_ = mod::kAmpDecayMin * std::pow (fit::kVegTau / mod::kAmpDecayMin, s.ampDecay * 2.0);
            vegSustain_ = 0.0;
        }
        else
        {
            vegTau_ = fit::kVegTau;
            vegSustain_ = (s.ampDecay - 0.5) * 2.0;
        }
    }

    void ControlPath::reset()
    {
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
        strikeLeft_ = 0.0;
        time_ = 0.0;
        lastOff_ = -1e9;
        note_ = previous_ = Note();
        cvDac_ = cv_ = 2.0;

        // let the network find its rest, with C13 and C36 at their rest as well
        for (int i = 0; i < 2000; ++i)
            step();
        v161_ = v152_ = v134_;
        for (int i = 0; i < 2000; ++i)
            step();
        c13Rest_ = v161_;
        time_ = 0.0;
    }

    void ControlPath::setGate (bool high)
    {
        if (high && ! gate_)                      // a struck note; a tied one keeps the gate high
        {
            strikeLeft_ = fit::kStrikeTime;
            previous_ = note_;
            note_ = Note();
            note_.on = time_;
            note_.soft = settings_.softAttack > 0.0 && ! accent_;
            if (note_.soft)
                note_.start = time_;
            else
            {
                const double delay = std::max (fit::kVegDelayMin,
                    fit::kVegDelay - fit::kVegDelayRecover * std::exp (-(time_ - lastOff_) / fit::kVegRecoverTau));
                // the ramp starts so that it is half way at the delay
                note_.start = time_ + delay - (fit::kVegRamp + fit::kVegRampTau * std::log (0.5));
            }
        }
        if (! high && gate_)
        {
            note_.off = time_;
            lastOff_ = time_;
        }
        gate_ = high;
    }

    void ControlPath::setPitchVolts (double volts)
    {
        cvDac_ = volts;
        if (! slide_)
            cv_ = volts;
    }

    double ControlPath::vegLevel (const Note& n, double t) const
    {
        if (t < n.start)
            return 0.0;
        const double ts = t - n.start;
        double on;
        if (n.soft)
            on = 1.0 - std::exp (-ts / softTau_);
        else
        {
            const double tr = ts - fit::kVegRamp;
            on = tr < 0.0 ? fit::kVegStep * std::exp (tr / fit::kVegRampTau)
                          : 1.0 - (1.0 - fit::kVegStep) * std::exp (-tr / fit::kVegRiseTau);
        }
        const double off = t > n.off ? 1.0 / (1.0 + std::pow ((t - n.off) / fit::kVegOffHalf, fit::kVegOffPower)) : 1.0;
        const double decay = vegSustain_ + (1.0 - vegSustain_) * std::exp (-(t - n.on) / vegTau_);
        return fit::kVegCurrent * on * off * decay;
    }

    void ControlPath::step()
    {
        const double h = h_;

        // ---- MEG: C62 struck through D37 and R150 + R152, discharged through R138 (+ DECAY) into D28, D27, D26
        const double discharge = accent_ ? dischargeAccent_ : dischargeNormal_;
        {
            double slope;
            const double v50 = kNvt * std::log1p ((kI117 + iDischarge_) / kDiodeIs);
            iDischarge_ = std::max (diodeSeries (v46_ - v50, discharge, 2.0 * kNvt, wDischarge_, slope), 0.0);
            double charge = 0.0;
            if (strikeLeft_ > 0.0)
            {
                const double kh = h / kC62;
                charge = std::max (diodeSeries (fit::kStrikeVolts - v46_ + kh * iDischarge_, kR150 + kR152 + kh, kNvt, wStrike_, slope), 0.0);
                strikeLeft_ -= h;
            }
            v46_ += h / kC62 * (charge - iDischarge_);
        }
        {
            const double x = (v46_ - fit::kMegDrop) / fit::kMegSoft;
            v53_ = fit::kMegMin + fit::kMegSoft * (x > 30.0 ? x : std::log1p (std::exp (x)));
        }

        // ---- the accent network (backward Euler): unknowns a (ACCENT's wiper), c (RESONANCE b's wiper), e (C36)
        const bool sweep = settings_.accentSweep;
        const double rth7 = accent_ ? rth7On_ : rth7Off_;
        const double vth7 = accent_ ? v53_ * k7On_ : 0.0;
        double a = v35_, c = v152_, e = v34_;
        double i24 = 0.0, g24 = 0.0, i27 = 0.0, g27 = 0.0;
        for (int it = 0; it < 30; ++it)
        {
            if (sweep)
            {
                i24 = diodeSeries (a - c, rs1_, kNvt, w24_, g24);
                i27 = diodeSeries (e - fit::kV69, kR120, kNvt, w27_, g27);
            }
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
        }
        v161_ += (c - v161_) / rbd_ * (h / c13_);
        v35_ = a;
        v152_ = c;
        v34_ = e;
        i27_ = std::max (i27, 0.0);
        const double iR72 = (c - v134_) / kR72;

        // ---- ENV MOD: VR5 between R61 (to Q9's emitter) and the MEG, its wiper through R63 into the summing node
        const double v561 = v561_;
        double vth5 = (v561 / r1_ + v53_ / rse5_) * rp5_;
        double rt5 = rt5_;
        if (settings_.wide)
        {
            vth5 = v561 + envDepth_ * (v53_ - fit::kMegMin);     // none at rest, three times the stock depth at full
            rt5 = kR63;
        }
        const double vs = kR71 * ((vth5 - v561) / rt5 + iR72) / (1.0 + kR71 / rt5);
        v134_ = v561 + vs;

        // ---- CUT OFF: VR3 between R47 (to Q9's emitter) and +12 V, its wiper through TM3 and R73 into Q10
        const double vth3 = (v561 / r3_ + kVcc / rse3_) * rp3_;
        double i = iR73_;
        for (int it = 0; it < 2; ++it)
        {
            const double v147 = v134_ + fit::kVeb10 + kVt * std::log (std::max (i, 1e-9) / fit::kVeb10RefI);
            i = (vth3 - v147) / rt3_;
        }
        iR73_ = i;
        double iq10 = std::max (i, 1e-9);
        if (settings_.wide)
            iq10 = fit::kVeb10RefI * std::pow (iq10 / fit::kVeb10RefI, wideExponent_);
        // Q11's collector current is K * I(Q10) * exp(Vs / Vt), and I(Q10) is R73's current less Q11's base current
        const double ke = fit::kExpGain * std::exp (vs / kVt);
        double ladder = ke * iq10 / (1.0 + ke / kBetaNpn);

        // Q9 sinks the CUT OFF divider, the ENV MOD path, R71, Q10 and Q11: its Veb, and so its emitter, follow
        const double iR63 = (vth5 - v134_) / rt5;
        const double i61 = settings_.wide ? 0.0 : (vth5 - iR63 * rp5_ - v561) / r1_;
        const double i47 = (vth3 - i * rp3_ - v561) / r3_;
        const double iE9 = std::max (i47 + i61 + vs / kR71 + i + ladder, 1e-6);
        const double rBase = kR64 * kR65 / (kR64 + kR65);
        v561_ = kVref / 2.0 + rBase * iE9 / (kBetaQ9 + 1.0)
            + kVt * std::log (iE9 * kBetaQ9 / (kBetaQ9 + 1.0) / (kIsQ9 * (1.0 + v561 / kVafQ9)));

        // ---- slide: the pitch voltage reaches the oscillator through the slide capacitor while SLIDE is on
        if (slide_)
            cv_ += (cvDac_ - cv_) * slideStep_;
        else
            cv_ = cvDac_;

        // FILTER TRACKING adds a current that follows the pitch voltage, linearly
        if (settings_.tracking > 0.0)
            ladder += settings_.tracking * mod::kTrackHertzPerVolt / mod::kHertzPerAmp * (cv_ - mod::kTrackZeroVolts);
        ladderCurrent_ = std::clamp (ladder, 1e-9, mod::kMaxLadderCurrent);

        // ---- the VCA's control current: the VEG, plus the accent's current through D27. A note struck while the
        // last one is still closing keeps that tail until its own start.
        const double t = time_;
        const double veg = std::max (vegLevel (note_, t), t < note_.start ? vegLevel (previous_, t) : 0.0);
        vcaCurrent_ = veg + (sweep ? fit::kMirror * i27_ : 0.0);
        time_ += h;
    }
}
