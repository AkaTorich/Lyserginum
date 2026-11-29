// LyserginumTest --held <wav> [more]: what a long note of the real instrument tells of its filter, and whether the model
// can do the same.
// A recording of one held note is cut into frames. In each the level of every harmonic is read and divided by the
// level the same harmonic has in the model's oscillator at that pitch: what is left is the filter's response,
// sampled at the harmonics. From it: where the resonant peak stands, how far it rises over the level below it, and
// how far the response has fallen an octave above it.
// The model then plays the same note with RESONANCE at 10, 8 and 6 and a long envelope that carries its peak down
// through the whole range, and is measured the same way. Beside each recording stands the rise the model reaches
// with its peak at the same place. A recording's knob positions are not known; what can be told is whether the
// model's RESONANCE at 10 reaches what the instrument is seen to reach.
#include "engine/calibration.h"
#include "engine/engine.h"
#include "engine/oscillator.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <complex>
#include <cstdio>
#include <map>

using namespace lyserginum;

namespace
{
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kTopHz = 16000.0;
    constexpr double kFloorDb = 72.0;                   // harmonics this far under the strongest are not trusted

    struct Sound
    {
        std::vector<double> x;
        double rate = 48000.0;
    };

    Sound loadSound (const juce::File& file)
    {
        Sound sound;
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr)
            return sound;
        juce::AudioBuffer<float> buffer (1, (int) reader->lengthInSamples);
        reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, false);
        sound.rate = reader->sampleRate;
        sound.x.assign (buffer.getReadPointer (0), buffer.getReadPointer (0) + buffer.getNumSamples());
        double mean = 0.0;
        for (double v : sound.x)
            mean += v;
        mean /= (double) std::max<size_t> (1, sound.x.size());
        for (double& v : sound.x)
            v -= mean;
        return sound;
    }

    void transform (std::vector<std::complex<double>>& a)
    {
        const int n = (int) a.size();
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap (a[(size_t) i], a[(size_t) j]);
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const std::complex<double> w = std::polar (1.0, -2.0 * kPi / len);
            for (int i = 0; i < n; i += len)
            {
                std::complex<double> u = 1.0;
                for (int k = 0; k < len / 2; ++k)
                {
                    const auto p = a[(size_t) (i + k)], q = a[(size_t) (i + k + len / 2)] * u;
                    a[(size_t) (i + k)] = p + q;
                    a[(size_t) (i + k + len / 2)] = p - q;
                    u *= w;
                }
            }
        }
    }

    // The pitch of a stretch, in hertz, from its autocorrelation (30 ... 700 Hz)
    double pitchOf (const Sound& s, size_t from, size_t n)
    {
        if (from + n > s.x.size())
            return 0.0;
        const int low = (int) (s.rate / 700.0), high = std::min ((int) (s.rate / 30.0), (int) n / 2);
        std::vector<double> score ((size_t) high + 2, 0.0);
        double best = 0.0;
        int bestLag = 0;
        for (int lag = low; lag <= high; ++lag)
        {
            double sum = 0.0, e1 = 0.0, e2 = 0.0;
            for (size_t i = 0; i + (size_t) lag < n; i += 2)
            {
                const double a = s.x[from + i], b = s.x[from + i + (size_t) lag];
                sum += a * b;
                e1 += a * a;
                e2 += b * b;
            }
            score[(size_t) lag] = sum / std::sqrt (e1 * e2 + 1e-18);
            if (score[(size_t) lag] > best)
            {
                best = score[(size_t) lag];
                bestLag = lag;
            }
        }
        // the shortest lag nearly as good is the period
        for (int lag = low + 1; lag < bestLag; ++lag)
            if (score[(size_t) lag] > 0.92 * best && score[(size_t) lag] >= score[(size_t) lag - 1] && score[(size_t) lag] >= score[(size_t) lag + 1])
            {
                bestLag = lag;
                break;
            }
        return bestLag > 0 ? s.rate / bestLag : 0.0;
    }

    // The level (dB) of each harmonic about a moment: level[0] is the fundamental. A window of sixteen periods; every
    // harmonic is the strongest point of the spectrum within a third of the fundamental around its place, so a
    // pitch that drifts does not lose the high ones.
    struct Frame
    {
        double f0 = 0.0;
        std::vector<double> level;
    };

    Frame harmonicsOf (const Sound& s, double centreSeconds, double f0)
    {
        Frame frame;
        const int window = (int) (16.0 * s.rate / f0);
        const long start = (long) (centreSeconds * s.rate) - window / 2;
        if (start < 0 || start + window > (long) s.x.size())
            return frame;
        int size = 1;
        while (size < window * 4)
            size <<= 1;
        std::vector<std::complex<double>> a ((size_t) size, 0.0);
        for (int i = 0; i < window; ++i)
            a[(size_t) i] = s.x[(size_t) (start + i)] * (0.5 - 0.5 * std::cos (2.0 * kPi * i / (window - 1)));
        transform (a);
        auto magnitude = [&] (int bin) { return std::abs (a[(size_t) std::clamp (bin, 0, size / 2 - 1)]); };
        auto strongestNear = [&] (double hz, double within, double& level)
        {
            const int from = (int) ((hz - within) * size / s.rate), to = (int) ((hz + within) * size / s.rate) + 1;
            int best = from;
            for (int b = from; b <= to; ++b)
                if (magnitude (b) > magnitude (best))
                    best = b;
            level = magnitude (best);
            // between the bins by a parabola through the logarithms
            const double l0 = std::log (magnitude (best - 1) + 1e-30), l1 = std::log (level + 1e-30), l2 = std::log (magnitude (best + 1) + 1e-30);
            const double shift = std::clamp (0.5 * (l0 - l2) / (l0 - 2.0 * l1 + l2 - 1e-30), -0.5, 0.5);
            return (best + shift) * s.rate / size;
        };
        // the fundamental first, then made finer from a harmonic further up
        double level = 0.0;
        double exact = strongestNear (f0, f0 * 0.2, level);
        for (int k : { 3, 8 })
        {
            double l = 0.0;
            const double at = strongestNear (exact * k, exact * 0.3, l);
            if (l > level * 1e-3)
                exact = at / k;
        }
        frame.f0 = exact;
        const int count = (int) (std::min (kTopHz, 0.45 * s.rate) / exact);
        for (int k = 1; k <= count; ++k)
        {
            double l = 0.0;
            strongestNear (exact * k, exact / 3.0, l);
            frame.level.push_back (20.0 * std::log10 (l + 1e-30));
        }
        return frame;
    }

    // The model's oscillator alone at a pitch: the level of each of its harmonics
    std::vector<double> sourceLevels (double f0, bool square)
    {
        Sound s;
        s.rate = 192000.0;
        Oscillator oscillator;
        oscillator.reset();
        const int settle = (int) (0.6 * s.rate), count = (int) (0.6 * s.rate);
        for (int i = 0; i < settle + count; ++i)
        {
            const double v = oscillator.step (f0, 1.0 / s.rate, square);
            if (i >= settle)
                s.x.push_back (v);
        }
        double mean = 0.0;
        for (double v : s.x)
            mean += v;
        mean /= (double) s.x.size();
        for (double& v : s.x)
            v -= mean;
        return harmonicsOf (s, 0.3, f0).level;
    }

    // The filter's response read from a frame
    struct Shape
    {
        bool valid = false;
        double peakHz = 0.0, rise = 0.0, fall = 0.0;        // the peak; dB over the level below it; dB an octave above it
        double first[10] = {};                              // the first ten harmonics as they sound, dB
    };

    Shape shapeOf (const Frame& frame, const std::vector<double>& source, bool oddOnly)
    {
        Shape shape;
        const int count = (int) std::min (frame.level.size(), source.size());
        if (count < 6)
            return shape;
        double strongest = -1e9;
        for (int k = 0; k < count; ++k)
            strongest = std::max (strongest, frame.level[(size_t) k]);
        std::vector<double> response ((size_t) count, -1e9);
        std::vector<bool> use ((size_t) count, false);
        for (int k = 0; k < count; ++k)
        {
            use[(size_t) k] = frame.level[(size_t) k] > strongest - kFloorDb && ! (oddOnly && (k + 1) % 2 == 0);
            response[(size_t) k] = frame.level[(size_t) k] - source[(size_t) k];
        }
        int peak = -1;
        for (int k = 1; k < count; ++k)
            if (use[(size_t) k] && (peak < 0 || response[(size_t) k] > response[(size_t) peak]))
                peak = k;
        if (peak < 0)
            return shape;
        shape.peakHz = frame.f0 * (peak + 1);
        std::vector<double> below;
        for (int k = 0; k < peak; ++k)
            if (use[(size_t) k] && frame.f0 * (k + 1) <= shape.peakHz * 0.5)
                below.push_back (response[(size_t) k]);
        if (below.empty())
            below.push_back (response[0]);
        std::sort (below.begin(), below.end());
        shape.rise = response[(size_t) peak] - below[below.size() / 2];
        const int above = 2 * (peak + 1) - 1;
        shape.fall = above < count && frame.level[(size_t) above] > strongest - kFloorDb - 12.0
                         ? response[(size_t) above] - response[(size_t) peak] : -99.0;
        for (int k = 0; k < 10 && k < count; ++k)
            shape.first[k] = frame.level[(size_t) k];
        shape.valid = true;
        return shape;
    }

    bool looksSquare (const Frame& frame)
    {
        if (frame.level.size() < 4)
            return false;
        return 0.5 * (frame.level[1] + frame.level[3]) < 0.5 * (frame.level[0] + frame.level[2]) - 9.0;
    }

    // The model holding the same note while a long envelope carries the peak down the whole range
    std::vector<Shape> modelSweep (double f0, bool square, double resonance, const std::vector<double>& source)
    {
        const double rate = 48000.0, seconds = 9.0;
        Engine engine;
        engine.prepare (rate);
        Settings settings;
        settings.cutoff = 0.5;
        settings.resonance = resonance;
        settings.envMod = 1.0;
        settings.decay = 1.0;
        settings.accent = 0.0;
        settings.volume = 0.4;
        settings.square = square;
        engine.setSettings (settings);
        Sound s;
        s.rate = rate;
        std::vector<float> out ((size_t) (seconds * rate));
        LineEvent events[2];
        events[0].offset = 2400;
        events[0].kind = LineEvent::kPitch;
        events[0].value = 2.0 + std::log2 (f0 / fit::kLowC);
        events[1].offset = 2400;
        events[1].kind = LineEvent::kGate;
        events[1].value = 1.0;
        engine.render (out.data(), (int) out.size(), events, 2);
        s.x.assign (out.begin(), out.end());
        std::vector<Shape> shapes;
        for (double t = 0.25; t < seconds - 0.3; t += 0.02)
        {
            const auto shape = shapeOf (harmonicsOf (s, t, f0), source, square);
            if (shape.valid)
                shapes.push_back (shape);
        }
        return shapes;
    }

    // The most the model rises with its peak within a tenth of the place asked for
    double modelRiseAt (const std::vector<Shape>& sweep, double hz, double* fall = nullptr)
    {
        double best = -99.0;
        for (const auto& shape : sweep)
            if (shape.peakHz > hz / 1.1 && shape.peakHz < hz * 1.1 && shape.rise > best)
            {
                best = shape.rise;
                if (fall != nullptr)
                    *fall = shape.fall;
            }
        return best;
    }
}

