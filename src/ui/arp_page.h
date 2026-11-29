/* Taken from Corpuscular (a synthesizer based on Vital by Matt Tytel, GPLv3):
 * src/interface/editor_sections/arp_section.h. Modified for Wanderer, 2026, and for Lyserginum, 2026: a plain JUCE component on the window's
 * second tab, its lists as popup menus, the pattern and its settings kept as XML.
 *
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

// Lyserginum: the ARP tab. The Melody Atoms generators write a melody, the piano roll edits it and the built-in
// sequencer plays it from the note held in the DAW (or on a keyboard) as the tonic. Generating works while it plays.
// The pattern with all ARP settings can be saved to Documents\Lyserginum\Arps and picked back from there.
// With HARMONIC on, GENERATE first picks CHORDS chords of the scale (4 or more) and lays the melody over them.
// VELOCITY gives the notes a strength that follows the music (arp/arp_dynamics.h); the roll's lane edits it by hand.
// ACCENT and SLIDE say how many of the notes are accented and how many slide into the next (arp/arp_articulation.h):
// a note at or above the synth's accent velocity is accented; in the roll A and S switch them on the selected notes.
// A control with a list: a click in its middle opens the list, a click on its sides steps through it.
#pragma once

#include "arp_piano_roll.h"
#include "controls.h"
#include "plugin/plugin_processor.h"

namespace lyserginum::ui
{
    class ArpPage : public juce::Component,
                    public juce::FileDragAndDropTarget,
                    private ArpPianoRoll::Listener,
                    private juce::Timer
    {
    public:
        enum Mode { kPsyArp, kArpRiff, kArpStyled, kBass, kPad, kNumModes };

        ArpPage (LyserginumProcessor&, Panel&);

        void paint (juce::Graphics&) override;
        void resized() override;
        void visibilityChanged() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        // A MIDI clip dropped from the DAW (or a .mid file) becomes the pattern
        bool isInterestedInFileDrag (const juce::StringArray& files) override;
        void fileDragEnter (const juce::StringArray& files, int x, int y) override;
        void fileDragExit (const juce::StringArray& files) override;
        void filesDropped (const juce::StringArray& files, int x, int y) override;

        // The project was opened, or a saved arp loaded: the page shows the sequencer's pattern again
        void loadFromSequencer();

        // For the checks
        void generate();
        void setMode (int newMode);
        bool saveArpTo (const juce::File& file);
        void loadFile (const juce::File& file);
        const ArpPianoRoll& roll() const { return pianoRoll; }

    private:
        enum Control
        {
            kOn, kLatch, kModeList, kKey, kScaleGroup, kScale, kParam1, kParam2, kParam3, kParam4, kHarmonic, kChords,
            kGenerate, kRate, kOctave, kGate, kVelocity, kAccents, kSlides, kBars, kZoomTimeOut, kZoomTimeIn, kZoomNotesOut,
            kZoomNotesIn, kFit, kUndo, kRedo, kClear, kSave, kMidi, kSavedArp, kNumControls
        };

        void patternEdited() override;
        void timerCallback() override;

        // DRAG MIDI: dragged out, the pattern goes to the DAW as a MIDI clip; clicked, it is saved as a .mid file
        juce::File writeMidiClip();
        void dragMidiClip();
        void importMidiClip (const juce::File& file);

        bool hasList (int control) const;
        juce::StringArray listNames (int control, int& ticked) const;
        void selectFromList (int control, int index);
        void showList (int control);
        void saveArp();
        void browseArps();
        void stepSavedArp (int delta);
        juce::File arpFolder() const;
        juce::Array<juce::File> savedArps() const;

        void saveUiState();
        void pushPattern();

        juce::Rectangle<float> contentArea() const;
        juce::Rectangle<float> controlBounds (int control) const;
        juce::Rectangle<float> rollBounds() const;
        juce::Rectangle<float> infoBounds() const;

        juce::String controlTitle (int control) const;
        juce::String controlValue (int control) const;
        bool isButton (int control) const;
        bool isLit (int control) const;
        void stepControl (int control, int delta);
        void clickButton (int control);

        void setModeDefaults();
        bool hasHarmony() const { return mode != kPad; }    // PAD already plays chords
        int paramMin (int param) const;
        int paramMax (int param) const;
        juce::StringArray paramNames (int param) const;
        void applyDynamics();
        void articulate (std::vector<ArpSequencer::Note>& notes) const;
        int accentVelocity() const;
        void updateScaleHighlight();

        LyserginumProcessor& processor;
        Panel& panel;
        ArpSequencer& sequencer;
        ArpPianoRoll pianoRoll;
        bool loaded = false;

        int mode = kPsyArp;
        int key = 21;                       // Am
        int scaleGroup = 0;
        int scale = 1;
        int params[4] = {};
        bool harmonic = false;              // HARMONIC: the melody follows a chord progression
        int chordCount = 4;                 // CHORDS: how many chords the melody goes through
        int dynamics = 60;                  // VELOCITY: 0 (all notes equal) .. 100 (%)
        int accents = 30;                   // ACCENT: the share of the notes that are accented, %
        int slides = 20;                    // SLIDE: the share of the notes that slide into the next, %
        int patternChords = 0;              // chords the current melody was laid over (0 = none), for VELOCITY
        juce::String info;
        juce::File currentArpFile;
        bool midiPressed = false;
        bool midiDropHover = false;
        juce::String midiStatus;            // shown instead of the melody info until the next GENERATE

        std::unique_ptr<juce::FileChooser> chooser;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpPage)
    };
}
