// LyserginumTest: checks of the sound and the window without a DAW.
//   LyserginumTest [folder]            all checks; with a folder, window snapshots are written there
//   LyserginumTest --plugin <folder>   only the plugin and its window: the memory, the tabs, the sequencer's keys,
//                                  the skins (the template, every skin of Documents\Lyserginum\Skins)
//   LyserginumTest --profile           what a block costs: playing, the VCA shut, silent
//   LyserginumTest --levels <bank>     plays every preset of a bank file and rewrites its VOLUME so all are equally loud
//   LyserginumTest --describe <bank>   for every preset of a bank file: where its filter rests, how far a plain and an
//                                  accented note carry it, how loud it is
//   LyserginumTest --render <folder>   writes the factory patterns as WAV files, to listen to
//   LyserginumTest --compare <wav> [png]   sets the model beside a recording of the real instrument (compare.cpp); with
//                                  a png named, both are also drawn there as pictures, the recording above; with
//                                  the knobs named after it (SAW or SQUARE, then CUT OFF, RESONANCE, ENV MOD,
//                                  DECAY, ACCENT as 0 ... 10) the model plays at those instead of looking for them
//   LyserginumTest --picture <wav> <png>   a recording alone as a picture (compare.cpp)
//   LyserginumTest --held <wav> [more] the filter's resonant peak read from recordings of one held note of the real
//                                  instrument, beside what the model reaches at the same place (held_note.cpp)
//   LyserginumTest --skin-template <folder>   writes the built-in look as a skin folder, as Export Skin does
//   LyserginumTest --window [seconds]  the load with the window open and the sound in real time: ten presets, each
//                                  played for that long (15 s), then the step sequencer (window_load.cpp).
//                                  With "awake" after it the sound's thread does not sleep between blocks: what
//                                  the same work costs when the processor is not let to slow down
#include "engine/calibration.h"
#include "plugin/plugin_processor.h"
#include "ui/plugin_editor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <chrono>
#include <cstdio>

using namespace lyserginum;

