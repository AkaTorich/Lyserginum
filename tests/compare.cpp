// LyserginumTest --compare <recording.wav>: sets the model beside a recording of the real instrument.
// The recording's line is read first (the step's length, each step's pitch, rests, slides, accents); the model then
// plays the same line, its knobs are turned until its spectra come closest to the recording's (CUT OFF, RESONANCE,
// ENV MOD, DECAY, ACCENT, both waveforms), and what is left of the difference is printed: per third-octave band,
// in decibels, over all the notes. Nothing here is judged by ear.
#include "engine/calibration.h"
#include "engine/engine.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_graphics/juce_graphics.h>

#include <complex>
#include <cstdio>

using namespace lyserginum;

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kHop = 240;                           // 5 ms
    constexpr int kWindow = 2048;
    constexpr int kBands = 22;                          // third octaves from 63 Hz

    struct RefStep
    {
        bool rest = true, accent = false, slide = false;
        double midi = 36.0, level = 0.0;
    };

    struct Line
    {
        std::vector<RefStep> steps;
        double stepSamples = 6000.0, offset = 0.0, tuneCents = 0.0;
    };

    std::vector<float> load (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr)
            return {};
        juce::AudioBuffer<float> buffer (1, (int) reader->lengthInSamples);
        reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, false);
        // to the model's rate, by straight lines between the samples (the recordings are 22 kHz, eight bits)
        const double ratio = reader->sampleRate / kRate;
        std::vector<float> out ((size_t) ((double) buffer.getNumSamples() / ratio));
        const float* in = buffer.getReadPointer (0);
        double mean = 0.0;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            mean += in[i];
        mean /= juce::jmax (1, buffer.getNumSamples());
        for (size_t i = 0; i < out.size(); ++i)
        {
            const double at = (double) i * ratio;
            const int a = (int) at, b = juce::jmin (a + 1, buffer.getNumSamples() - 1);
            out[i] = (float) (in[a] + (in[b] - in[a]) * (at - a) - mean);
        }
        return out;
    }

    double rmsOf (const std::vector<float>& x, double from, double to)
    {
        const size_t a = (size_t) juce::jlimit (0.0, (double) x.size(), from), b = (size_t) juce::jlimit (0.0, (double) x.size(), to);
        double sum = 0.0;
        for (size_t i = a; i < b; ++i)
            sum += (double) x[i] * x[i];
        return b > a ? std::sqrt (sum / (double) (b - a)) : 0.0;
    }

    // The pitch of a stretch of sound, from its autocorrelation, as a MIDI note number
    double pitchOf (const std::vector<float>& x, double from, double to)
    {
        const int a = (int) from, n = (int) (to - from);
        if (a < 0 || n < 600 || a + n > (int) x.size())
            return 0.0;
        double best = 0.0;
        int bestLag = 0;
        std::vector<double> scores (1300, 0.0);
        for (int lag = 60; lag < 1250 && lag < n / 2; ++lag)            // 800 Hz down to 38 Hz
        {
            double sum = 0.0, e1 = 0.0, e2 = 0.0;
            for (int i = 0; i < n - lag; i += 2)
            {
                sum += (double) x[(size_t) (a + i)] * x[(size_t) (a + i + lag)];
                e1 += (double) x[(size_t) (a + i)] * x[(size_t) (a + i)];
                e2 += (double) x[(size_t) (a + i + lag)] * x[(size_t) (a + i + lag)];
            }
            scores[(size_t) lag] = sum / std::sqrt (e1 * e2 + 1e-12);
            if (scores[(size_t) lag] > best)
            {
                best = scores[(size_t) lag];
                bestLag = lag;
            }
        }
        if (bestLag == 0)
            return 0.0;
        // the shortest lag nearly as good is the period (a longer one is two or three periods)
        for (int lag = 60; lag < bestLag; ++lag)
            if (scores[(size_t) lag] > 0.9 * best && scores[(size_t) lag] >= scores[(size_t) lag - 1] && scores[(size_t) lag] >= scores[(size_t) lag + 1])
            {
                bestLag = lag;
                break;
            }
        const double s0 = scores[(size_t) bestLag - 1], s1 = scores[(size_t) bestLag], s2 = scores[(size_t) bestLag + 1];
        const double fine = bestLag + 0.5 * (s0 - s2) / (s0 - 2.0 * s1 + s2 - 1e-12);
        return 69.0 + 12.0 * std::log2 (kRate / fine / 440.0);
    }

    Line readLine (const std::vector<float>& x)
    {
        Line line;
        const int frames = (int) x.size() / kHop;
        std::vector<double> rise ((size_t) frames, 0.0);
        double before = 1e-6;
        for (int i = 0; i < frames; ++i)
        {
            const double now = rmsOf (x, i * kHop, (i + 1) * kHop) + 1e-6;
            rise[(size_t) i] = std::max (0.0, std::log (now / before));
            before = now;
        }
        // the step's length: where the rises repeat (80 ... 250 ms)
        double best = -1.0;
        int bestLag = 25;
        for (int lag = 16; lag <= 50; ++lag)
        {
            double sum = 0.0;
            for (int i = 0; i + lag < frames; ++i)
                sum += rise[(size_t) i] * rise[(size_t) (i + lag)];
            sum /= (double) (frames - lag);
            if (sum > best)
            {
                best = sum;
                bestLag = lag;
            }
        }
        // a line of sixteenths repeats at two and three steps as well: the shortest lag nearly as strong is the step
        {
            std::vector<double> strength (51, 0.0);
            for (int lag = 16; lag <= 50; ++lag)
            {
                double sum = 0.0;
                for (int i = 0; i + lag < frames; ++i)
                    sum += rise[(size_t) i] * rise[(size_t) (i + lag)];
                strength[(size_t) lag] = sum / (double) (frames - lag);
            }
            for (int lag = 17; lag < bestLag; ++lag)
                if (strength[(size_t) lag] > 0.6 * best && strength[(size_t) lag] >= strength[(size_t) lag - 1]
                    && strength[(size_t) lag] >= strength[(size_t) lag + 1])
                {
                    bestLag = lag;
                    break;
                }
        }
        // finer: the lag that keeps the rises in step over the whole recording
        double bestFine = -1.0, fineLag = bestLag;
        double bestPhase = 0.0;
        for (double lag = bestLag - 1.0; lag <= bestLag + 1.0; lag += 0.02)
            for (double phase = 0.0; phase < lag; phase += 0.5)
            {
                double sum = 0.0;
                for (double at = phase; at < frames - 1; at += lag)
                    sum += rise[(size_t) at] + 0.5 * rise[(size_t) at + 1];
                if (sum > bestFine)
                {
                    bestFine = sum;
                    fineLag = lag;
                    bestPhase = phase;
                }
            }
        line.stepSamples = fineLag * kHop;
        line.offset = bestPhase * kHop;

        const int count = (int) (((double) x.size() - line.offset) / line.stepSamples);
        std::vector<double> levels;
        for (int s = 0; s < count; ++s)
        {
            const double start = line.offset + s * line.stepSamples;
            RefStep step;
            step.level = rmsOf (x, start + 0.1 * line.stepSamples, start + 0.5 * line.stepSamples);
            line.steps.push_back (step);
            levels.push_back (step.level);
        }
        if (levels.empty())
            return line;
        auto sorted = levels;
        std::sort (sorted.begin(), sorted.end());
        const double loud = sorted[sorted.size() * 3 / 4];
        std::vector<double> cents;
        for (int s = 0; s < count; ++s)
        {
            auto& step = line.steps[(size_t) s];
            const double start = line.offset + s * line.stepSamples;
            step.rest = step.level < 0.2 * loud;
            if (step.rest)
                continue;
            step.midi = pitchOf (x, start + 0.25 * line.stepSamples, start + 0.6 * line.stepSamples);
            if (step.midi < 20.0)
            {
                step.rest = true;
                continue;
            }
            cents.push_back ((step.midi - std::round (step.midi)) * 100.0);
            step.accent = step.level > 1.3 * loud;
        }
        if (! cents.empty())
        {
            std::sort (cents.begin(), cents.end());
            line.tuneCents = cents[cents.size() / 2];
        }
        // with the resonance on one harmonic, a note's strongest period can be a harmonic's: a line keeps within
        // about two octaves, so a note found far above the line's lower notes is brought down by octaves
        std::vector<double> pitches;
        for (const auto& step : line.steps)
            if (! step.rest)
                pitches.push_back (step.midi);
        if (! pitches.empty())
        {
            std::sort (pitches.begin(), pitches.end());
            const double low = pitches[pitches.size() / 3];
            for (auto& step : line.steps)
                while (! step.rest && step.midi > low + 15.0)
                    step.midi -= 12.0;
        }
        for (int s = 0; s + 1 < count; ++s)
        {
            auto& step = line.steps[(size_t) s];
            const auto& next = line.steps[(size_t) s + 1];
            if (step.rest || next.rest)
                continue;
            // no dip of the level between two notes of different pitch: the first slides into the second
            const double start = line.offset + s * line.stepSamples;
            const double gap = rmsOf (x, start + 0.8 * line.stepSamples, start + 1.0 * line.stepSamples);
            step.slide = gap > 0.6 * step.level && std::abs (std::round (step.midi) - std::round (next.midi)) >= 1.0;
        }
        return line;
    }

    std::vector<float> play (const Line& line, const Settings& settings, size_t length)
    {
        Engine engine;
        engine.prepare (kRate);
        engine.setSettings (settings);
        std::vector<LineEvent> events;
        auto push = [&] (double at, LineEvent::Kind kind, double value)
        {
            LineEvent e;
            e.offset = (int) at;
            e.kind = kind;
            e.value = value;
            events.push_back (e);
        };
        bool slideBefore = false;
        for (size_t s = 0; s < line.steps.size(); ++s)
        {
            const auto& step = line.steps[s];
            const double on = line.offset + (double) s * line.stepSamples, off = on + fit::kGateFraction * line.stepSamples;
            push (on, LineEvent::kSlide, slideBefore ? 1.0 : 0.0);
            if (! step.rest)
            {
                push (on, LineEvent::kAccent, step.accent ? 1.0 : 0.0);
                push (on, LineEvent::kPitch, 2.0 + (std::round (step.midi) + line.tuneCents / 100.0 - 36.0) / 12.0);
                push (on, LineEvent::kGate, 1.0);
            }
            if (step.rest || ! step.slide)
                push (off, LineEvent::kGate, 0.0);
            slideBefore = ! step.rest && step.slide;
        }
        std::vector<float> out (length);
        engine.render (out.data(), (int) length, events.data(), (int) events.size());
        return out;
    }

    // The spectrum of a windowed stretch: every bin up to half the rate. `span` is how many samples in the middle
    // of the stretch the window lets through (all of it unless told): a short span follows quick changes better
    void spectrumOf (const std::vector<float>& x, double from, std::vector<std::complex<double>>& a, int span = kWindow)
    {
        a.assign ((size_t) kWindow, 0.0);
        const size_t start = (size_t) std::max (0.0, from);
        const int first = (kWindow - span) / 2;
        for (int i = 0; i < span; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (span - 1));
            const size_t at = start + (size_t) (first + i);
            a[(size_t) (first + i)] = at < x.size() ? x[at] * w : 0.0;
        }
        // a plain radix-2 transform
        for (int i = 1, j = 0; i < kWindow; ++i)
        {
            int bit = kWindow >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap (a[(size_t) i], a[(size_t) j]);
        }
        for (int len = 2; len <= kWindow; len <<= 1)
        {
            const std::complex<double> w = std::polar (1.0, -2.0 * juce::MathConstants<double>::pi / len);
            for (int i = 0; i < kWindow; i += len)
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

    // Third-octave levels (dB) of a windowed stretch
    void bandsOf (const std::vector<float>& x, double from, double* bands)
    {
        std::vector<std::complex<double>> a;
        spectrumOf (x, from, a);
        for (int b = 0; b < kBands; ++b)
        {
            const double lo = 63.0 * std::pow (2.0, (b - 0.5) / 3.0), hi = 63.0 * std::pow (2.0, (b + 0.5) / 3.0);
            double sum = 0.0;
            for (int k = (int) (lo * kWindow / kRate); k <= (int) (hi * kWindow / kRate) && k < kWindow / 2; ++k)
                sum += std::norm (a[(size_t) k]);
            bands[b] = 10.0 * std::log10 (sum + 1e-12);
        }
    }

    // A sound as a picture: time runs to the right (5 ms a column), pitch upward from 40 Hz to 10 kHz (an octave is
    // kOctaveRows rows), brightness is the level within 60 dB of the sound's loudest point. Lines are drawn at
    // 100 Hz, 1 kHz and 10 kHz.
    constexpr int kPictureRows = 360;
    constexpr double kPictureLow = 40.0, kPictureHigh = 16000.0;

    juce::Image pictureOf (const std::vector<float>& x, int columns, double from = 0.0, double hop = kHop, int span = kWindow)
    {
        juce::Image image (juce::Image::RGB, columns, kPictureRows, true);
        std::vector<std::vector<double>> levels ((size_t) columns, std::vector<double> ((size_t) kPictureRows, -200.0));
        std::vector<std::complex<double>> a;
        double top = -200.0;
        for (int c = 0; c < columns; ++c)
        {
            spectrumOf (x, from + (double) c * hop - kWindow / 2, a, span);
            for (int r = 0; r < kPictureRows; ++r)
            {
                const double lo = kPictureLow * std::pow (kPictureHigh / kPictureLow, (double) r / kPictureRows);
                const double hi = kPictureLow * std::pow (kPictureHigh / kPictureLow, (double) (r + 1) / kPictureRows);
                const int low = (int) (lo * kWindow / kRate), to = juce::jmax (low, (int) (hi * kWindow / kRate));
                double sum = 0.0;
                for (int k = low; k <= to && k < kWindow / 2; ++k)
                    sum = std::max (sum, std::norm (a[(size_t) k]));
                const double db = 10.0 * std::log10 (sum + 1e-20);
                levels[(size_t) c][(size_t) r] = db;
                top = std::max (top, db);
            }
        }
        for (int c = 0; c < columns; ++c)
            for (int r = 0; r < kPictureRows; ++r)
            {
                const double v = juce::jlimit (0.0, 1.0, (levels[(size_t) c][(size_t) r] - (top - 60.0)) / 60.0);
                // black, violet, orange, white
                const auto colour = juce::Colour::fromFloatRGBA ((float) std::pow (v, 0.8), (float) std::pow (v, 2.2),
                                                                 (float) (0.6 * std::sin (v * 3.0) * (1.0 - v) + std::pow (v, 5.0)), 1.0f);
                image.setPixelAt (c, kPictureRows - 1 - r, colour);
            }
        for (double hz : { 100.0, 1000.0, 10000.0 })
        {
            const int r = (int) (kPictureRows * std::log (hz / kPictureLow) / std::log (kPictureHigh / kPictureLow));
            for (int c = 0; c < columns; c += 4)
                image.setPixelAt (c, kPictureRows - 1 - r, juce::Colours::grey);
        }
        return image;
    }

    // The recording above, the model below, on one sheet; with a stretch named (seconds), only that, drawn finer
    void writePictures (const std::vector<float>& reference, const std::vector<float>& model, const juce::File& file,
                        double fromSeconds = 0.0, double lengthSeconds = 0.0)
    {
        const bool part = lengthSeconds > 0.0;
        const int columns = part ? 1200 : (int) (reference.size() / kHop);
        const double from = part ? fromSeconds * kRate : 0.0, hop = part ? lengthSeconds * kRate / columns : kHop;
        juce::Image sheet (juce::Image::RGB, columns, kPictureRows * 2 + 8, true);
        juce::Graphics g (sheet);
        g.fillAll (juce::Colours::darkgrey);
        const int span = part ? 512 : kWindow;
        g.drawImageAt (pictureOf (reference, columns, from, hop, span), 0, 0);
        g.drawImageAt (pictureOf (model, columns, from, hop, span), 0, kPictureRows + 8);
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat png;
        if (out.openedOk())
            png.writeImageToStream (sheet, out);
    }

    // The spectra of every note at two moments, each recording's own mean level taken out
    std::vector<double> picture (const std::vector<float>& x, const Line& line)
    {
        std::vector<double> all;
        for (size_t s = 0; s < line.steps.size(); ++s)
        {
            if (line.steps[s].rest)
                continue;
            for (double moment : { 0.05, 0.45 })
            {
                double bands[kBands];
                bandsOf (x, line.offset + ((double) s + moment) * line.stepSamples, bands);
                all.insert (all.end(), bands, bands + kBands);
            }
        }
        double mean = 0.0;
        for (double v : all)
            mean += v;
        mean /= (double) std::max<size_t> (1, all.size());
        for (double& v : all)
            v -= mean;
        return all;
    }

    // The root mean square difference, in dB, over the bands the recording holds above its noise
    double distance (const std::vector<double>& reference, const std::vector<double>& model, double* perBand = nullptr)
    {
        double top = -1e9;
        for (double v : reference)
            top = std::max (top, v);
        double sum = 0.0, bandSum[kBands] = {};
        int count = 0, bandCount[kBands] = {};
        for (size_t i = 0; i < reference.size() && i < model.size(); ++i)
        {
            const int band = (int) (i % kBands);
            if (band >= 20 || reference[i] < top - 36.0)        // the recordings end near 10 kHz and carry eight-bit noise
                continue;
            const double d = model[i] - reference[i];
            sum += d * d;
            bandSum[band] += d;
            ++bandCount[band];
            ++count;
        }
        if (perBand != nullptr)
            for (int b = 0; b < kBands; ++b)
                perBand[b] = bandCount[b] > 0 ? bandSum[b] / bandCount[b] : 0.0;
        return count > 0 ? std::sqrt (sum / count) : 1e9;
    }
}