int heldNotes (const juce::StringArray& files)
{
    struct Key
    {
        int cents;
        bool square;
        bool operator< (const Key& other) const { return cents != other.cents ? cents < other.cents : square < other.square; }
    };
    std::map<Key, std::vector<std::vector<Shape>>> sweeps;      // per pitch and wave: RESONANCE 10, 8, 6
    const double resonances[] = { 1.0, 0.8, 0.6 };

    std::printf ("each recording: the note; then the frames (time: where the peak stands / dB it rises over the level below it);\n");
    std::printf ("then its highest rise and what the model reaches with its peak at the same place\n\n");
    for (const auto& name : files)
    {
        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (name);
        const Sound sound = loadSound (file);
        if (sound.x.size() < (size_t) sound.rate / 4)
        {
            std::printf ("%s: cannot read, or too short\n", file.getFileName().toRawUTF8());
            continue;
        }
        const double seconds = (double) sound.x.size() / sound.rate;
        const double f0 = pitchOf (sound, (size_t) (0.25 * (double) sound.x.size()), (size_t) std::min (0.4 * sound.rate, 0.5 * (double) sound.x.size()));
        if (f0 < 30.0)
        {
            std::printf ("%s: no pitch found\n", file.getFileName().toRawUTF8());
            continue;
        }
        const double margin = 8.5 / f0;                 // half a window
        const Frame middle = harmonicsOf (sound, std::clamp (0.3 * seconds, margin, seconds - margin), f0);
        if (middle.level.empty())
        {
            std::printf ("%s: too short for this pitch\n", file.getFileName().toRawUTF8());
            continue;
        }
        const bool square = looksSquare (middle);
        const Key key { (int) std::lround (1200.0 * std::log2 (middle.f0 / 440.0) / 50.0), square };
        const auto source = sourceLevels (middle.f0, square);
        if (sweeps.find (key) == sweeps.end())
            for (double r : resonances)
                sweeps[key].push_back (modelSweep (middle.f0, square, r, source));

        std::printf ("%s: %.2f s, %.1f Hz (%s), %s\n  ", file.getFileName().toRawUTF8(), seconds, middle.f0,
                     juce::MidiMessage::getMidiNoteName ((int) std::lround (69.0 + 12.0 * std::log2 (middle.f0 / 440.0)), true, true, 3).toRawUTF8(),
                     square ? "square" : "sawtooth");
        Shape highest, widest;
        double highestAt = 0.0, widestAt = margin;
        const double stepSeconds = std::max (0.1, (seconds - 2.0 * margin) / 9.0);
        for (double t = margin; t <= seconds - margin + 1e-9; t += stepSeconds)
        {
            const auto shape = shapeOf (harmonicsOf (sound, t, middle.f0), source, square);
            if (! shape.valid)
                continue;
            std::printf ("%.2f: %.0f Hz / %+.1f   ", t, shape.peakHz, shape.rise);
            if (! highest.valid || shape.rise > highest.rise)
            {
                highest = shape;
                highestAt = t;
            }
            if (! widest.valid || shape.peakHz > widest.peakHz)
            {
                widest = shape;
                widestAt = t;
            }
        }
        {
            // the oscillator's own shape: the first harmonics against the fundamental, where the filter stands
            // highest, beside the same harmonics of the model's oscillator alone
            const Frame open = harmonicsOf (sound, widestAt, middle.f0);
            std::printf ("\n  harmonics 2 ... 10 against the first at %.2f s (dB):", widestAt);
            for (int k = 1; k < 10 && k < (int) open.level.size(); ++k)
                std::printf (" %+.0f", open.level[(size_t) k] - open.level[0]);
            std::printf ("\n  the model's oscillator alone:                       ");
            for (int k = 1; k < 10 && k < (int) source.size(); ++k)
                std::printf (" %+.0f", source[(size_t) k] - source[0]);
            // and the model's own sound with its peak nearest that place (RESONANCE 10, then 6)
            for (int which : { 0, 2 })
            {
                const Shape* nearest = nullptr;
                for (const auto& shape : sweeps[key][(size_t) which])
                    if (nearest == nullptr || std::abs (std::log (shape.peakHz / widest.peakHz)) < std::abs (std::log (nearest->peakHz / widest.peakHz)))
                        nearest = &shape;
                if (nearest == nullptr)
                    continue;
                std::printf ("\n  the model's sound, RESONANCE %2.0f, peak at %5.0f Hz:   ", resonances[which] * 10.0, nearest->peakHz);
                for (int k = 1; k < 10; ++k)
                    std::printf (" %+.0f", nearest->first[k] - nearest->first[0]);
            }
        }
        if (! highest.valid)
        {
            std::printf ("\n  nothing to read\n");
            continue;
        }
        // finer about the highest: the peak passing over a harmonic
        for (double t = std::max (margin, highestAt - stepSeconds); t <= std::min (seconds - margin, highestAt + stepSeconds); t += 0.02)
        {
            const auto shape = shapeOf (harmonicsOf (sound, t, middle.f0), source, square);
            if (shape.valid && shape.rise > highest.rise)
                highest = shape;
        }
        std::printf ("\n  the highest rise: %+.1f dB with the peak at %.0f Hz (an octave above it %+.1f dB). The model there:", highest.rise, highest.peakHz, highest.fall);
        for (int i = 0; i < 3; ++i)
        {
            double fall = -99.0;
            const double rise = modelRiseAt (sweeps[key][(size_t) i], highest.peakHz, &fall);
            if (rise > -90.0)
                std::printf (" RESONANCE %.0f %+.1f dB (%+.1f);", resonances[i] * 10.0, rise, fall);
            else
                std::printf (" RESONANCE %.0f: its peak does not come there;", resonances[i] * 10.0);
        }
        std::printf ("\n");
        std::fflush (stdout);
    }
    return 0;
}