int compareWithRecording (const juce::File& file, const juce::File& sheet, const juce::StringArray& given);     // compare.cpp
int pictureOfRecording (const juce::File& file, const juce::File& png, double fromSeconds, double lengthSeconds); // compare.cpp
int heldNotes (const juce::StringArray& files);                                                                 // held_note.cpp
int windowLoad (double seconds, bool awake);            // window_load.cpp
int presetArps (const juce::File& file);                // preset_arps.cpp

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

    // Vital's diode filter alone at this ladder current (the cutoff the control circuits would give it) and RESONANCE:
    // a short kick at its input (up, then as far down) and then nothing, at 96 kHz as in the voice. What is left of
    // its ringing after a second, against the ringing just after the kick (nearly nothing for a filter that only
    // rings, one or more for one that sings by itself), and how fast it rings (upward crossings in the first 50 ms)
    double ringLeft (double ladderCurrent, double resonance, double* ringHertz = nullptr)
    {
        constexpr double kFilterRate = 96000.0;
        vital::DiodeFilter filter;
        filter.prepare (kFilterRate);
        filter.setup (Voice::resonancePercent (resonance), vitalfit::kFilterDrive, vitalfit::kFilterBlend);
        const double cutoff = Voice::cutoffHertz (ladderCurrent);
        const int total = (int) kFilterRate, kick = 20;
        double early = 0.0, late = 0.0, before = 0.0;
        int crossings = 0;
        for (int i = 0; i < total; ++i)
        {
            const double v = filter.tick (i < kick / 2 ? 1.0 : i < kick ? -1.0 : 0.0, cutoff);
            if (i > kick && i < kick + 9600)
                early = std::max (early, std::abs (v));
            if (i > kick && i < kick + (int) (0.05 * kFilterRate) && before < 0.0 && v >= 0.0)
                ++crossings;
            if (i > total - 9600)
                late = std::max (late, std::abs (v));
            before = v;
        }
        if (ringHertz != nullptr)
            *ringHertz = crossings / 0.05;
        return late / std::max (early, 1e-12);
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
            // the filter rings at about 500 Hz with CUT OFF at half and full RESONANCE (the service notes' trimming)
            Engine engine;
            engine.prepare (kRate);
            Settings s;
            s.resonance = 1.0;
            s.envMod = 0.0;
            engine.setSettings (s);
            const double current = engine.voice().lines().ladderCurrent();
            double ring = 0.0;
            ringLeft (current, 1.0, &ring);
            check (ring > 400.0 && ring < 667.0, "the filter rings near 500 Hz at CUT OFF half",
                   juce::String (ring, 0) + " Hz at " + juce::String (current * 1e6, 2) + " uA");
        }
        {
            // the instrument's filter rings but does not sing by itself, wherever CUT OFF and the envelope take it
            double worst = 0.0, worstAt = 0.0;
            for (double ua = 2.0; ua <= 610.0; ua *= 1.35)
            {
                const double left = ringLeft (ua * 1e-6, 1.0);
                if (left > worst)
                {
                    worst = left;
                    worstAt = ua;
                }
            }
            check (worst < 0.01, "the filter does not sing by itself at full RESONANCE",
                   "the most left of a kick after a second " + juce::String (worst, 4) + " (at " + juce::String (worstAt, 0) + " uA)");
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
            // every note of a line strikes both envelopes anew, at whatever rate the slow part is stepped and
            // wherever the knobs stand: the filter opens as far on the twentieth note as on the third, the VCA
            // gets its full current, and no capacitor leaves the supply's range
            bool every = true;
            juce::String worst;
            for (double rate : { 12000.0, 24000.0, 44100.0, 48000.0, 96000.0 })
                for (double decay : { 0.0, 0.5, 1.0 })
                    for (double envMod : { 0.3, 1.0 })
                        for (int stepMs : { 80, 96, 125 })
                        {
                            ControlPath control;
                            control.prepare (rate);
                            Settings s;
                            s.resonance = 1.0;
                            s.envMod = envMod;
                            s.decay = decay;
                            control.setSettings (s);
                            for (int i = 0; i < (int) (0.1 * rate); ++i)
                                control.step();
                            const double rest = control.ladderCurrent();
                            double third = 0.0;
                            for (int note = 0; note < 24; ++note)
                            {
                                double top = 0.0, vca = 0.0, struck = 0.0;
                                control.setGate (true);
                                const int on = (int) (stepMs * 0.001 * 3.5 / 6.0 * rate), all = (int) (stepMs * 0.001 * rate);
                                for (int i = 0; i < all; ++i)
                                {
                                    if (i == on)
                                        control.setGate (false);
                                    control.step();
                                    top = std::max (top, control.ladderCurrent());
                                    vca = std::max (vca, control.vcaCurrent());
                                    struck = std::max (struck, control.megCapVolts());
                                    if (! (control.megCapVolts() > -0.5 && control.megCapVolts() < 12.5 && control.vegCapVolts() > -0.5
                                           && control.vegCapVolts() < 12.5 && control.oneShotVolts() > -0.5 && control.oneShotVolts() < 12.5))
                                        every = false;
                                }
                                if (note == 2)
                                    third = top;
                                // C62 is struck to within a diode and a little of the rail, the VCA gets its 48 uA,
                                // and the sweep stays what it was on the third note
                                const bool ok = struck > 9.5 && vca > 40e-6 && top > rest * 1.2 && (note < 3 || std::abs (top / third - 1.0) < 0.05);
                                if (! ok && worst.isEmpty())
                                    worst = "at " + juce::String (rate, 0) + " Hz, DECAY " + juce::String (decay * 10.0, 0) + ", ENV MOD "
                                                + juce::String (envMod * 10.0, 0) + ", a step of " + juce::String (stepMs) + " ms, note "
                                                + juce::String (note + 1) + ": C62 " + juce::String (struck, 2) + " V, top "
                                                + juce::String (top * 1e6, 1) + " uA (the third " + juce::String (third * 1e6, 1) + "), VCA "
                                                + juce::String (vca * 1e6, 0) + " uA";
                                every = every && ok;
                            }
                        }
            check (every, "every note of a line strikes the envelopes", worst);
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
            Memory303 memory;
            SeqLink link;
            Pitch a, b;
            a.slide = true;
            b.note = 7;
            memory.setPitch (0, 0, a);
            memory.setPitch (0, 1, b);
            memory.setTime (0, 0, Step::kNote);
            memory.setTime (0, 1, Step::kNote);
            memory.setSteps (0, 4);
            Player::Clock clock;
            clock.internal = true;
            clock.internalBpm = 120.0;
            std::vector<LineEvent> events;
            std::vector<Player::Click> clicks;
            juce::MidiBuffer none;
            player.process (none, (int) (kRate * 0.25), clock, true, 100, memory, link, kPatternPlay, 0, events, clicks);   // two steps of 125 ms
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
        LyserginumProcessor processor;
        check (processor.memory().size() >= 256, "the factory presets are there", juce::String (processor.memory().size()));
        check (processor.patterns().size() >= 16, "the factory patterns are there", juce::String ((int) processor.patterns().size()));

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
        const auto name = processor.soundName;
        const auto sound = processor.sound();
        juce::MemoryBlock saved;
        processor.getStateInformation (saved);
        processor.loadPreset (3);
        processor.setStateInformation (saved.getData(), (int) saved.getSize());
        bool same = processor.soundName == name;
        const auto back = processor.sound();
        for (size_t i = 0; i < sound.size(); ++i)
            same = same && std::abs (sound[i] - back[i]) < 1e-4f;
        check (same, "a saved project comes back", name);

        std::unique_ptr<juce::AudioProcessorEditor> window (processor.createEditor());
        auto* editor = dynamic_cast<ui::LyserginumEditor*> (window.get());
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
        editor->presetPage().showBank (1);
        editor->presetPage().choosePlace (processor.memory().indexOf (1, 5));
        check (processor.memory().numBanks() >= 16 && processor.presetIndex == processor.memory().indexOf (1, 5),
               "the PRESETS tab loads a preset", processor.soundName);
        snapshot ("presets_100.png");
        editor->showTab (0);
        check (editor->memoryMenu().getNumItems() > 5, "the memory's menu opens");

        // the pattern is written as on the instrument: PATTERN WRITE, the pitches in PITCH MODE, then the time
        setParam (processor.state(), kSeqMode, (float) kPatternWrite);
        editor->press ("key5");                         // pattern 4 of group I, section A
        editor->press ("pitch");
        editor->press ("key7");
        editor->press ("key0");
        editor->press ("function");
        editor->press ("time");
        editor->press ("down");
        editor->press ("up");
        editor->press ("acc");
        editor->press ("down");
        Memory303::Measure keyed;
        processor.memory303().compile (3, keyed);
        check (keyed.steps[0].gate == Step::kNote && keyed.steps[0].note == 7 && keyed.steps[1].gate == Step::kTie
                   && keyed.steps[2].gate == Step::kRest && keyed.steps[3].gate == Step::kNote && keyed.steps[3].note == 0,
               "the keys write the pattern", "step 1 is " + juce::String (ui::noteName (keyed.steps[0].note)));
        setParam (processor.state(), kSeqMode, (float) kPatternPlay);
        check ((int) ui::parts().size() > 70, "the panel is a list of parts", juce::String ((int) ui::parts().size()));

        // a skin: the built-in look written out, read back and put on
        const auto skins = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("LyserginumTestSkin");
        skins.deleteRecursively();
        const bool written = ui::exportSkin (skins);
        const auto loaded = ui::Skin::load (skins);
        check (written && loaded != nullptr && loaded->panel.isValid() && loaded->knob.valid() && loaded->lever2.valid()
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

        // every skin in Documents\Lyserginum\Skins: read and drawn (the folders are only read)
        editor->setSize (ui::kWidth, ui::kHeight + ui::kTabStrip);
        for (const auto& name : ui::Skin::available())
        {
            editor->chooseSkin (name);
            const auto image = snapshot ("skin_" + juce::File::createLegalFileName (name) + ".png");
            check (image.isValid(), "the skin " + name + " is read and drawn");
        }
        editor->chooseSkin ({});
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
        cases[2].name = "square, the same        ";
        cases[2].settings = cases[1].settings;
        cases[2].settings.square = true;
        cases[3].name = "everything at the top   ";
        cases[3].settings = cases[1].settings;
        cases[3].settings.cutoff = 1.0; cases[3].settings.decay = 1.0;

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
            std::printf ("%s: %5.2f %% of one core, the worst block %5.1f %%%s\n", c.name,
                         100.0 * total / (blocks * blockSeconds), 100.0 * worst / blockSeconds, finite ? "" : ", NOT A NUMBER in the output");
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
            LyserginumProcessor processor;
            processor.setPlayConfigDetails (0, 2, kRate, kBlock);
            processor.prepareToPlay (kRate, kBlock);
            juce::AudioBuffer<float> buffer (2, kBlock);
            const int count = processor.memory().size();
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
            auto nameOf = [&] (int index)
            {
                return juce::isPositiveAndBelow (index, processor.memory().size()) ? processor.memory().get (index).name : juce::String();
            };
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

    // ---- which presets sound alike ----
    // Every preset of a bank file plays the same line (playLine); its sound is kept as a picture: third-octave bands
    // from 50 Hz against time, in dB under its own loudest point (so loudness does not count), nothing under -50.
    // The distance of two presets is the rms difference of their pictures, in dB.
    void transform (std::vector<double>& re, std::vector<double>& im)
    {
        const int n = (int) re.size();
        static std::vector<double> cosines, sines;
        if ((int) cosines.size() != n / 2)
        {
            cosines.resize ((size_t) n / 2);
            sines.resize ((size_t) n / 2);
            for (int k = 0; k < n / 2; ++k)
            {
                cosines[(size_t) k] = std::cos (-2.0 * juce::MathConstants<double>::pi * k / n);
                sines[(size_t) k] = std::sin (-2.0 * juce::MathConstants<double>::pi * k / n);
            }
        }
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
            {
                std::swap (re[(size_t) i], re[(size_t) j]);
                std::swap (im[(size_t) i], im[(size_t) j]);
            }
        }
        for (int len = 2; len <= n; len <<= 1)
            for (int i = 0; i < n; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const double c = cosines[(size_t) (k * (n / len))], s = sines[(size_t) (k * (n / len))];
                    const size_t a = (size_t) (i + k), b = (size_t) (i + k + len / 2);
                    const double xr = re[b] * c - im[b] * s, xi = re[b] * s + im[b] * c;
                    re[b] = re[a] - xr;
                    im[b] = im[a] - xi;
                    re[a] += xr;
                    im[a] += xi;
                }
    }

    std::vector<float> soundPicture (const Settings& settings)
    {
        const auto audio = playLine (settings, 2, 1.8);
        constexpr int size = 2048, hop = size / 2, bands = 24;
        std::vector<float> picture;
        std::vector<double> re ((size_t) size), im ((size_t) size);
        for (int start = 0; start + size <= (int) audio.size(); start += hop)
        {
            for (int i = 0; i < size; ++i)
            {
                re[(size_t) i] = audio[(size_t) (start + i)] * (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / size));
                im[(size_t) i] = 0.0;
            }
            transform (re, im);
            double band[bands] = {};
            for (int k = 1; k < size / 2; ++k)
            {
                const int b = (int) std::floor (3.0 * std::log2 (k * kRate / size / 50.0));
                if (b >= 0 && b < bands)
                    band[b] += re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k];
            }
            for (double energy : band)
                picture.push_back ((float) (10.0 * std::log10 (energy + 1e-12)));
        }
        const float top = *std::max_element (picture.begin(), picture.end());
        for (auto& v : picture)
            v = std::max (v - top, -50.0f);
        return picture;
    }

    double pictureDistance (const std::vector<float>& a, const std::vector<float>& b)
    {
        double sum = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
            sum += (double) (a[i] - b[i]) * (a[i] - b[i]);
        return std::sqrt (sum / (double) a.size());
    }

    // LyserginumTest --spread <bank>: for every preset, the one nearest to it and how far that is.
    // LyserginumTest --spread <bank> <keep>: starting from the first preset, the one farthest from all taken so far
    // is taken next, until `keep` are taken: a set in which no two are alike, printed with the knobs of each.
    // With bank files named after `keep`, what they hold counts as taken already and the choosing goes on from there.
    int spread (const juce::File& file, int keep, const juce::StringArray& takenFiles)
    {
        const auto xml = juce::parseXML (file);
        if (xml == nullptr)
        {
            std::printf ("cannot read %s\n", file.getFullPathName().toRawUTF8());
            return 1;
        }
        auto pictureOf = [] (const Preset& preset)
        {
            const auto& v = preset.values;
            Settings s;
            s.tune = v[kTune];
            s.cutoff = v[kCutoff];
            s.resonance = v[kResonance];
            s.envMod = v[kEnvMod];
            s.decay = v[kDecay];
            s.accent = v[kAccent];
            s.square = v[kWave] > 0.5f;
            return soundPicture (s);
        };
        std::vector<Preset> presets;
        std::vector<std::vector<float>> pictures;
        for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
        {
            presets.push_back (presetFromXml (*e));
            pictures.push_back (pictureOf (presets.back()));
        }
        const int count = (int) presets.size();
        auto show = [&] (int i, double far, const char* against)
        {
            const auto& v = presets[(size_t) i].values;
            std::printf ("%-26s %-6s cut %.2f res %.2f env %.2f dec %.2f acc %.2f   %5.1f dB from %s\n",
                         presets[(size_t) i].name.toRawUTF8(), v[kWave] > 0.5f ? "square" : "saw",
                         v[kCutoff], v[kResonance], v[kEnvMod], v[kDecay], v[kAccent], far, against);
        };
        if (keep <= 0)
        {
            for (int i = 0; i < count; ++i)
            {
                int nearest = -1;
                double least = 1e9;
                for (int j = 0; j < count; ++j)
                    if (j != i)
                    {
                        const double d = pictureDistance (pictures[(size_t) i], pictures[(size_t) j]);
                        if (d < least)
                        {
                            least = d;
                            nearest = j;
                        }
                    }
                show (i, least, nearest >= 0 ? presets[(size_t) nearest].name.toRawUTF8() : "-");
            }
            return 0;
        }
        std::vector<double> least ((size_t) count, 1e9);
        std::vector<juce::String> from ((size_t) count);
        auto nearer = [&] (const std::vector<float>& picture, const juce::String& name)
        {
            for (int i = 0; i < count; ++i)
            {
                if (least[(size_t) i] < 0.0)
                    continue;
                const double d = pictureDistance (pictures[(size_t) i], picture);
                if (d < least[(size_t) i])
                {
                    least[(size_t) i] = d;
                    from[(size_t) i] = name;
                }
            }
        };
        auto farthest = [&]
        {
            int next = 0;
            for (int i = 0; i < count; ++i)
                if (least[(size_t) i] > least[(size_t) next])
                    next = i;
            return next;
        };

        int alreadyTaken = 0;
        for (const auto& name : takenFiles)
            if (const auto other = juce::parseXML (juce::File::getCurrentWorkingDirectory().getChildFile (name)))
                for (auto* e : other->getChildWithTagNameIterator ("Preset"))
                {
                    const Preset preset = presetFromXml (*e);
                    nearer (pictureOf (preset), preset.name);
                    ++alreadyTaken;
                }

        int taken = alreadyTaken > 0 ? farthest() : 0;
        for (int n = 0; n < keep && n < count && least[(size_t) taken] >= 0.0; ++n)
        {
            show (taken, least[(size_t) taken] > 1e8 ? 0.0 : least[(size_t) taken],
                  from[(size_t) taken].isEmpty() ? "-" : from[(size_t) taken].toRawUTF8());
            least[(size_t) taken] = -1.0;
            nearer (pictures[(size_t) taken], presets[(size_t) taken].name);
            taken = farthest();
        }
        return 0;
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
        const Settings* cases[3] = { &plain, &hard, &square };
        const char* const names[3] = { "plain settings", "full resonance and sweep", "square, full resonance and sweep" };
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
        // where Vital's diode filter starts to sing by itself: its feedback figure against the cutoff (what is left of
        // a kick after a second; 1 and more is singing)
        std::printf ("Vital's diode filter alone: what is left of a kick after a second, by its feedback and cutoff\n");
        for (double feedback : { 8.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0 })
        {
            std::printf ("  feedback %4.1f:", feedback);
            for (double hz : { 150.0, 300.0, 600.0, 1200.0, 2500.0, 5000.0, 10000.0, 20000.0 })
            {
                vital::DiodeFilter filter;
                filter.prepare (96000.0);
                filter.setup (std::cbrt ((feedback - vital::DiodeFilter::kMinResonance) / (vital::DiodeFilter::kMaxResonance - vital::DiodeFilter::kMinResonance)),
                              vitalfit::kFilterDrive, vitalfit::kFilterBlend);
                double early = 0.0, late = 0.0;
                for (int i = 0; i < 96000; ++i)
                {
                    const double v = std::abs (filter.tick (i < 10 ? 1.0 : i < 20 ? -1.0 : 0.0, hz));
                    if (i > 20 && i < 9620)
                        early = std::max (early, v);
                    if (i > 86400)
                        late = std::max (late, v);
                }
                std::printf ("  %.0f Hz %.2g", hz, late / std::max (early, 1e-12));
            }
            std::printf ("\n");
        }

        std::printf ("CUT OFF (ENV MOD least): the ladder current at rest, the cutoff it gives Vital's filter, and how the\n"
                     "filter rings at RESONANCE 5, 8, 10 (ring frequency; what is left of a kick after a second)\n");
        for (double cut : { 0.0, 0.25, 0.5, 0.75, 1.0 })
        {
            ControlPath control;
            control.prepare (kRate);
            Settings s;
            s.cutoff = cut;
            s.envMod = 0.0;
            control.setSettings (s);
            for (int i = 0; i < 9600; ++i)              // the control path finds its rest with these knobs
                control.step();
            const double current = control.ladderCurrent();
            std::printf ("  %.1f: %.2f uA, cutoff %7.1f Hz;", cut * 10.0, current * 1e6, Voice::cutoffHertz (current));
            for (double res : { 0.5, 0.8, 1.0 })
            {
                double ring = 0.0;
                const double left = ringLeft (current, res, &ring);
                std::printf ("  %.0f: %.0f Hz, %.2g", res * 10.0, ring, left);
            }
            std::printf ("\n");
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

        // every note of a line must strike the envelopes anew: the ladder current at the top of each of ten notes
        // (56 ms of gate, 40 ms without), then the VCA's current, at the control path's own rate and at the sound's
        std::printf ("notes in a row, CUT OFF 3, RESONANCE 10, ENV MOD 8, DECAY 2: each note's top ladder current / VCA current (uA)\n");
        for (double rate : { 24000.0, kRate })
        {
            ControlPath control;
            control.prepare (rate);
            Settings s;
            s.cutoff = 0.3;
            s.resonance = 1.0;
            s.envMod = 0.8;
            s.decay = 0.2;
            s.accent = 0.7;
            control.setSettings (s);
            for (int i = 0; i < (int) (0.1 * rate); ++i)
                control.step();
            std::printf ("  at %5.0f Hz: rest %.2f;", rate, control.ladderCurrent() * 1e6);
            for (int note = 0; note < 10; ++note)
            {
                double top = 0.0, vca = 0.0;
                control.setGate (true);
                for (int i = 0; i < (int) (0.056 * rate); ++i)
                {
                    control.step();
                    top = std::max (top, control.ladderCurrent());
                    vca = std::max (vca, control.vcaCurrent());
                }
                control.setGate (false);
                for (int i = 0; i < (int) (0.040 * rate); ++i)
                    control.step();
                std::printf (" %.1f/%.0f", top * 1e6, vca * 1e6);
            }
            std::printf ("\n");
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

        // does the filter sing by itself? Nothing at its input but a short kick, RESONANCE full: what is left of
        // its ringing a second later, against the ringing just after the kick
        std::printf ("the filter alone, RESONANCE 10, a kick and then nothing: what is left after a second\n ");
        for (double ua : { 3.0, 7.0, 15.0, 26.0, 43.0, 100.0, 200.0, 400.0, 600.0 })
            std::printf ("  %.0f uA %.2g", ua, ringLeft (ua * 1e-6, 1.0));
        std::printf ("\n");
    }

    // ---- equal loudness for a bank ----

    double loudnessOf (const SoundValues& values)
    {
        LyserginumProcessor processor;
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
        const double halfTaper = fit::kTaperA;
        auto taper = [=] (double x) { return x <= 0.5 ? 2.0 * halfTaper * x : halfTaper + 2.0 * (1.0 - halfTaper) * (x - 0.5); };
        auto untaper = [=] (double g) { return g <= halfTaper ? g / (2.0 * halfTaper) : 0.5 + (g - halfTaper) / (2.0 * (1.0 - halfTaper)); };

        std::vector<juce::XmlElement*> elements;
        std::vector<Preset> presets;
        std::vector<double> loud;
        for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
        {
            elements.push_back (e);
            presets.push_back (presetFromXml (*e));
            loud.push_back (loudnessOf (soundOf (presets.back())));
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

    // ---- what every preset of a bank does to the filter ----
    // A line of sixteenths at 145 is played on low C: plain, plain, accented, plain. For each preset: where the
    // filter rests before the line, how high a plain note's envelope carries it, where it has come down to when
    // that note's gate ends, how high an accented note goes, and how loud the line is. The filter's place is given
    // in hertz, from the ladder current (about 69 Hz to a microampere).
    int describe (const juce::File& file)
    {
        const auto xml = juce::parseXML (file);
        if (xml == nullptr)
        {
            std::printf ("cannot read %s\n", file.getFullPathName().toRawUTF8());
            return 1;
        }
        const double hertzPerAmp = 68.8e6;
        const int block = 16, step = (int) (kRate * 60.0 / 145.0 / 4.0), gate = step * 7 / 12;
        juce::String category;
        std::printf ("%-26s %-6s %8s %10s %10s %11s %8s\n", "preset", "wave", "rests", "plain top", "note ends", "accent top", "rms");
        for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
        {
            const Preset preset = presetFromXml (*e);
            if (e->getStringAttribute ("category") != category)
            {
                category = e->getStringAttribute ("category");
                std::printf ("---- %s\n", category.toRawUTF8());
            }
            LyserginumProcessor processor;
            processor.setSound (soundOf (preset));
            processor.setPlayConfigDetails (0, 2, kRate, block);
            processor.prepareToPlay (kRate, block);
            juce::AudioBuffer<float> buffer (2, block);
            const auto& lines = processor.engineForTests().voice().lines();
            for (int i = 0; i < (int) (0.4 * kRate) / block; ++i)
            {
                juce::MidiBuffer midi;
                processor.processBlock (buffer, midi);
            }
            // at rest nothing is computed in the plugin: the resting place is read from the control path alone
            double rest = 0.0;
            {
                ParamReader reader;
                reader.attach (processor.state());
                ControlPath control;
                control.prepare (kRate);
                control.setSettings (reader.settings());
                for (int i = 0; i < (int) (0.2 * kRate); ++i)
                    control.step();
                rest = control.ladderCurrent();
            }
            double plainTop = 0.0, plainEnd = 0.0, accentTop = 0.0, sum = 0.0;
            int count = 0;
            for (int note = 0; note < 4; ++note)
                for (int at = 0; at < step; at += block)
                {
                    juce::MidiBuffer midi;
                    if (at == 0)
                        midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) (note == 2 ? 120 : 80)), 0);
                    if (at <= gate && gate < at + block)
                        midi.addEvent (juce::MidiMessage::noteOff (1, 36), 0);
                    processor.processBlock (buffer, midi);
                    const double current = lines.ladderCurrent();
                    if (note == 1)
                    {
                        plainTop = std::max (plainTop, current);
                        if (at <= gate && gate < at + block)
                            plainEnd = current;
                    }
                    if (note == 2)
                        accentTop = std::max (accentTop, current);
                    const float level = buffer.getRMSLevel (0, 0, block);
                    sum += (double) level * level;
                    ++count;
                }
            std::printf ("%-26s %-6s %6.0f Hz %7.0f Hz %7.0f Hz %8.0f Hz %8.4f\n", preset.name.toRawUTF8(),
                         preset.values[kWave] > 0.5f ? "square" : "saw", rest * hertzPerAmp, plainTop * hertzPerAmp,
                         plainEnd * hertzPerAmp, accentTop * hertzPerAmp, std::sqrt (sum / count));
        }
        return 0;
    }

    // ---- patterns to listen to ----

    void renderPatterns (const juce::File& folder)
    {
        folder.createDirectory();
        LyserginumProcessor processor;
        const int count = (int) processor.patterns().size();
        for (int p = 0; p < count; ++p)
        {
            LyserginumProcessor player;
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
    if (args.size() >= 2 && args[0] == "--describe")
        return describe (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args.size() >= 2 && args[0] == "--arps")
        return presetArps (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args.size() >= 2 && args[0] == "--spread")
    {
        juce::StringArray taken (args);
        taken.removeRange (0, 3);
        return spread (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]), args.size() >= 3 ? args[2].getIntValue() : 0, taken);
    }
    if (args.size() >= 2 && args[0] == "--held")
    {
        juce::StringArray files (args);
        files.remove (0);
        return heldNotes (files);
    }
    if (args.size() >= 3 && args[0] == "--picture")
        return pictureOfRecording (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]),
                                   juce::File::getCurrentWorkingDirectory().getChildFile (args[2]),
                                   args.size() >= 4 ? args[3].getDoubleValue() : 0.0, args.size() >= 5 ? args[4].getDoubleValue() : 0.0);
    if (args.size() >= 2 && args[0] == "--compare")
    {
        juce::StringArray given (args);
        given.removeRange (0, 3);
        return compareWithRecording (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]),
                                     args.size() >= 3 ? juce::File::getCurrentWorkingDirectory().getChildFile (args[2]) : juce::File(),
                                     given);
    }
    if (args.size() >= 2 && args[0] == "--render")
    {
        renderPatterns (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        return 0;
    }
    if (args.size() >= 2 && args[0] == "--plugin")
    {
        pluginChecks (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        std::printf (failures == 0 ? "\nall checks passed\n" : "\n%d checks FAILED\n", failures);
        return failures;
    }

    soundChecks();
    pluginChecks (args.size() >= 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (args[0]) : juce::File());
    std::printf (failures == 0 ? "\nall checks passed\n" : "\n%d checks FAILED\n", failures);
    return failures;
}
