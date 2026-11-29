/* Taken from Corpuscular (a synthesizer based on Vital by Matt Tytel, GPLv3):
 * src/interface/editor_sections/arp_section.cpp. Modified for Wanderer, 2026, and for Lyserginum, 2026: a plain JUCE component on the window's
 * second tab, its lists as popup menus, the pattern and its settings kept as XML.
 *
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "arp_page.h"

#include "tab_look.h"
#include "arp/arp_articulation.h"
#include "arp/arp_dynamics.h"
#include "melody_atoms/ArpGen.h"
#include "melody_atoms/ArpTurnaround.h"
#include "melody_atoms/ArpsyGen.h"
#include "melody_atoms/BassGen.h"
#include "melody_atoms/Generators.h"
#include "melody_atoms/Harmony.h"
#include "melody_atoms/MusicData.h"

namespace lyserginum::ui
{
    namespace
    {
        const char* const kArpModeNames[] = { "PSY ARP", "ARP", "ARP STYLED", "BASS", "PAD" };

        // Per mode: titles of the four mode settings and their defaults (from Melody Atoms)
        const char* const kArpParamTitles[ArpPage::kNumModes][4] = {
            { "COLOR NOTES", "BARS", "OCTAVES", "STRUCTURE" },
            { "NOTES", "BARS", "REPEATS", "ENDING" },
            { "OCTAVES", "BARS", "REPEATS", "GENRE" },
            { "NOTES", "BARS", "REPEATS", "PATTERN" },
            { "CHORDS", "LENGTH", "", "" },
        };
        const int kArpParamDefaults[ArpPage::kNumModes][4] = {
            { 5, 4, 2, 0 }, { 4, 4, 1, 0 }, { 2, 4, 1, 0 }, { 4, 4, 1, 0 }, { 4, 4, 0, 0 },
        };
        constexpr int kArpDefaultKey = 21;      // Am

        // Share of the row each control takes; row A is the generator, row B the player and the roll tools
        const float kArpRowA[] = { 0.05f, 0.06f, 0.085f, 0.06f, 0.10f, 0.11f, 0.065f, 0.06f, 0.065f, 0.10f,
                                   0.08f, 0.065f, 0.10f };
        const float kArpRowB[] = { 0.065f, 0.065f, 0.06f, 0.07f, 0.065f, 0.06f, 0.065f, 0.045f, 0.045f, 0.045f, 0.045f,
                                   0.04f, 0.05f, 0.05f, 0.05f, 0.045f, 0.055f, 0.08f };
        // Clicking the middle of a list control opens the list, its sides step through it
        constexpr float kArpListSide = 0.22f;
        constexpr int kArpRowACount = 13;
        // HARMONIC: at least 4 chords per melody, more when asked
        constexpr int kArpMinChords = 4;
        constexpr int kArpMaxChords = 8;
        // VELOCITY steps by 10 %
        constexpr int kArpDefaultDynamics = 60;
        constexpr int kArpDynamicsStep = 10;
        // ACCENT and SLIDE: the share of a melody's notes that are accented, that slide
        constexpr int kArpDefaultAccents = 30;
        constexpr int kArpDefaultSlides = 20;
        const juce::Colour kArpAccentColour (0xffff9a2e);

        using tab::kPlate;
        using tab::kCell;
        using tab::kText;
        using tab::kValue;
        using tab::kActive;

        mg::MusicData& arpMusicData()
        {
            static mg::MusicData data;
            return data;
        }

        int arpWrap (int value, int size)
        {
            return size <= 0 ? 0 : ((value % size) + size) % size;
        }

        bool arpIsMidiFile (const juce::String& path)
        {
            return path.endsWithIgnoreCase (".mid") || path.endsWithIgnoreCase (".midi");
        }
    }

    ArpPage::ArpPage (LyserginumProcessor& p, Panel& owner)
        : processor (p), panel (owner), sequencer (p.arp())
    {
        setOpaque (true);
        for (int i = 0; i < 4; ++i)
            params[i] = kArpParamDefaults[kPsyArp][i];
        key = kArpDefaultKey;
        chordCount = kArpMinChords;
        dynamics = kArpDefaultDynamics;

        // Natural minor to start with, wherever the library sorts it
        const auto& categories = arpMusicData().categories();
        for (int c = 0; c < categories.size(); ++c)
        {
            const auto& scales = categories.getReference (c).scales;
            for (int s = 0; s < scales.size(); ++s)
            {
                if (scales.getReference (s).name.startsWithIgnoreCase ("Natural minor"))
                {
                    scaleGroup = c;
                    scale = s;
                }
            }
        }

        ArpPianoRoll::Look look;
        look.note = kActive;
        look.accent = kArpAccentColour;
        look.accentVelocity = accentVelocity();
        look.font = [this] (float height) { return panel.art().panelFont (height); };
        pianoRoll.setLook (look);
        pianoRoll.setListener (this);
        addAndMakeVisible (pianoRoll);
    }

    // Settings ---------------------------------------------------------------------------------------------------

    void ArpPage::loadFromSequencer()
    {
        const juce::StringPairArray ui = sequencer.getUiState();
        const auto& categories = arpMusicData().categories();
        auto number = [&ui] (const char* name, int fallback) { return ui.containsKey (name) ? ui[name].getIntValue() : fallback; };
        if (ui.containsKey ("mode"))
        {
            mode = juce::jlimit (0, (int) kNumModes - 1, number ("mode", 0));
            key = juce::jlimit (0, mg::MusicData::tonalities().size() - 1, number ("key", kArpDefaultKey));
            scaleGroup = juce::jlimit (0, std::max (0, categories.size() - 1), number ("group", 0));
            const int numScales = categories.isEmpty() ? 1 : categories.getReference (scaleGroup).scales.size();
            scale = juce::jlimit (0, std::max (0, numScales - 1), number ("scale", 0));
            for (int i = 0; i < 4; ++i)
                params[i] = juce::jlimit (paramMin (i), std::max (paramMin (i), paramMax (i)),
                                          number (("p" + juce::String (i)).toRawUTF8(), params[i]));
            info = ui["info"];
            harmonic = number ("harmonic", 0) != 0;
            chordCount = juce::jlimit (kArpMinChords, kArpMaxChords, number ("chords", kArpMinChords));
            dynamics = juce::jlimit (0, 100, number ("dynamics", kArpDefaultDynamics));
            accents = juce::jlimit (0, 100, number ("accents", kArpDefaultAccents));
            slides = juce::jlimit (0, 100, number ("slides", kArpDefaultSlides));
            patternChords = juce::jlimit (0, kArpMaxChords, number ("patternChords", 0));
        }

        const bool firstLoad = ! loaded;
        loaded = true;
        pianoRoll.setPattern (sequencer.getNotes(), sequencer.getLength(), false);
        if (firstLoad)
            pianoRoll.fitToPattern();
        updateScaleHighlight();
        repaint();
    }

    void ArpPage::saveUiState()
    {
        juce::StringPairArray ui;
        ui.set ("mode", juce::String (mode));
        ui.set ("key", juce::String (key));
        ui.set ("group", juce::String (scaleGroup));
        ui.set ("scale", juce::String (scale));
        for (int i = 0; i < 4; ++i)
            ui.set ("p" + juce::String (i), juce::String (params[i]));
        ui.set ("harmonic", harmonic ? "1" : "0");
        ui.set ("chords", juce::String (chordCount));
        ui.set ("dynamics", juce::String (dynamics));
        ui.set ("accents", juce::String (accents));
        ui.set ("slides", juce::String (slides));
        ui.set ("patternChords", juce::String (patternChords));
        ui.set ("info", info);
        sequencer.setUiState (ui);
    }

    void ArpPage::pushPattern()
    {
        sequencer.setPattern (pianoRoll.getNotes(), pianoRoll.getLength(), sequencer.getRoot());
    }

    void ArpPage::patternEdited()
    {
        pushPattern();
        repaint (0, 0, getWidth(), juce::roundToInt (rollBounds().getY()));
    }

    void ArpPage::updateScaleHighlight()
    {
        const auto& categories = arpMusicData().categories();
        juce::Array<int> steps;
        if (scaleGroup < categories.size() && scale < categories.getReference (scaleGroup).scales.size())
            steps = categories.getReference (scaleGroup).scales.getReference (scale).steps;
        pianoRoll.setScale (key % 12, steps);
    }

    void ArpPage::setModeDefaults()
    {
        for (int i = 0; i < 4; ++i)
            params[i] = kArpParamDefaults[mode][i];
    }

    void ArpPage::setMode (int newMode)
    {
        mode = juce::jlimit (0, (int) kNumModes - 1, newMode);
        setModeDefaults();
        saveUiState();
        repaint();
    }

    juce::StringArray ArpPage::paramNames (int param) const
    {
        if (param != 3)
            return {};
        if (mode == kPsyArp)
            return mg::arpsyStructureNames();
        if (mode == kArpRiff)
            return mg::arpEndingNames();
        if (mode == kArpStyled)
            return mg::arpGenreNames();
        if (mode == kBass)
            return mg::bassPatternNames();
        return {};
    }

    int ArpPage::paramMin (int param) const
    {
        if (juce::String (kArpParamTitles[mode][param]).isEmpty())
            return 0;
        if (param == 3)
            return 0;
        if (mode == kPsyArp && param == 0)
            return 0;
        if (param == 2 && mode != kPsyArp)
            return 0;
        return 1;
    }

    int ArpPage::paramMax (int param) const
    {
        if (juce::String (kArpParamTitles[mode][param]).isEmpty())
            return 0;
        if (param == 3)
            return std::max (0, paramNames (3).size() - 1);
        if (mode == kPsyArp)
            return param == 0 ? 12 : (param == 1 ? 16 : 3);
        if (mode == kArpStyled && param == 0)
            return 3;
        if (mode == kPad)
            return param == 0 ? 8 : 16;
        if (param == 2)
            return 15;
        return 16;
    }

    // Generation -------------------------------------------------------------------------------------------------

    void ArpPage::generate()
    {
        const auto& categories = arpMusicData().categories();
        if (scaleGroup >= categories.size() || scale >= categories.getReference (scaleGroup).scales.size())
            return;

        const mg::Scale& theScale = categories.getReference (scaleGroup).scales.getReference (scale);
        const juce::String tonality = mg::MusicData::tonalities()[key];
        juce::Random random (juce::Random::getSystemRandom().nextInt64());
        juce::StringArray lines;
        mg::Clip clip;
        const int bars = std::max (1, params[1]);
        const int repeats = juce::jlimit (0, bars - 1, params[2]);

        if (mode == kPsyArp)
            clip = mg::generateArpsy (tonality, theScale.steps, params[0], bars, juce::jlimit (1, 3, params[2]), params[3], random, lines);
        else if (mode == kArpRiff)
            clip = mg::generateArpRiff (tonality, theScale.steps, params[0], 2, bars, repeats, random, lines, params[3]);
        else if (mode == kArpStyled)
        {
            const juce::String genre = mg::arpGenreNames()[params[3]];
            clip = mg::generateArpStyled (tonality, theScale.name, theScale.steps, genre, juce::jlimit (1, 3, params[0]), bars,
                                          repeats, random, lines);
        }
        else if (mode == kBass)
        {
            const juce::String pattern = mg::bassPatternNames()[params[3]];
            clip = mg::generateBass (tonality, theScale.name, theScale.steps, pattern, params[0], bars - repeats, repeats,
                                     random, lines);
        }
        else
        {
            mg::Scale padScale = theScale;
            lines = mg::generateProgression (tonality, padScale, params[0], params[1], random);
            clip = mg::renderClip (mg::Mode::Pad, lines);
        }

        // HARMONIC: the chords share the melody equally, the melody is bent onto them
        patternChords = 0;
        if (harmonic && hasHarmony() && ! clip.isEmpty())
        {
            int clipEnd = 0;
            for (const mg::NoteEvent& event : clip)
                clipEnd = std::max (clipEnd, event.startSixteenth + std::max (1, event.lengthSixteenth));
            const int total = std::max (16, ((clipEnd + 15) / 16) * 16);
            const juce::StringArray chords = mg::harmonyProgression (tonality, theScale, chordCount, random);
            if (! chords.isEmpty())
            {
                clip = mg::fitToChords (clip, chords, total, mode == kBass);
                patternChords = chords.size();
                lines.insert (0, "Chords: " + chords.joinIntoString (" "));
            }
        }

        std::vector<ArpSequencer::Note> notes;
        int end = 0;
        for (const mg::NoteEvent& event : clip)
        {
            notes.push_back ({ event.midi, event.startSixteenth, std::max (1, event.lengthSixteenth), 100 });
            end = std::max (end, event.startSixteenth + event.lengthSixteenth);
        }
        if (notes.empty())
            return;

        const int length = std::max (16, ((end + 15) / 16) * 16);
        arp_dynamics::apply (notes, length, (float) dynamics / 100.0f, patternChords);
        articulate (notes);
        const int root = 60 + key % 12;
        info = lines.joinIntoString ("  ");
        midiStatus.clear();

        pianoRoll.setPattern (notes, length, true);
        pianoRoll.fitToPattern();
        sequencer.setPattern (notes, length, root);
        saveUiState();
        repaint();
    }

    // VELOCITY turned: the strength of the notes is laid anew (UNDO brings the old one back)
    void ArpPage::applyDynamics()
    {
        std::vector<ArpSequencer::Note> notes = pianoRoll.getNotes();
        if (notes.empty())
            return;
        arp_dynamics::apply (notes, pianoRoll.getLength(), (float) dynamics / 100.0f, patternChords);
        articulate (notes);
        pianoRoll.setPattern (notes, pianoRoll.getLength(), true);
        pushPattern();
    }

    // ACCENT and SLIDE: which notes are accented and which slide, laid over the strength VELOCITY gave them
    void ArpPage::articulate (std::vector<ArpSequencer::Note>& notes) const
    {
        arp_articulation::accents (notes, (float) accents / 100.0f, accentVelocity());
        arp_articulation::slides (notes, (float) slides / 100.0f);
    }

    int ArpPage::accentVelocity() const
    {
        return juce::roundToInt (processor.state().getRawParameterValue (paramId (kAccentVelocity))->load());
    }

    // Controls ---------------------------------------------------------------------------------------------------

    juce::Rectangle<float> ArpPage::contentArea() const
    {
        const float padding = std::max (6.0f, (float) getHeight() * 0.016f);
        return getLocalBounds().toFloat().reduced (padding * 2.0f, padding);
    }

    juce::Rectangle<float> ArpPage::controlBounds (int control) const
    {
        const auto content = contentArea();
        const bool rowA = control < kArpRowACount;
        const float top = content.getY() + content.getHeight() * (rowA ? 0.0f : 0.125f);
        const float height = content.getHeight() * (rowA ? 0.115f : 0.10f);
        const float* weights = rowA ? kArpRowA : kArpRowB;
        const int index = rowA ? control : control - kArpRowACount;
        float x = content.getX();
        for (int i = 0; i < index; ++i)
            x += weights[i] * content.getWidth();
        return juce::Rectangle<float> (x, top, weights[index] * content.getWidth(), height)
                   .reduced (std::max (2.0f, content.getWidth() * 0.002f));
    }

    juce::Rectangle<float> ArpPage::rollBounds() const
    {
        const auto content = contentArea();
        return { content.getX(), content.getY() + content.getHeight() * 0.235f, content.getWidth(), content.getHeight() * 0.715f };
    }

    juce::Rectangle<float> ArpPage::infoBounds() const
    {
        const auto content = contentArea();
        return content.withTop (content.getY() + content.getHeight() * 0.955f);
    }

    bool ArpPage::isButton (int control) const
    {
        return control == kOn || control == kLatch || control == kGenerate || (control == kHarmonic && hasHarmony())
            || (control >= kZoomTimeOut && control != kSavedArp);
    }

    bool ArpPage::isLit (int control) const
    {
        if (control == kOn)
            return sequencer.isEnabled();
        if (control == kLatch)
            return sequencer.isLatched();
        if (control == kGenerate)
            return true;
        if (control == kHarmonic)
            return harmonic;
        if (control == kUndo)
            return pianoRoll.canUndo();
        if (control == kRedo)
            return pianoRoll.canRedo();
        return false;
    }

    juce::String ArpPage::controlTitle (int control) const
    {
        switch (control)
        {
            case kModeList:   return "MODE";
            case kKey:        return "KEY";
            case kScaleGroup: return "SCALE GROUP";
            case kScale:      return "SCALE";
            case kParam1: case kParam2: case kParam3: case kParam4: return kArpParamTitles[mode][control - kParam1];
            case kChords:     return hasHarmony() ? "CHORDS" : "";
            case kRate:       return "RATE";
            case kOctave:     return "OCTAVE";
            case kGate:       return "GATE";
            case kVelocity:   return "VELOCITY";
            case kAccents:    return "ACCENT";
            case kSlides:     return "SLIDE";
            case kBars:       return "LENGTH";
            case kSavedArp:   return "SAVED ARP";
            default:          return {};
        }
    }

    juce::String ArpPage::controlValue (int control) const
    {
        const auto& categories = arpMusicData().categories();
        switch (control)
        {
            case kOn:           return "ON";
            case kLatch:        return "LATCH";
            case kGenerate:     return "GENERATE";
            case kHarmonic:     return "HARMONIC";
            case kChords:       return juce::String (chordCount);
            case kZoomTimeOut:  return "TIME -";
            case kZoomTimeIn:   return "TIME +";
            case kZoomNotesOut: return "NOTES -";
            case kZoomNotesIn:  return "NOTES +";
            case kFit:          return "FIT";
            case kUndo:         return "UNDO";
            case kRedo:         return "REDO";
            case kClear:        return "CLEAR";
            case kSave:         return "SAVE";
            case kMidi:         return "DRAG MIDI";
            case kSavedArp:     return currentArpFile == juce::File() ? juce::String ("-") : currentArpFile.getFileNameWithoutExtension();
            case kModeList:     return kArpModeNames[mode];
            case kKey:          return mg::MusicData::tonalities()[key];
            case kScaleGroup:
                return scaleGroup < categories.size() ? categories.getReference (scaleGroup).name : juce::String ("-");
            case kScale:
                if (scaleGroup < categories.size() && scale < categories.getReference (scaleGroup).scales.size())
                    return categories.getReference (scaleGroup).scales.getReference (scale).name;
                return "-";
            case kParam1: case kParam2: case kParam3: case kParam4:
            {
                const int param = control - kParam1;
                if (controlTitle (control).isEmpty())
                    return {};
                const juce::StringArray names = paramNames (param);
                if (! names.isEmpty())
                    return names[juce::jlimit (0, names.size() - 1, params[param])];
                return juce::String (params[param]);
            }
            case kRate:         return ArpSequencer::rateName (sequencer.getRate());
            case kOctave:
            {
                const int octave = sequencer.getOctave();
                return octave > 0 ? "+" + juce::String (octave) : juce::String (octave);
            }
            case kGate:         return juce::String (juce::roundToInt (sequencer.getGate() * 100.0f)) + "%";
            case kVelocity:     return dynamics == 0 ? juce::String ("OFF") : juce::String (dynamics) + "%";
            case kAccents:      return accents == 0 ? juce::String ("OFF") : juce::String (accents) + "%";
            case kSlides:       return slides == 0 ? juce::String ("OFF") : juce::String (slides) + "%";
            case kBars:
            {
                const int length = pianoRoll.getLength();
                return length % 16 == 0 ? juce::String (length / 16) + (length == 16 ? " bar" : " bars")
                                        : juce::String (length) + " steps";
            }
            default:            return {};
        }
    }

    void ArpPage::stepControl (int control, int delta)
    {
        const auto& categories = arpMusicData().categories();
        switch (control)
        {
            case kModeList:
                mode = arpWrap (mode + delta, kNumModes);
                setModeDefaults();
                break;
            case kKey:
                key = arpWrap (key + delta, mg::MusicData::tonalities().size());
                updateScaleHighlight();
                break;
            case kScaleGroup:
                scaleGroup = arpWrap (scaleGroup + delta, categories.size());
                scale = 0;
                updateScaleHighlight();
                break;
            case kScale:
                if (scaleGroup < categories.size())
                    scale = arpWrap (scale + delta, categories.getReference (scaleGroup).scales.size());
                updateScaleHighlight();
                break;
            case kParam1: case kParam2: case kParam3: case kParam4:
            {
                const int param = control - kParam1;
                const int low = paramMin (param), high = paramMax (param);
                if (high >= low)
                    params[param] = low + arpWrap (params[param] - low + delta, high - low + 1);
                break;
            }
            case kChords:
                chordCount = kArpMinChords + arpWrap (chordCount - kArpMinChords + delta, kArpMaxChords - kArpMinChords + 1);
                break;
            case kRate:
                sequencer.setRate (juce::jlimit (0, (int) ArpSequencer::kNumRates - 1, sequencer.getRate() + delta));
                break;
            case kOctave:
                sequencer.setOctave (sequencer.getOctave() + delta);
                break;
            case kGate:
                sequencer.setGate (sequencer.getGate() + (float) delta * 0.05f);
                break;
            case kVelocity:
                dynamics = juce::jlimit (0, 100, dynamics + delta * kArpDynamicsStep);
                applyDynamics();
                break;
            case kAccents:
                accents = juce::jlimit (0, 100, accents + delta * kArpDynamicsStep);
                applyDynamics();
                break;
            case kSlides:
                slides = juce::jlimit (0, 100, slides + delta * kArpDynamicsStep);
                applyDynamics();
                break;
            case kBars:
            {
                const int length = pianoRoll.getLength();
                const int bars = length % 16 == 0 ? length / 16 + delta : (delta > 0 ? length / 16 + 1 : length / 16);
                pianoRoll.setLength (juce::jlimit (1, ArpSequencer::kMaxSteps / 16, bars) * 16);
                break;
            }
            default:
                break;
        }
        saveUiState();
    }

    void ArpPage::clickButton (int control)
    {
        switch (control)
        {
            case kOn:           sequencer.setEnabled (! sequencer.isEnabled()); break;
            case kLatch:        sequencer.setLatch (! sequencer.isLatched()); break;
            case kGenerate:     generate(); return;
            case kHarmonic:     harmonic = ! harmonic; saveUiState(); return;
            case kZoomTimeOut:  pianoRoll.zoomTime (1.5f); break;
            case kZoomTimeIn:   pianoRoll.zoomTime (1.0f / 1.5f); break;
            case kZoomNotesOut: pianoRoll.zoomPitch (1.3f); break;
            case kZoomNotesIn:  pianoRoll.zoomPitch (1.0f / 1.3f); break;
            case kFit:          pianoRoll.fitToPattern(); break;
            case kUndo:         pianoRoll.undo(); break;
            case kRedo:         pianoRoll.redo(); break;
            case kClear:        pianoRoll.clearNotes(); break;
            case kSave:         saveArp(); return;
            default:            break;
        }
    }

    void ArpPage::mouseDown (const juce::MouseEvent& e)
    {
        for (int control = 0; control < kNumControls; ++control)
        {
            const auto bounds = controlBounds (control);
            if (! bounds.contains (e.position))
                continue;

            const float position = (e.position.x - bounds.getX()) / bounds.getWidth();
            const int side = position < kArpListSide ? -1 : (position > 1.0f - kArpListSide ? 1 : 0);
            // DRAG MIDI decides on mouse up (click) or on the first drag (drag to the DAW)
            if (control == kMidi)
            {
                midiPressed = true;
                return;
            }
            if (isButton (control))
                clickButton (control);
            else if (control == kSavedArp)
            {
                if (side == 0)
                    browseArps();
                else
                    stepSavedArp (side);
            }
            else if (hasList (control) && side == 0)
            {
                showList (control);
                return;
            }
            else if (! controlTitle (control).isEmpty())
                stepControl (control, e.position.x < bounds.getCentreX() ? -1 : 1);
            repaint();
            return;
        }
    }

    void ArpPage::mouseDrag (const juce::MouseEvent& e)
    {
        static constexpr int kDragStartDistance = 6;
        if (midiPressed && e.getDistanceFromDragStart() > kDragStartDistance)
        {
            midiPressed = false;
            dragMidiClip();
        }
    }

    void ArpPage::mouseUp (const juce::MouseEvent&)
    {
        if (! midiPressed)
            return;

        midiPressed = false;
        const juce::File file = writeMidiClip();
        midiStatus = file == juce::File() ? juce::String ("Can't write the MIDI file") : "MIDI saved: " + file.getFullPathName();
        repaint();
    }

    // MIDI clips -------------------------------------------------------------------------------------------------

    juce::File ArpPage::writeMidiClip()
    {
        const juce::File folder = arpFolder().getChildFile ("MIDI");
        if (! folder.isDirectory() && ! folder.createDirectory())
            return {};

        // Named after the saved arp, otherwise after the key and the mode; a new file each time,
        // so a clip already in the DAW never changes under it
        juce::String name = currentArpFile != juce::File() ? currentArpFile.getFileNameWithoutExtension()
                                                           : juce::String ("Arp ") + controlValue (kKey) + " " + kArpModeNames[mode];
        name = juce::File::createLegalFileName (name);
        const juce::File file = folder.getNonexistentChildFile (name, ".mid", false);
        return sequencer.writeMidiFile (file, name) ? file : juce::File();
    }

    void ArpPage::dragMidiClip()
    {
        const juce::File file = writeMidiClip();
        if (file == juce::File())
        {
            midiStatus = "Can't write the MIDI file";
            repaint();
            return;
        }

        midiStatus = "MIDI clip: " + file.getFileName();
        repaint();
        juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (file.getFullPathName()), false, this);
    }

    bool ArpPage::isInterestedInFileDrag (const juce::StringArray& files)
    {
        for (const auto& file : files)
            if (arpIsMidiFile (file))
                return true;
        return false;
    }

    void ArpPage::fileDragEnter (const juce::StringArray&, int, int)
    {
        midiDropHover = true;
        repaint();
    }

    void ArpPage::fileDragExit (const juce::StringArray&)
    {
        midiDropHover = false;
        repaint();
    }

    void ArpPage::filesDropped (const juce::StringArray& files, int, int)
    {
        midiDropHover = false;
        for (const auto& path : files)
        {
            if (arpIsMidiFile (path))
            {
                importMidiClip (juce::File (path));
                break;
            }
        }
        repaint();
    }

    void ArpPage::importMidiClip (const juce::File& file)
    {
        std::vector<ArpSequencer::Note> notes;
        int length = 0;
        if (! ArpSequencer::readMidiFile (file, sequencer.getRate(), notes, length))
        {
            midiStatus = "No notes in " + file.getFileName();
            return;
        }

        // Like a generated melody: the notes in the current KEY, UNDO brings the old pattern back
        pianoRoll.setPattern (notes, length, true);
        pianoRoll.fitToPattern();
        sequencer.setPattern (notes, length, 60 + key % 12);
        currentArpFile = juce::File();
        info = "From MIDI: " + file.getFileNameWithoutExtension();
        midiStatus = "MIDI loaded: " + file.getFileName() + ", " + juce::String ((int) notes.size()) + " notes";
        saveUiState();
    }

    // Lists ------------------------------------------------------------------------------------------------------

    bool ArpPage::hasList (int control) const
    {
        return control == kModeList || control == kKey || control == kScaleGroup || control == kScale
            || (control == kParam4 && ! paramNames (3).isEmpty());
    }

    juce::StringArray ArpPage::listNames (int control, int& ticked) const
    {
        juce::StringArray names;
        const auto& categories = arpMusicData().categories();
        ticked = -1;
        if (control == kModeList)
        {
            for (const char* name : kArpModeNames)
                names.add (name);
            ticked = mode;
        }
        else if (control == kKey)
        {
            names = mg::MusicData::tonalities();
            ticked = key;
        }
        else if (control == kScaleGroup)
        {
            for (const auto& category : categories)
                names.add (category.name);
            ticked = scaleGroup;
        }
        else if (control == kScale && scaleGroup < categories.size())
        {
            for (const auto& item : categories.getReference (scaleGroup).scales)
                names.add (item.name);
            ticked = scale;
        }
        else if (control == kParam4)
        {
            names = paramNames (3);
            ticked = params[3];
        }
        return names;
    }

    void ArpPage::selectFromList (int control, int index)
    {
        if (index < 0)
            return;
        if (control == kModeList)
        {
            mode = juce::jlimit (0, (int) kNumModes - 1, index);
            setModeDefaults();
        }
        else if (control == kKey)
            key = juce::jlimit (0, mg::MusicData::tonalities().size() - 1, index);
        else if (control == kScaleGroup)
        {
            scaleGroup = juce::jlimit (0, std::max (0, arpMusicData().categories().size() - 1), index);
            scale = 0;
        }
        else if (control == kScale)
            scale = index;
        else if (control == kParam4)
            params[3] = juce::jlimit (paramMin (3), paramMax (3), index);

        updateScaleHighlight();
        saveUiState();
        repaint();
    }

    void ArpPage::showList (int control)
    {
        constexpr int perColumn = 24;
        int ticked = -1;
        const juce::StringArray names = listNames (control, ticked);
        juce::PopupMenu menu;
        for (int i = 0; i < names.size(); ++i)
        {
            if (i > 0 && i % perColumn == 0)
                menu.addColumnBreak();
            menu.addItem (i + 1, names[i], true, i == ticked);
        }

        // shown inside the plugin's own window, under the control
        juce::Component::SafePointer<ArpPage> safe (this);
        const auto area = localAreaToGlobal (controlBounds (control).toNearestInt());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area).withParentComponent (getParentComponent()),
                            [safe, control] (int chosen)
                            {
                                if (safe != nullptr && chosen > 0)
                                    safe->selectFromList (control, chosen - 1);
                            });
    }

    // Saved arps -------------------------------------------------------------------------------------------------

    juce::File ArpPage::arpFolder() const
    {
        return dataFolder().getChildFile (ArpSequencer::kFolderName);
    }

    juce::Array<juce::File> ArpPage::savedArps() const
    {
        juce::Array<juce::File> files = arpFolder().findChildFiles (juce::File::findFiles, false,
                                                                    juce::String ("*") + ArpSequencer::kExtension);
        files.sort();
        return files;
    }

    bool ArpPage::saveArpTo (const juce::File& file)
    {
        saveUiState();
        file.getParentDirectory().createDirectory();
        if (! sequencer.toXml()->writeTo (file))
            return false;
        currentArpFile = file;
        repaint();
        return true;
    }

    void ArpPage::saveArp()
    {
        const juce::File folder = arpFolder();
        folder.createDirectory();
        const juce::File suggested = currentArpFile != juce::File() ? currentArpFile
            : folder.getChildFile (juce::File::createLegalFileName ("Arp " + controlValue (kKey) + " " + kArpModeNames[mode])
                                   + ArpSequencer::kExtension);
        chooser = std::make_unique<juce::FileChooser> ("Save the arp", suggested, juce::String ("*") + ArpSequencer::kExtension);
        juce::Component::SafePointer<ArpPage> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe] (const juce::FileChooser& dialog)
                              {
                                  const juce::File file = dialog.getResult();
                                  if (safe == nullptr || file == juce::File())
                                      return;
                                  if (! safe->saveArpTo (file.withFileExtension (ArpSequencer::kExtension)))
                                  {
                                      safe->midiStatus = "Can't write " + file.getFileName();
                                      safe->repaint();
                                  }
                              });
    }

    void ArpPage::loadFile (const juce::File& file)
    {
        if (! file.existsAsFile())
            return;
        const auto xml = juce::parseXML (file);
        if (xml == nullptr || ! xml->hasTagName (ArpSequencer::kXmlTag))
            return;

        // A saved arp brings its pattern and settings but leaves ON as it is
        const bool enabled = sequencer.isEnabled();
        sequencer.fromXml (*xml);
        sequencer.setEnabled (enabled);
        currentArpFile = file;
        pianoRoll.setPattern (sequencer.getNotes(), sequencer.getLength(), true);
        pianoRoll.fitToPattern();
        loadFromSequencer();
    }

    void ArpPage::stepSavedArp (int delta)
    {
        const auto files = savedArps();
        if (files.isEmpty())
            return;
        const int now = files.indexOf (currentArpFile);
        loadFile (files[now < 0 ? (delta > 0 ? 0 : files.size() - 1) : arpWrap (now + delta, files.size())]);
    }

    void ArpPage::browseArps()
    {
        constexpr int perColumn = 24;
        const auto files = savedArps();
        juce::PopupMenu menu;
        if (files.isEmpty())
            menu.addItem (-1, "No saved arps yet: SAVE writes one", false);
        for (int i = 0; i < files.size(); ++i)
        {
            if (i > 0 && i % perColumn == 0)
                menu.addColumnBreak();
            menu.addItem (i + 1, files[i].getFileNameWithoutExtension(), true, files[i] == currentArpFile);
        }

        juce::Component::SafePointer<ArpPage> safe (this);
        const auto area = localAreaToGlobal (controlBounds (kSavedArp).toNearestInt());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area).withParentComponent (getParentComponent()),
                            [safe, files] (int chosen)
                            {
                                if (safe != nullptr && chosen > 0)
                                    safe->loadFile (files[chosen - 1]);
                            });
    }

    // Component --------------------------------------------------------------------------------------------------

    void ArpPage::resized()
    {
        pianoRoll.setBounds (rollBounds().toNearestInt());
    }

    void ArpPage::visibilityChanged()
    {
        if (isShowing())
        {
            loadFromSequencer();
            startTimerHz (30);
        }
        else
            stopTimer();
    }

    void ArpPage::timerCallback()
    {
        pianoRoll.setPlayhead (sequencer.getPlayhead());
        pianoRoll.setAccentVelocity (accentVelocity());     // changed in the display's menu: the roll shows it at once
    }

    void ArpPage::paint (juce::Graphics& g)
    {
        g.fillAll (kPlate);

        const auto& art = panel.art();
        const float fontHeight = std::max (10.0f, contentArea().getHeight() * 0.026f);
        const float rounding = std::max (2.0f, fontHeight * 0.25f);

        for (int control = 0; control < kNumControls; ++control)
        {
            auto bounds = controlBounds (control);
            const juce::String title = controlTitle (control);
            const juce::String value = controlValue (control);
            if (! isButton (control) && title.isEmpty())
                continue;

            // Every control keeps a title line so the rows line up
            const auto titleBounds = bounds.removeFromTop (bounds.getHeight() * 0.36f);
            g.setColour (kText);
            g.setFont (art.panelFont (fontHeight * 0.8f));
            g.drawFittedText (title, titleBounds.toNearestInt(), juce::Justification::centred, 1, 0.7f);

            if (isButton (control))
            {
                const bool lit = isLit (control);
                g.setColour (lit ? kActive : kCell);
                g.fillRoundedRectangle (bounds, rounding);
                g.setColour (lit ? kText : kValue);
                g.setFont (art.panelFont (fontHeight));
                g.drawFittedText (value, bounds.toNearestInt(), juce::Justification::centred, 1, 0.6f);
                continue;
            }

            g.setColour (kCell);
            g.fillRoundedRectangle (bounds, rounding);
            g.setColour (kValue);
            g.setFont (art.panelFont (fontHeight));
            const auto arrows = bounds.reduced (bounds.getHeight() * 0.25f, 0.0f);
            g.drawText ("<", arrows, juce::Justification::centredLeft);
            g.drawText (">", arrows, juce::Justification::centredRight);
            g.drawFittedText (value, arrows.reduced (fontHeight * 0.9f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.55f);
        }

        g.setColour (kText.withMultipliedAlpha (0.75f));
        g.setFont (art.panelFont (fontHeight * 0.85f));
        g.drawFittedText (midiStatus.isEmpty() ? info : midiStatus, infoBounds().toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);

        // A MIDI clip is being dragged over the tab: a frame around the notes it will replace
        if (midiDropHover)
        {
            g.setColour (kActive);
            g.drawRoundedRectangle (rollBounds().expanded (3.0f), rounding, 2.0f);
        }
    }
}
