// AcidumTest: checks of the sound and the window without a DAW.
//   AcidumTest [folder]            all checks; with a folder, window snapshots are written there
//   AcidumTest --profile           what a block costs: playing, the VCA shut, silent
//   AcidumTest --levels <bank>     plays every preset of a bank file and rewrites its VOLUME so all are equally loud
//   AcidumTest --render <folder>   writes the factory patterns as WAV files, to listen to
//   AcidumTest --compare <wav>     sets the model beside a recording of the real instrument (compare.cpp)
//   AcidumTest --skin-template <folder>   writes the built-in look as a skin folder, as Export Skin does
//   AcidumTest --window [seconds]  the load with the window open and the sound in real time: ten presets, each
//                                  played for that long (15 s), then the step sequencer (window_load.cpp).
//                                  With "awake" after it the sound's thread does not sleep between blocks: what
//                                  the same work costs when the processor is not let to slow down
#include "plugin/plugin_processor.h"
#include "ui/plugin_editor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <chrono>
#include <cstdio>

using namespace acidum;

int compareWithRecording (const juce::File& file);      // compare.cpp
int windowLoad (double seconds, bool awake);            // window_load.cpp

namespace
{
    int failures = 0;
    constexpr double kRate = 48000.0;

    void check (bool ok, const juce::String& what, const juce::String& detail = {})
    {
        std::printf ("%s  %s%s%s\n", ok ? "ok  " : "FAIL", what.toRawUTF8(), detail.isEmpty() ? "" : ": ", detail.toRawUTF8());
        if (! ok)
            ++failures;
    }

    LineEvent line (int offset, LineEvent::Kind kind, double value)
    {
        LineEvent e;
        e.offset = offset;
        e.kind = kind;
        e.value = value;
        return e;
    }

    std::vector<float> render (Engine& engine, double seconds, const std::vector<LineEvent>& events = {})
    {
        std::vector<float> out ((size_t) (seconds * kRate));
        engine.render (out.data(), (int) out.size(), events.data(), (int) events.size());
        return out;
    }

    double rms (const std::vector<float>& x, size_t from = 0)
    {
        double sum = 0.0;
        for (size_t i = from; i < x.size(); ++i)
            sum += (double) x[i] * x[i];
        return std::sqrt (sum / (double) std::max<size_t> (1, x.size() - from));
    }

    // The pitch of a steady tone, from its upward zero crossings
    double pitchOf (const std::vector<float>& x, size_t from)
    {
        double first = -1.0, last = -1.0;
        int count = 0;
        for (size_t i = from + 1; i < x.size(); ++i)
            if (x[i - 1] < 0.0f && x[i] >= 0.0f)
            {
                const double at = (double) i - x[i] / (x[i] - x[i - 1]);
                if (first < 0.0)
                    first = at;
                last = at;
                ++count;
            }
        return count > 1 ? (count - 1) * kRate / (last - first) : 0.0;
    }

    // ---- the sound ----

