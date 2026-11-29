/* Taken from Corpuscular (a synthesizer based on Vital by Matt Tytel, GPLv3):
 * src/interface/editor_sections/arp_piano_roll.h. Modified for Wanderer, 2026, and for Lyserginum, 2026: drawn with plain JUCE graphics into
 * a kept picture (no OpenGL), colours and font given by the ARP tab.
 *
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

// Lyserginum: the piano roll of the ARP tab.
// Mouse: click an empty cell to add a note (drag to place it), drag a note to move it, drag its right edge to
// change its length, right-click or double-click to delete, Shift+drag on empty space to select a box,
// Shift+click adds to the selection, click or drag in the ruler to move the pattern end.
// Wheel scrolls notes, Shift+wheel scrolls time, Ctrl+wheel zooms time, Alt+wheel zooms notes.
// Keys: Delete, Ctrl+A, Ctrl+C / Ctrl+V, Ctrl+D (duplicate), Ctrl+Z / Ctrl+Y, arrows move (Shift: by octave or bar).
// Under the notes is the VELOCITY lane: a bar per note, as tall as the note is strong. Dragging in it sets the bars
// under the mouse (only the selected ones when the column has a selected note). A new note takes the last strength set.
// Everything but the running line is kept as a picture: while the pattern plays only the line's strip is repainted.
#pragma once

#include "arp/arp_sequencer.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace lyserginum::ui
{
    class ArpPianoRoll : public juce::Component
    {
    public:
        using Note = ArpSequencer::Note;

        class Listener
        {
        public:
            virtual ~Listener() = default;
            virtual void patternEdited() = 0;
        };

        // What the roll is drawn with
        struct Look
        {
            juce::Colour background { 0xff101216 }, body { 0xff24262b }, text { 0xffe8eaee }, line { 0x30ffffff },
                         note { 0xff3d7bff }, accent { 0xffff9a2e };
            int accentVelocity = 100;       // a note at or above it is accented: drawn in the accent colour
            std::function<juce::Font (float)> font;
        };

        ArpPianoRoll();

        void setListener (Listener* newListener) { listener = newListener; }
        void setLook (const Look& newLook);
        void setAccentVelocity (int velocity);
        // Switches accent (A) or slide (S) on the selected notes: on when any of them is without it
        void toggleAccent();
        void toggleSlide();
        void setPattern (const std::vector<Note>& newNotes, int newLength, bool undoable);
        const std::vector<Note>& getNotes() const { return notes; }
        int getLength() const { return length; }
        void setLength (int newLength);
        void setScale (int tonicPitchClass, const juce::Array<int>& steps);
        void setPlayhead (float step);

        void zoomTime (float factor);
        void zoomPitch (float factor);
        void fitToPattern();
        void clearNotes();
        void undo();
        void redo();
        bool canUndo() const { return ! undoSteps.empty(); }
        bool canRedo() const { return ! redoSteps.empty(); }

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        bool keyPressed (const juce::KeyPress&) override;

    private:
        enum DragMode { kNone, kMove, kResize, kSelectBox, kLength, kVelocity };
        struct Snapshot
        {
            std::vector<Note> notes;
            int length;
        };

        void redraw();                      // the kept picture is made again and the whole roll repainted
        void paintStill (juce::Graphics&);
        juce::Font fontOf (float height) const;

        float keyWidth() const;
        float rulerHeight() const;
        float laneHeight() const;
        float gridBottom() const;
        bool inLane (juce::Point<float> point) const;
        int laneToVelocity (float y) const;
        void setVelocityAt (juce::Point<float> point);
        float stepWidth() const;
        float rowHeight() const;
        float stepToX (float step) const;
        float pitchToY (int pitch) const;
        float xToStep (float x) const;
        int yToPitch (float y) const;
        juce::Rectangle<float> noteBounds (const Note& note) const;
        int noteAt (juce::Point<float> point) const;
        bool onResizeEdge (int index, juce::Point<float> point) const;
        bool inScale (int pitch) const;

        void pushUndo();
        void edited();
        void clampView();
        void deleteSelected();
        void moveSelected (int steps, int semitones);
        void duplicateSelected();

        Listener* listener = nullptr;
        Look look;
        juce::Image still;
        bool stillValid = false;

        std::vector<Note> notes;
        std::vector<bool> selected;
        std::vector<Note> dragOrigin;
        std::vector<Note> clipboard;
        std::vector<Snapshot> undoSteps;
        std::vector<Snapshot> redoSteps;
        int length = 16;
        int lastNoteLength = 1;
        int lastVelocity = 100;

        float firstStep = 0.0f;
        float stepsVisible = 32.0f;
        float lowPitch = 48.0f;
        float rowsVisible = 30.0f;
        float playhead = -1.0f;

        int tonic = 0;
        bool scalePitches[12];

        DragMode dragMode = kNone;
        juce::Point<float> dragStart;
        juce::Rectangle<float> selectBox;
        int lengthOrigin = 16;
        bool dragChanged = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpPianoRoll)
    };
}