// LyserginumTest --picture <wav> <png>: a recording alone as a picture (time to the right, 5 ms a column; pitch upward
// from 40 Hz to 16 kHz with dotted lines at 100 Hz, 1 kHz and 10 kHz; brightness is the level over 60 dB)
int pictureOfRecording (const juce::File& file, const juce::File& png, double fromSeconds, double lengthSeconds)
{
    const auto sound = load (file);
    if (sound.empty())
    {
        std::printf ("cannot read %s\n", file.getFullPathName().toRawUTF8());
        return 1;
    }
    double peak = 0.0;
    for (float v : sound)
        peak = std::max (peak, (double) std::abs (v));
    // a stretch alone (seconds), drawn finer, or the whole recording
    const bool part = lengthSeconds > 0.0;
    const auto image = part ? pictureOf (sound, 1200, fromSeconds * kRate, lengthSeconds * kRate / 1200.0, 512)
                            : pictureOf (sound, (int) (sound.size() / kHop));
    png.deleteFile();
    juce::FileOutputStream out (png);
    juce::PNGImageFormat format;
    if (out.openedOk())
        format.writeImageToStream (image, out);
    std::printf ("%s: %.2f s, peak %.3f, rms %.4f -> %s (%d x %d)\n", file.getFileName().toRawUTF8(), sound.size() / kRate, peak,
                 rmsOf (sound, 0.0, (double) sound.size()), png.getFileName().toRawUTF8(), image.getWidth(), image.getHeight());
    return 0;
}