    void soundChecks()
    {
        {
            // tuning: the service notes give 110 Hz at the A key, 2.750 V
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.cutoff = 0.2;
            s.resonance = 0.0;
            s.envMod = 0.0;
            engine.setSettings (s);
            const auto out = render (engine, 1.0, { line (0, LineEvent::kPitch, 2.75), line (0, LineEvent::kGate, 1.0) });
            const double hz = pitchOf (out, (size_t) (0.3 * kRate));
            check (std::abs (hz - 110.0) < 0.3, "the A key sounds at 110 Hz", juce::String (hz, 3) + " Hz");
            bool finite = true;
            float peak = 0.0f;
            for (float v : out)
            {
                finite = finite && std::isfinite (v);
                peak = std::max (peak, std::abs (v));
            }
            check (finite && peak < 1.0f && rms (out, (size_t) (0.1 * kRate)) > 0.005, "a note sounds and stays in range",
                   "peak " + juce::String (peak, 3) + ", rms " + juce::String (rms (out, (size_t) (0.1 * kRate)), 4));
        }
        {
            // the filter: its peak with CUT OFF at half and full RESONANCE (the trimmer is set for about 500 Hz there)
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.resonance = 1.0;
            s.envMod = 0.0;
            engine.setSettings (s);
            const double current = engine.voice().lines().ladderCurrent();
            double best = 0.0, bestHz = 0.0;
            for (double hz = 60.0; hz < 8000.0; hz *= 1.01)
            {
                const double gain = engine.voice().filter().response (hz, current);
                if (gain > best)
                {
                    best = gain;
                    bestHz = hz;
                }
            }
            check (bestHz > 250.0 && bestHz < 900.0, "the filter peaks near 500 Hz at CUT OFF half",
                   juce::String (bestHz, 1) + " Hz at " + juce::String (current * 1e6, 2) + " uA");
            // an octave above the peak the slope is that of the ladder: steeper than 12 dB, the fourth pole stands higher
            const double below = engine.voice().filter().response (bestHz * 4.0, current);
            const double above = engine.voice().filter().response (bestHz * 8.0, current);
            const double slope = 20.0 * std::log10 (above / below);
            check (slope < -15.0 && slope > -26.0, "the slope above the cutoff is the ladder's", juce::String (slope, 1) + " dB per octave");
        }
        {
            // the envelope: the service notes give 200 ms at DECAY's least and 2.5 s at its most (to a tenth)
            double times[2] = {};
            for (int k = 0; k < 2; ++k)
            {
                ControlPath control;
                control.prepare (kRate);
                Settings s;
                s.decay = k;
                control.setSettings (s);
                control.setGate (true);
                double top = 0.0;
                for (int i = 0; i < (int) (6.0 * kRate); ++i)
                {
                    control.step();
                    top = std::max (top, control.envelopeVolts());
                    if (i > 480 && control.envelopeVolts() < 0.1 * top)
                    {
                        times[k] = i / kRate;
                        break;
                    }
                }
            }
            check (times[0] > 0.1 && times[0] < 0.4 && times[1] > 1.5 && times[1] < 4.0, "the envelope's decay spans the instrument's range",
                   juce::String (times[0] * 1000.0, 0) + " ms ... " + juce::String (times[1], 2) + " s");
        }
        {
            // repeated accents with RESONANCE full climb: the accent capacitor keeps charge between them
            ControlPath control;
            control.prepare (kRate);
            Settings s;
            s.resonance = 1.0;
            s.accent = 1.0;
            control.setSettings (s);
            control.setAccent (true);
            double peaks[4] = {};
            const int step = (int) (kRate * 60.0 / 140.0 / 4.0);
            for (int note = 0; note < 4; ++note)
            {
                control.setGate (true);
                for (int i = 0; i < step; ++i)
                {
                    if (i == step * 7 / 12)
                        control.setGate (false);
                    control.step();
                    peaks[note] = std::max (peaks[note], control.c13Volts());
                }
            }
            check (peaks[1] > peaks[0] * 1.05 && peaks[2] > peaks[1] && peaks[3] > peaks[2], "accents in a row climb",
                   juce::String (peaks[0] * 1000.0, 1) + ", " + juce::String (peaks[1] * 1000.0, 1) + ", "
                       + juce::String (peaks[2] * 1000.0, 1) + ", " + juce::String (peaks[3] * 1000.0, 1) + " mV on C13");
        }
        {
            // slide: 100 k and 0.22 uF, so 22 ms to 63 % of the way
            ControlPath control;
            control.prepare (kRate);
            control.setSettings (Settings());
            control.setPitchVolts (2.0);
            control.setSlide (true);
            control.setPitchVolts (3.0);
            for (int i = 0; i < (int) (0.022 * kRate); ++i)
                control.step();
            check (std::abs (control.pitchVolts() - 2.632) < 0.01, "the slide's time is the circuit's", juce::String (control.pitchVolts(), 3) + " V after 22 ms");
        }
        {
            // silence: after a note the VCA shuts and nothing is computed
            Engine engine;
            engine.prepare (kRate);
            engine.setSettings (Settings());
            render (engine, 0.3, { line (0, LineEvent::kPitch, 2.0), line (0, LineEvent::kGate, 1.0) });
            render (engine, 2.0, { line (0, LineEvent::kGate, 0.0) });
            const bool shut = engine.voice().silent();
            render (engine, 8.0);
            const auto tail = render (engine, 1.0);
            bool zero = true;
            for (float v : tail)
                zero = zero && v == 0.0f;
            check (shut && engine.silent() && zero, "silence after the note", shut ? (engine.silent() ? "" : "not settled") : "VCA still open");
        }
        {
            // the step sequencer: a slide holds the gate into the next step and turns SLIDE on there
            Player player;
            player.prepare (kRate);
            Pattern pattern;
            Step a, b;
            a.gate = b.gate = Step::kNote;
            a.slide = true;
            b.note = 7;
            pattern.setStep (0, a);
            pattern.setStep (1, b);
            pattern.setLength (4);
            Player::Clock clock;
            clock.internal = true;
            clock.internalBpm = 120.0;
            std::vector<LineEvent> events;
            juce::MidiBuffer none;
            player.process (none, (int) (kRate * 0.25), clock, true, 100, pattern, events);     // two steps of 125 ms
            int gateOffs = 0, slideOns = 0, strikes = 0;
            for (const auto& e : events)
            {
                if (e.kind == LineEvent::kGate && e.value < 0.5 && e.offset > 0) ++gateOffs;
                if (e.kind == LineEvent::kGate && e.value > 0.5) ++strikes;
                if (e.kind == LineEvent::kSlide && e.value > 0.5) ++slideOns;
            }
            check (strikes == 2 && gateOffs == 1 && slideOns == 1, "a slid step runs into the next",
                   juce::String (strikes) + " gates on, " + juce::String (gateOffs) + " off, " + juce::String (slideOns) + " slides");
        }
    }

    // ---- the plugin and its window ----

    void pluginChecks (const juce::File& folder)
    {
        AcidumProcessor processor;
        check (processor.memory().presetCount() >= 256, "the factory presets are there", juce::String (processor.memory().presetCount()));
        check (processor.memory().patterns().size() >= 16, "the factory patterns are there", juce::String ((int) processor.memory().patterns().size()));

        processor.setPlayConfigDetails (0, 2, kRate, 512);
        processor.prepareToPlay (kRate, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 110), 0);
        double energy = 0.0;
        for (int block = 0; block < 40; ++block)
        {
            processor.processBlock (buffer, midi);
            energy += buffer.getRMSLevel (0, 0, 512);
        }
        check (energy > 0.05, "the plugin plays a key", juce::String (energy, 3));
        check (processor.accentLight.load(), "a hard key is an accent");

        // the project comes back as it was saved
        processor.loadPreset (40);
        const auto name = processor.presetName;
        const auto sound = processor.sound();
        juce::MemoryBlock saved;
        processor.getStateInformation (saved);
        processor.loadPreset (3);
        processor.setStateInformation (saved.getData(), (int) saved.getSize());
        bool same = processor.presetName == name;
        const auto back = processor.sound();
        for (size_t i = 0; i < sound.size(); ++i)
            same = same && std::abs (sound[i] - back[i]) < 1e-4f;
        check (same, "a saved project comes back", name);

        std::unique_ptr<juce::AudioProcessorEditor> window (processor.createEditor());
        auto* editor = dynamic_cast<ui::AcidumEditor*> (window.get());
        check (editor != nullptr, "the window opens");
        if (editor == nullptr)
            return;

        auto snapshot = [&] (const juce::String& fileName)
        {
            const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
            if (folder != juce::File())
            {
                folder.createDirectory();
                const auto file = folder.getChildFile (fileName);
                file.deleteFile();
                juce::FileOutputStream stream (file);
                if (stream.openedOk())
                    juce::PNGImageFormat().writeImageToStream (image, stream);
            }
            return image;
        };
        // three sizes: nothing may fall outside the window or overlap
        for (float scale : { 0.6f, 1.0f, 1.5f })
        {
            editor->setSize (juce::roundToInt (ui::kWidth * scale), juce::roundToInt ((ui::kHeight + ui::kTabStrip) * scale));
            const auto image = snapshot ("synth_" + juce::String (juce::roundToInt (scale * 100.0f)) + ".png");
            check (image.getWidth() == juce::roundToInt (ui::kWidth * scale), "the window draws at " + juce::String (scale, 1));
        }
        editor->setSize (ui::kWidth, ui::kHeight + ui::kTabStrip);
        editor->showTab (1);
        editor->arpPage().generate();
        check (! processor.arp().getNotes().empty(), "the ARP tab writes a melody", juce::String ((int) processor.arp().getNotes().size()) + " notes");
        snapshot ("arp_100.png");
        editor->showTab (2);
        editor->presetPage().clickPreset (1, 5);
        check (editor->presetPage().groupCount() >= 8 && processor.presetIndex == 37, "the PRESETS tab loads a preset", processor.presetName);
        snapshot ("presets_100.png");
        editor->showTab (0);
        check (editor->memoryMenu().getNumItems() > 5, "the memory's menu opens");

        // the keys write the pattern as on the instrument: a step is chosen, a key gives it its note and moves on
        editor->press ("step3");
        editor->press ("key7");
        editor->press ("acc");
        const Step third = processor.pattern().step (2), fourth = processor.pattern().step (3);
        check (third.note == 7 && third.gate == Step::kNote && processor.chosenStep.load() == 3 && fourth.accent,
               "the keys write the pattern", "step 3 is " + juce::String (ui::noteName (third.note)));
        check ((int) ui::parts().size() > 90, "the panel is a list of parts", juce::String ((int) ui::parts().size()));