int compareWithRecording (const juce::File& file, const juce::File& sheet, const juce::StringArray& given)
{
    const auto reference = load (file);
    if (reference.empty())
    {
        std::printf ("cannot read %s\n", file.getFullPathName().toRawUTF8());
        return 1;
    }
    const Line line = readLine (reference);
    std::printf ("%s: %.2f s, a step %.1f ms (%.1f BPM), %d steps, the tuning %+.0f cents\n", file.getFileName().toRawUTF8(),
                 reference.size() / kRate, line.stepSamples / kRate * 1000.0, 15.0 * kRate / line.stepSamples,
                 (int) line.steps.size(), line.tuneCents);
    std::printf ("the line: ");
    for (const auto& step : line.steps)
    {
        if (step.rest)
            std::printf ("-- ");
        else
            std::printf ("%s%d%s%s ", juce::MidiMessage::getMidiNoteName ((int) std::round (step.midi), true, false, 3).toRawUTF8(),
                         (int) std::round (step.midi) / 12 - 1, step.accent ? "!" : "", step.slide ? "~" : "");
    }
    std::printf ("\n");

    const auto target = picture (reference, line);
    double Settings::* const knobs[] = { &Settings::cutoff, &Settings::resonance, &Settings::envMod, &Settings::decay, &Settings::accent };
    const char* const names[] = { "CUT OFF", "RESONANCE", "ENV MOD", "DECAY", "ACCENT" };

    Settings best;
    double bestDistance = 1e9;
    if (given.size() >= 6)
    {
        // the knobs are named: SAW or SQUARE, then CUT OFF, RESONANCE, ENV MOD, DECAY, ACCENT as 0 ... 10
        best.square = given[0].equalsIgnoreCase ("square");
        for (int i = 0; i < 5; ++i)
            best.*knobs[i] = juce::jlimit (0.0, 1.0, given[i + 1].getDoubleValue() / 10.0);
    }
    for (int wave = 0; wave < 2 && given.size() < 6; ++wave)
    {
        Settings s;
        s.square = wave == 1;
        double d = distance (target, picture (play (line, s, reference.size()), line));
        for (int pass = 0; pass < 3; ++pass)
            for (auto knob : knobs)
            {
                const double centre = s.*knob, span = pass == 0 ? 0.5 : pass == 1 ? 0.16 : 0.05;
                for (int k = -3; k <= 3; ++k)
                {
                    if (k == 0)
                        continue;
                    Settings trial = s;
                    trial.*knob = juce::jlimit (0.0, 1.0, (pass == 0 ? 0.5 : centre) + span * k / 3.0);
                    const double td = distance (target, picture (play (line, trial, reference.size()), line));
                    if (td < d)
                    {
                        d = td;
                        s = trial;
                    }
                }
            }
        std::printf ("%s: the closest is %.2f dB apart\n", wave == 1 ? "square" : "sawtooth", d);
        if (d < bestDistance)
        {
            bestDistance = d;
            best = s;
        }
    }

    std::printf ("\nthe closest setting: %s", best.square ? "SQUARE" : "SAW");
    for (int i = 0; i < 5; ++i)
        std::printf (", %s %.1f", names[i], best.*knobs[i] * 10.0);
    double perBand[kBands];
    const double d = distance (target, picture (play (line, best, reference.size()), line), perBand);
    std::printf ("\nwhat is left between the model and the recording: %.2f dB (root mean square, third-octave bands, all notes)\n", d);
    std::printf ("the model against the recording, band by band (dB):\n");
    for (int b = 0; b < 20; ++b)
        std::printf ("  %5.0f Hz %+5.1f\n", 63.0 * std::pow (2.0, b / 3.0), perBand[b]);
    if (sheet != juce::File())
    {
        // "from=1.0" and "length=0.5" among the knobs: only that stretch, drawn finer
        double fromSeconds = 0.0, lengthSeconds = 0.0;
        for (const auto& word : given)
        {
            if (word.startsWith ("from="))
                fromSeconds = word.substring (5).getDoubleValue();
            if (word.startsWith ("length="))
                lengthSeconds = word.substring (7).getDoubleValue();
        }
        writePictures (reference, play (line, best, reference.size()), sheet, fromSeconds, lengthSeconds);
        std::printf ("the recording (above) and the model (below) as pictures: %s\n", sheet.getFullPathName().toRawUTF8());
    }
    return 0;
}