        // a skin: the built-in look written out, read back and put on
        const auto skins = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("AcidumTestSkin");
        skins.deleteRecursively();
        const bool written = ui::exportSkin (skins);
        const auto loaded = ui::Skin::load (skins);
        check (written && loaded != nullptr && loaded->panel.isValid() && loaded->knob.valid() && loaded->lever3.valid()
                   && loaded->whiteUp.isValid() && loaded->stepRun.isValid() && loaded->looks.size() == ui::parts().size()
                   && skins.getChildFile ("guide.png").existsAsFile() && skins.getChildFile ("README.txt").existsAsFile(),
               "a skin is written and read back, every part in it");
        // a skin moves a part: the window follows
        if (loaded != nullptr)
        {
            ui::Art art;
            const auto* cutoff = ui::partFor ("cutoff");
            loaded->looks["cutoff"].place = cutoff->place.translated (40.0f, 10.0f);
            art.setSkin (loaded.get());
            check (art.place (*cutoff).getX() == cutoff->place.getX() + 40.0f, "a skin places a part");
        }
        if (folder != juce::File() && written)
            skins.copyDirectoryTo (folder.getChildFile ("skin_template"));
        skins.deleteRecursively();
    }

    // ---- what a block costs ----

    void profile()
    {
        // a line of sixteenths at 140, every third note accented, every fourth slid into the next, in blocks of 128
        struct Case { const char* name; Settings settings; };
        Case cases[4];
        cases[0].name = "plain settings          ";
        cases[1].name = "full resonance and sweep";
        cases[1].settings.resonance = 1.0; cases[1].settings.cutoff = 0.8; cases[1].settings.envMod = 1.0; cases[1].settings.accent = 1.0;
        cases[2].name = "HI RESO, overdrive, FM  ";
        cases[2].settings = cases[1].settings;
        cases[2].settings.hiResonance = true; cases[2].settings.overdrive = 0.8; cases[2].settings.filterFm = 0.7; cases[2].settings.square = true;
        cases[3].name = "wide range, muffler     ";
        cases[3].settings = cases[1].settings;
        cases[3].settings.wide = true; cases[3].settings.muffler = 2; cases[3].settings.cutoff = 1.0;

        constexpr int kBlock = 128;
        std::vector<float> block (kBlock);
        const double blockSeconds = kBlock / kRate;
        for (auto& c : cases)
        {
            Engine engine;
            engine.prepare (kRate);
            engine.setSettings (c.settings);
            const int stepLength = (int) (kRate * 60.0 / 140.0 / 4.0), gateLength = stepLength * 7 / 12;
            double total = 0.0, worst = 0.0;
            long position = 0;
            const int blocks = (int) (8.0 * kRate / kBlock);
            bool finite = true;
            for (int b = 0; b < blocks; ++b)
            {
                std::vector<LineEvent> events;
                for (int i = 0; i < kBlock; ++i)
                {
                    const long at = position + i;
                    const int step = (int) (at / stepLength), inStep = (int) (at % stepLength);
                    const bool slid = step % 4 == 1, slidInto = (step - 1) % 4 == 1;
                    if (inStep == 0)
                    {
                        events.push_back (line (i, LineEvent::kSlide, slidInto ? 1.0 : 0.0));
                        events.push_back (line (i, LineEvent::kAccent, step % 3 == 0 ? 1.0 : 0.0));
                        events.push_back (line (i, LineEvent::kPitch, 2.0 + ((step * 5) % 13) / 12.0));
                        events.push_back (line (i, LineEvent::kGate, 1.0));
                    }
                    else if (inStep == gateLength && ! slid)
                        events.push_back (line (i, LineEvent::kGate, 0.0));
                }
                engine.setSettings (c.settings);
                const auto start = std::chrono::steady_clock::now();
                engine.render (block.data(), kBlock, events.data(), (int) events.size());
                const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
                total += seconds;
                worst = std::max (worst, seconds);
                for (float v : block)
                    finite = finite && std::isfinite (v);
                position += kBlock;
            }
            const auto& filter = engine.voice().filter();
            std::printf ("%s: %5.2f %% of one core, the worst block %5.1f %%, %.2f solver passes a step, %ld steps unsolved%s\n", c.name,
                         100.0 * total / (blocks * blockSeconds), 100.0 * worst / blockSeconds,
                         filter.passes / (double) std::max (1L, filter.steps), filter.unsolved, finite ? "" : ", NOT A NUMBER in the output");
        }

        Engine engine;
        engine.prepare (kRate);
        engine.setSettings (Settings());
        std::vector<float> big (512);
        auto time = [&] (int blocks)
        {
            const auto start = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b)
                engine.render (big.data(), 512, nullptr, 0);
            return 100.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count() / (blocks * 512 / kRate);
        };
        const LineEvent note[3] = { line (0, LineEvent::kPitch, 2.0), line (0, LineEvent::kGate, 1.0), line (400, LineEvent::kGate, 0.0) };
        engine.render (big.data(), 512, note, 3);
        engine.render (big.data(), 512, nullptr, 0);
        engine.render (big.data(), 512, nullptr, 0);
        std::printf ("after a note, the VCA shut: %.2f %%\n", time (600));
        time (400);
        std::printf ("silent:                     %.4f %%\n", time (3000));

        // The whole plugin, as a host runs it: a line played from keys (accents by velocity, slides by overlap) while
        // every preset of the memory is switched in turn, one every 64 blocks of 128
        {
            AcidumProcessor processor;
            processor.setPlayConfigDetails (0, 2, kRate, kBlock);
            processor.prepareToPlay (kRate, kBlock);
            juce::AudioBuffer<float> buffer (2, kBlock);
            const int count = processor.memory().presetCount();
            const int stepLength = (int) (kRate * 60.0 / 140.0 / 4.0), gateLength = stepLength * 7 / 12, perPreset = 64;
            double total = 0.0, worst = 0.0, heaviest = 0.0;
            int worstPreset = 0, heaviestPreset = 0, lastNote = -1;
            long position = 0;
            bool finite = true;
            for (int preset = 0; preset < count; ++preset)
            {
                processor.loadPreset (preset);
                double own = 0.0;
                for (int b = 0; b < perPreset; ++b)
                {
                    juce::MidiBuffer midi;
                    for (int i = 0; i < kBlock; ++i)
                    {
                        const long at = position + i;
                        const int step = (int) (at / stepLength), inStep = (int) (at % stepLength);
                        const bool slid = step % 4 == 1;
                        const int note = 36 + (step * 5) % 13;
                        if (inStep == 0)
                        {
                            midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (step % 3 == 0 ? 120 : 80)), i);
                            if (lastNote >= 0 && lastNote != note)
                                midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), i);     // the slid note lets go
                            lastNote = note;
                        }
                        else if (inStep == gateLength && ! slid && lastNote >= 0)
                        {
                            midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), i);
                            lastNote = -1;
                        }
                    }
                    const auto start = std::chrono::steady_clock::now();
                    processor.processBlock (buffer, midi);
                    const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
                    total += seconds;
                    own += seconds;
                    if (seconds > worst)
                    {
                        worst = seconds;
                        worstPreset = preset;
                    }
                    for (int i = 0; i < kBlock; ++i)
                        finite = finite && std::isfinite (buffer.getSample (0, i));
                    position += kBlock;
                }
                if (own > heaviest)
                {
                    heaviest = own;
                    heaviestPreset = preset;
                }
            }
            auto nameOf = [&] (int index) { const auto* p = processor.memory().presetAt (index); return p != nullptr ? p->name : juce::String(); };
            std::printf ("the plugin, all %d presets switched while playing: %.2f %% of one core; the worst block %.1f %% (%s); "
                         "the heaviest preset %.2f %% (%s)%s\n", count, 100.0 * total / (count * perPreset * blockSeconds),
                         100.0 * worst / blockSeconds, nameOf (worstPreset).toRawUTF8(),
                         100.0 * heaviest / (perPreset * blockSeconds), nameOf (heaviestPreset).toRawUTF8(),
                         finite ? "" : "; NOT A NUMBER in the output");
        }
    }

    // ---- how finely the model has to be stepped ----

    // A line of sixteenths at 140 with accents and slides, with the fast part stepped `oversampling` times a sample
    std::vector<float> playLine (const Settings& settings, int oversampling, double seconds)
    {
        Engine engine;
        engine.prepare (kRate, oversampling);
        engine.setSettings (settings);
        const int stepLength = (int) (kRate * 60.0 / 140.0 / 4.0), gateLength = stepLength * 7 / 12;
        std::vector<LineEvent> events;
        const int total = (int) (seconds * kRate);
        for (int step = 0; step * stepLength < total; ++step)
        {
            const int at = step * stepLength;
            events.push_back (line (at, LineEvent::kSlide, (step - 1) % 4 == 1 ? 1.0 : 0.0));
            events.push_back (line (at, LineEvent::kAccent, step % 3 == 0 ? 1.0 : 0.0));
            events.push_back (line (at, LineEvent::kPitch, 2.0 + ((step * 5) % 13) / 12.0));
            events.push_back (line (at, LineEvent::kGate, 1.0));
            if (step % 4 != 1)
                events.push_back (line (at + gateLength, LineEvent::kGate, 0.0));
        }
        std::vector<float> out ((size_t) total);
        engine.render (out.data(), total, events.data(), (int) events.size());
        return out;
    }

    // The same line stepped 8, 4, 2 times and once a sample: how far each is from the finest, against the line's level
    void quality()
    {
        Settings plain, hard;
        hard.resonance = 1.0;
        hard.cutoff = 0.8;
        hard.envMod = 1.0;
        hard.accent = 1.0;
        Settings square = hard;
        square.square = true;
        square.overdrive = 0.6;
        const Settings* cases[3] = { &plain, &hard, &square };
        const char* const names[3] = { "plain settings", "full resonance and sweep", "square, overdrive, full resonance" };
        for (int c = 0; c < 3; ++c)
        {
            const auto reference = playLine (*cases[c], 8, 4.0);
            std::printf ("%s: against 8 steps a sample:", names[c]);
            for (int os : { 4, 2, 1 })
            {
                const auto trial = playLine (*cases[c], os, 4.0);
                // each rate has its own delay through its down-sampling filter: the best of a few shifts is taken
                double best = 1e9;
                for (int shift = -10; shift <= 10; ++shift)
                {
                    double difference = 0.0, level = 0.0;
                    for (size_t i = 4800; i + 4800 < reference.size(); ++i)
                    {
                        const double d = (double) trial[(size_t) ((long) i + shift)] - reference[i];
                        difference += d * d;
                        level += (double) reference[i] * reference[i];
                    }
                    best = std::min (best, 10.0 * std::log10 (difference / level + 1e-20));
                }
                std::printf ("  %d steps %+.1f dB;", os, best);
            }
            std::printf ("\n");
        }
    }

    // ---- raw measurements of the model: what the knobs do, in hertz and decibels ----

    void probe()
    {
        auto peakOf = [] (const DiodeLadder& filter, double current, double& hz, double& db)
        {
            double best = 0.0;
            for (double f = 30.0; f < 20000.0; f *= 1.01)
            {
                const double gain = filter.response (f, current);
                if (gain > best)
                {
                    best = gain;
                    hz = f;
                }
            }
            db = 20.0 * std::log10 (best / filter.response (hz * 0.3, current));
        };

        std::printf ("RESONANCE at CUT OFF half: the peak against the level a decade below it\n");
        for (double res : { 0.0, 0.5, 0.8, 0.9, 1.0 })
        {
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.resonance = res;
            s.envMod = 0.0;
            engine.setSettings (s);
            double hz = 0, db = 0;
            for (int i = 0; i < 4800; ++i)              // the control path finds its rest with these knobs
                engine.voice().lines().step();
            peakOf (engine.voice().filter(), engine.voice().lines().ladderCurrent(), hz, db);
            std::printf ("  %.1f: peak %7.1f Hz, %+5.1f dB\n", res * 10.0, hz, db);
        }

        std::printf ("CUT OFF (RESONANCE full, ENV MOD least): the filter's peak at rest\n");
        for (double cut : { 0.0, 0.25, 0.5, 0.75, 1.0 })
        {
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.cutoff = cut;
            s.resonance = 1.0;
            s.envMod = 0.0;
            engine.setSettings (s);
            double hz = 0, db = 0;
            for (int i = 0; i < 4800; ++i)              // the control path finds its rest with these knobs
                engine.voice().lines().step();
            peakOf (engine.voice().filter(), engine.voice().lines().ladderCurrent(), hz, db);
            std::printf ("  %.1f: %7.1f Hz (%.2f uA), the loop's gain %.3f\n", cut * 10.0, hz, engine.voice().lines().ladderCurrent() * 1e6,
                         engine.voice().filter().loopGain (engine.voice().lines().ladderCurrent()));
        }

        std::printf ("the envelope's sweep: the ladder current at rest and at the top of a note (uA; about 67 Hz to a uA)\n");
        for (int accent = 0; accent < 2; ++accent)
            for (double env : { 0.0, 0.5, 1.0 })
                for (double res : { 0.0, 1.0 })
                {
                    ControlPath control;
                    control.prepare (kRate);
                    Settings s;
                    s.envMod = env;
                    s.resonance = res;
                    s.accent = 1.0;
                    control.setSettings (s);
                    for (int i = 0; i < 4800; ++i)
                        control.step();
                    const double rest = control.ladderCurrent();
                    control.setAccent (accent == 1);
                    control.setGate (true);
                    double top = 0.0, vca = 0.0;
                    int topAt = 0;
                    for (int i = 0; i < 9600; ++i)
                    {
                        control.step();
                        if (control.ladderCurrent() > top)
                        {
                            top = control.ladderCurrent();
                            topAt = i;
                        }
                        vca = std::max (vca, control.vcaCurrent());
                    }
                    std::printf ("  %s ENV MOD %4.1f RESONANCE %4.1f: rest %6.2f, top %7.2f after %5.1f ms (x%.1f), VCA %5.1f uA\n",
                                 accent == 1 ? "accent" : "plain ", env * 10.0, res * 10.0, rest * 1e6, top * 1e6, topAt / 48.0, top / rest, vca * 1e6);
                }

        std::printf ("the oscillator, in volts at the filter's input\n");
        for (double hz : { 32.7, 65.41, 130.81, 261.63, 523.25 })
        {
            const double h = 1.0 / (kRate * 4.0);
            double sawLow = 1e9, sawHigh = -1e9, low = 1e9, high = -1e9;
            int up = 0, total = 0;
            for (int square = 0; square < 2; ++square)
            {
                Oscillator osc;
                osc.reset();
                const int settle = (int) (0.4 / h), count = (int) (0.1 / h);
                for (int i = 0; i < settle + count; ++i)
                {
                    const double v = osc.step (hz, h, square == 1);
                    if (i < settle)
                        continue;
                    if (square == 0)
                    {
                        sawLow = std::min (sawLow, v);
                        sawHigh = std::max (sawHigh, v);
                    }
                    else
                    {
                        low = std::min (low, v);
                        high = std::max (high, v);
                        up += v > 6.4 ? 1 : 0;
                        ++total;
                    }
                }
            }
            std::printf ("  %6.1f Hz: sawtooth %.2f ... %.2f V; square %.2f ... %.2f V, high for %.0f %% of the period\n",
                         hz, sawLow, sawHigh, low, high, 100.0 * up / std::max (1, total));
        }

        std::printf ("the harmonics at 65.4 Hz, dB against the first: the oscillator alone, then through the filter (CUT OFF 10, RESONANCE 0)\n");
        for (int square = 0; square < 2; ++square)
        {
            auto harmonics = [] (const std::vector<double>& x, double rate, double hz, double* db)
            {
                double first = 1.0;
                for (int n = 1; n <= 8; ++n)
                {
                    double re = 0.0, im = 0.0;
                    for (size_t i = 0; i < x.size(); ++i)
                    {
                        const double a = 2.0 * 3.14159265358979 * hz * n * (double) i / rate;
                        re += x[i] * std::cos (a);
                        im += x[i] * std::sin (a);
                    }
                    const double mag = std::sqrt (re * re + im * im);
                    if (n == 1)
                        first = mag;
                    db[n - 1] = 20.0 * std::log10 (mag / first + 1e-12);
                }
            };
            const double hz = 65.41, rate = kRate * 4.0;
            Oscillator osc;
            osc.reset();
            std::vector<double> x;
            for (int i = 0; i < (int) (0.5 * rate); ++i)
            {
                const double v = osc.step (hz, 1.0 / rate, square == 1);
                if (i >= (int) (0.3 * rate))
                    x.push_back (v);
            }
            x.resize ((size_t) (std::floor (x.size() * hz / rate) * rate / hz));       // whole periods
            double db[8];
            harmonics (x, rate, hz, db);
            std::printf ("  %s alone:  ", square ? "square" : "saw   ");
            for (double v : db)
                std::printf ("%6.1f", v);

            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.cutoff = 1.0;
            s.resonance = 0.0;
            s.square = square == 1;
            engine.setSettings (s);
            const auto out = render (engine, 1.2, { line (0, LineEvent::kPitch, 2.0), line (0, LineEvent::kGate, 1.0) });
            std::vector<double> y (out.begin() + (int) (0.9 * kRate), out.end());
            y.resize ((size_t) (std::floor (y.size() * hz / kRate) * kRate / hz));
            harmonics (y, kRate, hz, db);
            std::printf ("\n  %s filter: ", square ? "square" : "saw   ");
            for (double v : db)
                std::printf ("%6.1f", v);
            std::printf ("   rms %.4f\n", rms (out, (size_t) (0.9 * kRate)));
        }

        std::printf ("short notes in a row (55 ms of gate every 96 ms): each note's rms and peak\n");
        for (int square = 0; square < 2; ++square)
        {
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.cutoff = 1.0;
            s.resonance = 0.68;
            s.envMod = 0.72;
            s.square = square == 1;
            engine.setSettings (s);
            const int stepLength = (int) (0.0958 * kRate), gateLength = (int) (0.0559 * kRate);
            std::printf ("  %s:", square ? "square" : "saw   ");
            for (int note = 0; note < 10; ++note)
            {
                std::vector<float> out ((size_t) stepLength);
                const LineEvent events[3] = { line (0, LineEvent::kPitch, 2.25), line (0, LineEvent::kGate, 1.0), line (gateLength, LineEvent::kGate, 0.0) };
                engine.render (out.data(), stepLength, events, 3);
                float peak = 0.0f;
                for (float v : out)
                    peak = std::max (peak, std::abs (v));
                std::printf (" %.3f/%.2f", rms (out), peak);
            }
            std::printf ("\n");
        }

        std::printf ("the volume envelope: the VCA's current after the gate (uA), plain note held\n ");
        {
            ControlPath control;
            control.prepare (kRate);
            control.setSettings (Settings());
            control.setGate (true);
            int at = 0;
            for (double ms : { 1.0, 3.0, 5.0, 6.0, 8.0, 20.0, 60.0, 120.0, 250.0, 500.0, 1000.0, 2000.0, 3000.0, 3600.0 })
            {
                for (; at < (int) (ms * 48.0); ++at)
                    control.step();
                std::printf (" %.0f ms %.1f;", ms, control.vcaCurrent() * 1e6);
            }
            control.setGate (false);
            std::printf ("\n  after the gate falls:");
            at = 0;
            for (double ms : { 2.0, 5.0, 8.0, 12.0, 16.0, 24.0 })
            {
                for (; at < (int) (ms * 48.0); ++at)
                    control.step();
                std::printf (" %.0f ms %.1f;", ms, control.vcaCurrent() * 1e6);
            }
            std::printf ("\n");
        }

        std::printf ("the output's level: a low C, CUT OFF 5, RESONANCE 8, ENV MOD 7, VOLUME 7.5\n");
        for (int square = 0; square < 2; ++square)
        {
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.resonance = 0.8;
            s.envMod = 0.7;
            s.square = square == 1;
            engine.setSettings (s);
            const auto out = render (engine, 0.3, { line (0, LineEvent::kPitch, 2.0), line (0, LineEvent::kGate, 1.0) });
            float peak = 0.0f;
            for (float v : out)
                peak = std::max (peak, std::abs (v));
            std::printf ("  %s: peak %.3f (%.1f dBFS), rms %.4f\n", square ? "square" : "saw   ", peak, 20.0 * std::log10 (peak + 1e-9), rms (out));
        }
    }

    // ---- equal loudness for a bank ----

    double loudnessOf (const SoundValues& values)
    {
        AcidumProcessor processor;
        processor.setSound (values);
        processor.setPlayConfigDetails (0, 2, kRate, 512);
        processor.prepareToPlay (kRate, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        double sum = 0.0;
        int count = 0;
        // a bar of sixteenths at 140: roots, an octave, an accent, a slide
        const int stepBlocks = 10;
        const int notes[8] = { 36, 36, 48, 36, 39, 36, 43, 36 };
        for (int step = 0; step < 16; ++step)
            for (int block = 0; block < stepBlocks; ++block)
            {
                juce::MidiBuffer midi;
                if (block == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, notes[step % 8], (juce::uint8) (step % 4 == 2 ? 120 : 80)), 0);
                if (block == 6)
                    midi.addEvent (juce::MidiMessage::noteOff (1, notes[step % 8]), 0);
                processor.processBlock (buffer, midi);
                const float level = buffer.getRMSLevel (0, 0, 512);
                sum += (double) level * level;
                ++count;
            }
        return std::sqrt (sum / count);
    }

    int levels (const juce::File& file)
    {
        const auto xml = juce::parseXML (file);
        if (xml == nullptr)
        {
            std::printf ("cannot read %s\n", file.getFullPathName().toRawUTF8());
            return 1;
        }
        const double halfTaper = 0.2;
        auto taper = [=] (double x) { return x <= 0.5 ? 2.0 * halfTaper * x : halfTaper + 2.0 * (1.0 - halfTaper) * (x - 0.5); };
        auto untaper = [=] (double g) { return g <= halfTaper ? g / (2.0 * halfTaper) : 0.5 + (g - halfTaper) / (2.0 * (1.0 - halfTaper)); };

        std::vector<juce::XmlElement*> elements;
        std::vector<Preset> presets;
        std::vector<double> loud;
        for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
        {
            elements.push_back (e);
            presets.push_back (presetFromXml (*e));
            loud.push_back (loudnessOf (presets.back().values));
        }
        auto sorted = loud;
        std::sort (sorted.begin(), sorted.end());
        const double target = sorted[sorted.size() / 2];
        for (size_t i = 0; i < presets.size(); ++i)
        {
            auto& preset = presets[i];
            const double gain = taper (preset.values[kVolume]) * (loud[i] > 1e-6 ? target / loud[i] : 1.0);
            // never past 8: above it an accented note meets the mixer's end stop, as on the instrument
            preset.values[kVolume] = (float) juce::jlimit (0.2, 0.8, untaper (juce::jlimit (0.02, 1.0, gain)));
            auto fresh = presetToXml (preset);
            xml->replaceChildElement (elements[i], fresh.release());
        }
        const bool ok = xml->writeTo (file);
        std::printf ("%d presets, the middle loudness %.4f, %s\n", (int) presets.size(), target, ok ? "written" : "NOT written");
        return ok ? 0 : 1;
    }

    // ---- patterns to listen to ----

    void renderPatterns (const juce::File& folder)
    {
        folder.createDirectory();
        AcidumProcessor processor;
        const int count = (int) processor.memory().patterns().size();
        for (int p = 0; p < count; ++p)
        {
            AcidumProcessor player;
            player.loadPattern (p);
            player.loadPreset (p * 16);
            setParam (player.state(), kRun, 1.0f);
            setParam (player.state(), kSync, 1.0f);
            setParam (player.state(), kTempo, 140.0f);
            player.setPlayConfigDetails (0, 2, kRate, 512);
            player.prepareToPlay (kRate, 512);
            const int blocks = (int) (kRate * 60.0 / 140.0 * 8.0 / 512.0);
            juce::AudioBuffer<float> all (1, blocks * 512), buffer (2, 512);
            juce::MidiBuffer midi;
            for (int b = 0; b < blocks; ++b)
            {
                player.processBlock (buffer, midi);
                all.copyFrom (0, b * 512, buffer, 0, 0, 512);
            }
            const auto file = folder.getChildFile (juce::String (p + 1).paddedLeft ('0', 2) + "_" + player.patternName + ".wav");
            file.deleteFile();
            juce::WavAudioFormat format;
            std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (new juce::FileOutputStream (file), kRate, 1, 24, {}, 0));
            if (writer != nullptr)
                writer->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
        }
        std::printf ("%d files in %s\n", count, folder.getFullPathName().toRawUTF8());
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::StringArray args (argv + 1, argc - 1);

    if (args.size() >= 1 && args[0] == "--window")
        return windowLoad (args.size() >= 2 && args[1] != "awake" ? args[1].getDoubleValue() : 15.0, args.contains ("awake"));
    if (args.contains ("--quality"))
    {
        quality();
        return 0;
    }
    if (args.contains ("--probe"))
    {
        probe();
        return 0;
    }
    if (args.contains ("--profile"))
    {
        profile();
        return 0;
    }
    if (args.size() >= 2 && args[0] == "--levels")
        return levels (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args.size() >= 2 && args[0] == "--skin-template")
    {
        const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
        const bool ok = ui::exportSkin (folder);
        std::printf ("%s %s\n", ok ? "written" : "NOT written", folder.getFullPathName().toRawUTF8());
        return ok ? 0 : 1;
    }
    if (args.size() >= 2 && args[0] == "--compare")
        return compareWithRecording (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args.size() >= 2 && args[0] == "--render")
    {
        renderPatterns (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        return 0;
    }

    soundChecks();
    pluginChecks (args.size() >= 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (args[0]) : juce::File());
    std::printf (failures == 0 ? "\nall checks passed\n" : "\n%d checks FAILED\n", failures);
    return failures;
}
