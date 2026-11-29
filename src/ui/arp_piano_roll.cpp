/* Taken from Corpuscular (a synthesizer based on Vital by Matt Tytel, GPLv3):
 * src/interface/editor_sections/arp_piano_roll.cpp. Modified for Wanderer, 2026, and for Lyserginum, 2026: drawn with plain JUCE graphics
 * into a kept picture (no OpenGL), colours and font given by the ARP tab.
 *
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "arp_piano_roll.h"

#include <algorithm>
#include <cmath>

namespace lyserginum::ui
{
    namespace
    {
        constexpr int kRollMaxUndo = 64;
        constexpr float kRollMinStepsVisible = 4.0f;
        constexpr float kRollMaxStepsVisible = 512.0f;
        constexpr float kRollMinRowsVisible = 8.0f;
        constexpr float kRollMaxRowsVisible = 88.0f;
        constexpr float kRollResizeEdge = 7.0f;
        constexpr float kPlayheadWidth = 2.0f;
        const char* const kRollNoteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    }

    ArpPianoRoll::ArpPianoRoll()
    {
        std::fill (std::begin (scalePitches), std::end (scalePitches), true);
        setWantsKeyboardFocus (true);
        setOpaque (true);
    }

    void ArpPianoRoll::setLook (const Look& newLook)
    {
        look = newLook;
        redraw();
    }

    void ArpPianoRoll::setAccentVelocity (int velocity)
    {
        if (velocity != look.accentVelocity)
        {
            look.accentVelocity = velocity;
            redraw();
        }
    }

    void ArpPianoRoll::toggleAccent()
    {
        selected.resize (notes.size(), false);
        bool any = false, allAccented = true;
        for (size_t i = 0; i < notes.size(); ++i)
            if (selected[i])
            {
                any = true;
                allAccented = allAccented && notes[i].velocity >= look.accentVelocity;
            }
        if (! any)
            return;
        pushUndo();
        for (size_t i = 0; i < notes.size(); ++i)
            if (selected[i])
                notes[i].velocity = allAccented ? juce::jlimit (1, 127, look.accentVelocity - 12) : 127;
        edited();
    }

    void ArpPianoRoll::toggleSlide()
    {
        selected.resize (notes.size(), false);
        bool any = false, allSlide = true;
        for (size_t i = 0; i < notes.size(); ++i)
            if (selected[i])
            {
                any = true;
                allSlide = allSlide && notes[i].slide;
            }
        if (! any)
            return;
        pushUndo();
        for (size_t i = 0; i < notes.size(); ++i)
            if (selected[i])
                notes[i].slide = ! allSlide;
        edited();
    }

    juce::Font ArpPianoRoll::fontOf (float height) const
    {
        return look.font ? look.font (height) : juce::Font (juce::FontOptions (height));
    }

    void ArpPianoRoll::redraw()
    {
        stillValid = false;
        repaint();
    }

    void ArpPianoRoll::setPattern (const std::vector<Note>& newNotes, int newLength, bool undoable)
    {
        if (undoable)
            pushUndo();
        notes = newNotes;
        selected.assign (notes.size(), false);
        length = juce::jlimit (1, (int) ArpSequencer::kMaxSteps, newLength);
        clampView();
        redraw();
    }

    void ArpPianoRoll::setLength (int newLength)
    {
        newLength = juce::jlimit (1, (int) ArpSequencer::kMaxSteps, newLength);
        if (newLength == length)
            return;
        pushUndo();
        length = newLength;
        edited();
    }

    void ArpPianoRoll::setScale (int tonicPitchClass, const juce::Array<int>& steps)
    {
        tonic = ((tonicPitchClass % 12) + 12) % 12;
        std::fill (std::begin (scalePitches), std::end (scalePitches), steps.isEmpty());
        int pitch = 0;
        scalePitches[0] = true;
        for (int step : steps)
        {
            pitch += step;
            scalePitches[pitch % 12] = true;
        }
        redraw();
    }

    void ArpPianoRoll::setPlayhead (float step)
    {
        if (std::abs (step - playhead) < 0.01f)
            return;
        // only the strips the line leaves and enters are repainted
        auto strip = [this] (float at)
        {
            if (at < 0.0f)
                return;
            const int x = juce::roundToInt (stepToX (at));
            repaint (x - 2, 0, (int) kPlayheadWidth + 4, getHeight());
        };
        strip (playhead);
        playhead = step;
        strip (playhead);
    }

    // Geometry
    float ArpPianoRoll::keyWidth() const    { return std::max (30.0f, (float) getWidth() * 0.045f); }
    float ArpPianoRoll::rulerHeight() const { return std::max (14.0f, (float) getHeight() * 0.045f); }
    float ArpPianoRoll::stepWidth() const   { return ((float) getWidth() - keyWidth()) / stepsVisible; }
    float ArpPianoRoll::laneHeight() const  { return std::max (36.0f, (float) getHeight() * 0.17f); }
    float ArpPianoRoll::gridBottom() const  { return (float) getHeight() - laneHeight(); }
    float ArpPianoRoll::rowHeight() const   { return (gridBottom() - rulerHeight()) / rowsVisible; }
    float ArpPianoRoll::stepToX (float step) const { return keyWidth() + (step - firstStep) * stepWidth(); }

    float ArpPianoRoll::pitchToY (int pitch) const
    {
        return rulerHeight() + (lowPitch + rowsVisible - 1.0f - (float) pitch) * rowHeight();
    }

    float ArpPianoRoll::xToStep (float x) const { return firstStep + (x - keyWidth()) / stepWidth(); }

    int ArpPianoRoll::yToPitch (float y) const
    {
        return (int) std::floor (lowPitch + rowsVisible - (y - rulerHeight()) / rowHeight());
    }

    juce::Rectangle<float> ArpPianoRoll::noteBounds (const Note& note) const
    {
        return { stepToX ((float) note.start), pitchToY (note.midi), (float) note.length * stepWidth(), rowHeight() };
    }

    int ArpPianoRoll::noteAt (juce::Point<float> point) const
    {
        for (int i = (int) notes.size() - 1; i >= 0; --i)
            if (noteBounds (notes[(size_t) i]).contains (point))
                return i;
        return -1;
    }

    bool ArpPianoRoll::onResizeEdge (int index, juce::Point<float> point) const
    {
        if (index < 0)
            return false;
        const auto bounds = noteBounds (notes[(size_t) index]);
        const float edge = std::min (kRollResizeEdge, bounds.getWidth() * 0.35f);
        return point.x >= bounds.getRight() - edge;
    }

    bool ArpPianoRoll::inLane (juce::Point<float> point) const
    {
        return point.y >= gridBottom() && point.x >= keyWidth();
    }

    // The lane's top is 127, its bottom 1, with a little room at both edges
    int ArpPianoRoll::laneToVelocity (float y) const
    {
        const float top = gridBottom() + 4.0f;
        const float bottom = (float) getHeight() - 3.0f;
        const float share = (bottom - y) / std::max (1.0f, bottom - top);
        return juce::jlimit (1, 127, juce::roundToInt (1.0f + share * 126.0f));
    }

    // Sets the strength of the notes whose bars are under the mouse
    void ArpPianoRoll::setVelocityAt (juce::Point<float> point)
    {
        const float step = xToStep (point.x);
        const float slack = std::max (0.5f, 4.0f / stepWidth());
        std::vector<int> under;
        bool anySelected = false;
        for (int i = 0; i < (int) notes.size(); ++i)
        {
            const float start = (float) notes[(size_t) i].start;
            if (step >= start - slack && step < start + std::max (1.0f, slack))
            {
                under.push_back (i);
                anySelected = anySelected || (i < (int) selected.size() && selected[(size_t) i]);
            }
        }

        const int velocity = laneToVelocity (point.y);
        bool changed = false;
        for (int i : under)
        {
            if (anySelected && ! selected[(size_t) i])
                continue;
            if (notes[(size_t) i].velocity != velocity)
            {
                notes[(size_t) i].velocity = velocity;
                changed = true;
            }
        }
        if (! under.empty())
            lastVelocity = velocity;
        if (changed)
        {
            dragChanged = true;
            edited();
        }
    }

    bool ArpPianoRoll::inScale (int pitch) const
    {
        return scalePitches[((pitch - tonic) % 12 + 12) % 12];
    }

    void ArpPianoRoll::clampView()
    {
        stepsVisible = juce::jlimit (kRollMinStepsVisible, kRollMaxStepsVisible, stepsVisible);
        rowsVisible = juce::jlimit (kRollMinRowsVisible, kRollMaxRowsVisible, rowsVisible);
        firstStep = juce::jlimit (0.0f, std::max (0.0f, (float) ArpSequencer::kMaxSteps - stepsVisible), firstStep);
        lowPitch = juce::jlimit (0.0f, 128.0f - rowsVisible, lowPitch);
    }

    void ArpPianoRoll::zoomTime (float factor)
    {
        const float centre = firstStep + stepsVisible * 0.5f;
        stepsVisible *= factor;
        clampView();
        firstStep = centre - stepsVisible * 0.5f;
        clampView();
        redraw();
    }

    void ArpPianoRoll::zoomPitch (float factor)
    {
        const float centre = lowPitch + rowsVisible * 0.5f;
        rowsVisible *= factor;
        clampView();
        lowPitch = centre - rowsVisible * 0.5f;
        clampView();
        redraw();
    }

    // Shows the whole pattern and all its notes with a little room around them
    void ArpPianoRoll::fitToPattern()
    {
        firstStep = 0.0f;
        stepsVisible = (float) std::max (16, length);
        int low = 127, high = 0;
        for (const Note& note : notes)
        {
            low = std::min (low, note.midi);
            high = std::max (high, note.midi);
        }
        if (notes.empty())
        {
            low = 48;
            high = 72;
        }
        rowsVisible = (float) std::max (18, high - low + 7);
        lowPitch = (float) (low - 3);
        clampView();
        redraw();
    }

    // Editing
    void ArpPianoRoll::pushUndo()
    {
        undoSteps.push_back ({ notes, length });
        if ((int) undoSteps.size() > kRollMaxUndo)
            undoSteps.erase (undoSteps.begin());
        redoSteps.clear();
    }

    void ArpPianoRoll::edited()
    {
        selected.resize (notes.size(), false);
        redraw();
        if (listener != nullptr)
            listener->patternEdited();
    }

    void ArpPianoRoll::undo()
    {
        if (undoSteps.empty())
            return;
        redoSteps.push_back ({ notes, length });
        notes = undoSteps.back().notes;
        length = undoSteps.back().length;
        undoSteps.pop_back();
        selected.assign (notes.size(), false);
        edited();
    }

    void ArpPianoRoll::redo()
    {
        if (redoSteps.empty())
            return;
        undoSteps.push_back ({ notes, length });
        notes = redoSteps.back().notes;
        length = redoSteps.back().length;
        redoSteps.pop_back();
        selected.assign (notes.size(), false);
        edited();
    }

    void ArpPianoRoll::clearNotes()
    {
        if (notes.empty())
            return;
        pushUndo();
        notes.clear();
        selected.clear();
        edited();
    }

    void ArpPianoRoll::deleteSelected()
    {
        std::vector<Note> kept;
        for (size_t i = 0; i < notes.size(); ++i)
            if (! selected[i])
                kept.push_back (notes[i]);
        if (kept.size() == notes.size())
            return;
        pushUndo();
        notes = kept;
        selected.assign (notes.size(), false);
        edited();
    }

    void ArpPianoRoll::moveSelected (int steps, int semitones)
    {
        bool any = false;
        for (size_t i = 0; i < notes.size(); ++i)
            any = any || selected[i];
        if (! any)
            return;
        pushUndo();
        for (size_t i = 0; i < notes.size(); ++i)
        {
            if (! selected[i])
                continue;
            notes[i].start = juce::jlimit (0, ArpSequencer::kMaxSteps - 1, notes[i].start + steps);
            notes[i].midi = juce::jlimit (0, 127, notes[i].midi + semitones);
        }
        edited();
    }

    void ArpPianoRoll::duplicateSelected()
    {
        int first = ArpSequencer::kMaxSteps, last = 0;
        std::vector<Note> copies;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            if (selected[i])
            {
                first = std::min (first, notes[i].start);
                last = std::max (last, notes[i].start + notes[i].length);
                copies.push_back (notes[i]);
            }
        }
        if (copies.empty())
            return;
        pushUndo();
        const int shift = last - first;
        selected.assign (notes.size(), false);
        for (Note copy : copies)
        {
            copy.start += shift;
            if (copy.start >= ArpSequencer::kMaxSteps)
                continue;
            notes.push_back (copy);
            selected.push_back (true);
        }
        edited();
    }

    // Mouse
    void ArpPianoRoll::mouseDown (const juce::MouseEvent& e)
    {
        grabKeyboardFocus();
        const auto point = e.position;
        dragStart = point;
        dragChanged = false;
        dragMode = kNone;
        selected.resize (notes.size(), false);

        // Ruler: clicking or dragging in it moves the pattern end
        if (point.y < rulerHeight())
        {
            pushUndo();
            dragMode = kLength;
            lengthOrigin = length;
            mouseDrag (e);
            return;
        }
        if (point.x < keyWidth())
            return;

        if (inLane (point))
        {
            pushUndo();
            dragMode = kVelocity;
            setVelocityAt (point);
            return;
        }

        const int index = noteAt (point);
        if (e.mods.isPopupMenu())
        {
            if (index >= 0)
            {
                pushUndo();
                notes.erase (notes.begin() + index);
                selected.erase (selected.begin() + index);
                edited();
            }
            return;
        }

        if (index >= 0 && e.mods.isAltDown())
        {
            // Alt + click: the note slides into the next one, or stops sliding
            pushUndo();
            notes[(size_t) index].slide = ! notes[(size_t) index].slide;
            edited();
            return;
        }

        if (index >= 0)
        {
            if (e.mods.isShiftDown())
                selected[(size_t) index] = ! selected[(size_t) index];
            else if (! selected[(size_t) index])
                selected.assign (notes.size(), false);
            selected[(size_t) index] = true;
            pushUndo();
            dragMode = onResizeEdge (index, point) ? kResize : kMove;
            dragOrigin = notes;
            lastNoteLength = notes[(size_t) index].length;
            lastVelocity = notes[(size_t) index].velocity;
            redraw();
            return;
        }

        if (e.mods.isShiftDown())
        {
            dragMode = kSelectBox;
            selectBox = juce::Rectangle<float> (point, point);
            return;
        }

        // Empty cell: a new note of the last used length, dragging places it
        pushUndo();
        Note note;
        note.start = juce::jlimit (0, ArpSequencer::kMaxSteps - 1, (int) std::floor (xToStep (point.x)));
        note.midi = juce::jlimit (0, 127, yToPitch (point.y));
        note.length = lastNoteLength;
        note.velocity = lastVelocity;
        notes.push_back (note);
        selected.assign (notes.size(), false);
        selected.back() = true;
        dragMode = kMove;
        dragOrigin = notes;
        dragChanged = true;
        edited();
    }

    void ArpPianoRoll::mouseDrag (const juce::MouseEvent& e)
    {
        const auto point = e.position;

        if (dragMode == kLength)
        {
            const int newLength = juce::jlimit (1, (int) ArpSequencer::kMaxSteps, (int) std::round (xToStep (point.x)));
            if (newLength != length)
            {
                length = newLength;
                edited();
            }
            return;
        }

        if (dragMode == kVelocity)
        {
            setVelocityAt ({ point.x, juce::jlimit (gridBottom(), (float) getHeight(), point.y) });
            return;
        }

        if (dragMode == kSelectBox)
        {
            selectBox = juce::Rectangle<float> (dragStart, point);
            for (size_t i = 0; i < notes.size(); ++i)
                selected[i] = (e.mods.isCtrlDown() && selected[i]) || selectBox.intersects (noteBounds (notes[i]));
            redraw();
            return;
        }

        if (dragMode != kMove && dragMode != kResize)
            return;

        const int steps = (int) std::round ((point.x - dragStart.x) / stepWidth());
        const int semitones = (int) std::round (-(point.y - dragStart.y) / rowHeight());
        bool changed = false;
        for (size_t i = 0; i < notes.size() && i < dragOrigin.size(); ++i)
        {
            if (! selected[i])
                continue;
            Note note = dragOrigin[i];
            if (dragMode == kMove)
            {
                note.start = juce::jlimit (0, ArpSequencer::kMaxSteps - 1, note.start + steps);
                note.midi = juce::jlimit (0, 127, note.midi + semitones);
            }
            else
            {
                note.length = juce::jlimit (1, (int) ArpSequencer::kMaxSteps, note.length + steps);
                lastNoteLength = note.length;
            }
            if (note.start != notes[i].start || note.midi != notes[i].midi || note.length != notes[i].length)
            {
                notes[i] = note;
                changed = true;
            }
        }
        if (changed)
        {
            dragChanged = true;
            edited();
        }
    }

    void ArpPianoRoll::mouseUp (const juce::MouseEvent&)
    {
        // A click on a note that moved nothing leaves no undo step behind
        if ((dragMode == kMove || dragMode == kResize || dragMode == kVelocity) && ! dragChanged && ! undoSteps.empty())
            undoSteps.pop_back();
        if (dragMode == kLength && length == lengthOrigin && ! undoSteps.empty())
            undoSteps.pop_back();
        dragMode = kNone;
        selectBox = {};
        redraw();
    }

    void ArpPianoRoll::mouseDoubleClick (const juce::MouseEvent& e)
    {
        if (inLane (e.position))
            return;
        const int index = noteAt (e.position);
        if (index < 0 || e.mods.isShiftDown())
            return;
        pushUndo();
        notes.erase (notes.begin() + index);
        selected.erase (selected.begin() + index);
        edited();
    }

    void ArpPianoRoll::mouseMove (const juce::MouseEvent& e)
    {
        const int index = inLane (e.position) ? -1 : noteAt (e.position);
        if (inLane (e.position))
            setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        else if (e.position.y < rulerHeight())
            setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
        else if (onResizeEdge (index, e.position))
            setMouseCursor (juce::MouseCursor::RightEdgeResizeCursor);
        else if (index >= 0)
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        else
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void ArpPianoRoll::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        const float delta = wheel.deltaY != 0.0f ? wheel.deltaY : wheel.deltaX;
        if (e.mods.isCtrlDown() || e.mods.isCommandDown())
        {
            // Zoom time around the mouse
            const float anchor = xToStep (e.position.x);
            stepsVisible *= delta > 0.0f ? 0.8f : 1.25f;
            clampView();
            firstStep = anchor - (e.position.x - keyWidth()) / stepWidth();
            clampView();
        }
        else if (e.mods.isAltDown())
        {
            const float anchor = lowPitch + rowsVisible - (e.position.y - rulerHeight()) / rowHeight();
            rowsVisible *= delta > 0.0f ? 0.8f : 1.25f;
            clampView();
            lowPitch = anchor - rowsVisible + (e.position.y - rulerHeight()) / rowHeight();
            clampView();
        }
        else if (e.mods.isShiftDown() || wheel.deltaX != 0.0f)
            firstStep -= delta * stepsVisible * 0.25f;
        else
            lowPitch += delta * rowsVisible * 0.25f;
        clampView();
        redraw();
    }

    bool ArpPianoRoll::keyPressed (const juce::KeyPress& key)
    {
        const bool command = key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown();
        const bool shift = key.getModifiers().isShiftDown();
        const int code = key.getKeyCode();

        if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
        {
            deleteSelected();
            return true;
        }
        if (! command && (code == 'A' || code == 'a'))
        {
            toggleAccent();
            return true;
        }
        if (! command && (code == 'S' || code == 's'))
        {
            toggleSlide();
            return true;
        }
        if (command && (code == 'Z' || code == 'z'))
        {
            shift ? redo() : undo();
            return true;
        }
        if (command && (code == 'Y' || code == 'y'))
        {
            redo();
            return true;
        }
        if (command && (code == 'A' || code == 'a'))
        {
            selected.assign (notes.size(), true);
            redraw();
            return true;
        }
        if (command && (code == 'C' || code == 'c'))
        {
            clipboard.clear();
            for (size_t i = 0; i < notes.size(); ++i)
                if (selected[i])
                    clipboard.push_back (notes[i]);
            return true;
        }
        if (command && (code == 'V' || code == 'v'))
        {
            if (clipboard.empty())
                return true;
            // Pastes at the playhead if it runs, otherwise right after the copied notes
            int first = ArpSequencer::kMaxSteps, last = 0;
            for (const Note& note : clipboard)
            {
                first = std::min (first, note.start);
                last = std::max (last, note.start + note.length);
            }
            const int target = playhead >= 0.0f ? (int) playhead : last;
            pushUndo();
            selected.assign (notes.size(), false);
            for (Note note : clipboard)
            {
                note.start = note.start - first + target;
                if (note.start < ArpSequencer::kMaxSteps)
                {
                    notes.push_back (note);
                    selected.push_back (true);
                }
            }
            edited();
            return true;
        }
        if (command && (code == 'D' || code == 'd'))
        {
            duplicateSelected();
            return true;
        }
        if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
        {
            moveSelected (0, (code == juce::KeyPress::upKey ? 1 : -1) * (shift ? 12 : 1));
            return true;
        }
        if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
        {
            moveSelected ((code == juce::KeyPress::rightKey ? 1 : -1) * (shift ? 16 : 1), 0);
            return true;
        }
        return false;
    }

    void ArpPianoRoll::resized()
    {
        clampView();
        redraw();
    }

    void ArpPianoRoll::paint (juce::Graphics& g)
    {
        if (getWidth() <= 0 || getHeight() <= 0)
            return;

        // the kept picture, in the screen's own pixels
        const float pixels = (float) juce::Component::getApproximateScaleFactorForComponent (this);
        const int w = juce::jmax (1, juce::roundToInt ((float) getWidth() * pixels));
        const int h = juce::jmax (1, juce::roundToInt ((float) getHeight() * pixels));
        if (! stillValid || ! still.isValid() || still.getWidth() != w || still.getHeight() != h)
        {
            still = juce::Image (juce::Image::RGB, w, h, false);
            juce::Graphics picture (still);
            picture.addTransform (juce::AffineTransform::scale ((float) w / (float) getWidth(), (float) h / (float) getHeight()));
            paintStill (picture);
            stillValid = true;
        }
        g.drawImage (still, getLocalBounds().toFloat());

        if (! selectBox.isEmpty())
        {
            g.setColour (look.text.withAlpha (0.15f));
            g.fillRect (selectBox);
            g.setColour (look.text.withAlpha (0.7f));
            g.drawRect (selectBox, 1.0f);
        }

        // the running line
        if (playhead >= 0.0f)
        {
            const float x = stepToX (playhead);
            if (x >= keyWidth() && x <= (float) getWidth())
            {
                g.setColour (look.text.withAlpha (0.85f));
                g.fillRect (x, rulerHeight(), kPlayheadWidth, gridBottom() - rulerHeight());
            }
        }
    }

    void ArpPianoRoll::paintStill (juce::Graphics& g)
    {
        const juce::Colour background = look.background, body = look.body, text = look.text, line = look.line,
                           noteColour = look.note;

        const float width = (float) getWidth();
        const float fullHeight = (float) getHeight();
        const float height = gridBottom();
        const float keys = keyWidth();
        const float ruler = rulerHeight();
        const float step = stepWidth();
        const float row = rowHeight();

        g.setColour (background);
        g.fillRect (0.0f, 0.0f, width, fullHeight);

        // Rows: scale notes lighter, the tonic row marked
        const int topPitch = (int) std::ceil (lowPitch + rowsVisible);
        for (int pitch = (int) std::floor (lowPitch); pitch <= topPitch; ++pitch)
        {
            const float y = pitchToY (pitch);
            if (y > height || y + row < ruler)
                continue;
            if (inScale (pitch))
            {
                g.setColour (line.withMultipliedAlpha (((pitch - tonic) % 12 + 12) % 12 == 0 ? 0.9f : 0.45f));
                g.fillRect (keys, y, width - keys, row);
            }
            g.setColour (line.withMultipliedAlpha (0.35f));
            g.fillRect (keys, y + row - 1.0f, width - keys, 1.0f);
        }

        // Columns: steps, beats and bars; past the pattern end the grid goes dark
        const int first = (int) std::floor (firstStep);
        const int last = (int) std::ceil (firstStep + stepsVisible);
        const bool thin = step < 6.0f;
        for (int s = first; s <= last; ++s)
        {
            const float x = stepToX ((float) s);
            if (x < keys)
                continue;
            const float alpha = s % 16 == 0 ? 1.0f : (s % 4 == 0 ? 0.6f : (thin ? 0.0f : 0.25f));
            if (alpha > 0.0f)
            {
                g.setColour (line.withMultipliedAlpha (alpha));
                g.fillRect (x, ruler, s % 16 == 0 ? 2.0f : 1.0f, height - ruler);
            }
        }
        const float endX = stepToX ((float) length);
        if (endX < width)
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (std::max (keys, endX), ruler, width - std::max (keys, endX), height - ruler);
        }

        // Notes
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (juce::Rectangle<float> (keys, ruler, width - keys, height - ruler).toNearestInt());
            for (size_t i = 0; i < notes.size(); ++i)
            {
                const auto bounds = noteBounds (notes[i]).reduced (1.0f, 1.0f);
                if (bounds.getRight() < keys || bounds.getX() > width || bounds.getBottom() < ruler || bounds.getY() > height)
                    continue;
                const bool isSelected = i < selected.size() && selected[i];
                const bool pastEnd = notes[i].start >= length;
                // an accented note (at or above the accent velocity) has the accent's colour
                const juce::Colour base = notes[i].velocity >= look.accentVelocity ? look.accent : noteColour;
                const juce::Colour fill = pastEnd ? base.withMultipliedAlpha (0.3f)
                                                  : base.withMultipliedAlpha (0.55f + (float) notes[i].velocity / 290.0f);
                if (notes[i].slide)
                {
                    // a sliding note: a tail from its end towards the next step
                    juce::Path tail;
                    const float reach = std::min (step * 0.8f, 18.0f);
                    tail.addTriangle (bounds.getRight() - 1.0f, bounds.getY(), bounds.getRight() - 1.0f, bounds.getBottom(),
                                      bounds.getRight() + reach, bounds.getCentreY());
                    g.setColour (isSelected ? fill.brighter (0.5f) : fill);
                    g.fillPath (tail);
                }
                g.setColour (isSelected ? fill.brighter (0.5f) : fill);
                g.fillRoundedRectangle (bounds, std::min (3.0f, bounds.getHeight() * 0.3f));
                g.setColour (isSelected ? text : fill.darker (0.6f));
                g.drawRoundedRectangle (bounds, std::min (3.0f, bounds.getHeight() * 0.3f), isSelected ? 1.5f : 1.0f);
            }
        }

        // Keys column
        g.setColour (body);
        g.fillRect (0.0f, ruler, keys, height - ruler);
        g.setFont (fontOf (std::min (row * 0.9f, 13.0f)));
        for (int pitch = (int) std::floor (lowPitch); pitch <= topPitch; ++pitch)
        {
            const float y = pitchToY (pitch);
            if (y > height || y + row < ruler)
                continue;
            const int pitchClass = pitch % 12;
            const bool black = pitchClass == 1 || pitchClass == 3 || pitchClass == 6 || pitchClass == 8 || pitchClass == 10;
            g.setColour (black ? background.darker (0.3f) : text.withAlpha (0.18f));
            g.fillRect (0.0f, y + 0.5f, keys * (black ? 0.6f : 1.0f), row - 1.0f);
            if (pitchClass == 0 || (row >= 11.0f && inScale (pitch)))
            {
                g.setColour (text.withAlpha (pitchClass == 0 ? 1.0f : 0.6f));
                g.drawText (juce::String (kRollNoteNames[pitchClass]) + juce::String (pitch / 12 - 1),
                            juce::Rectangle<float> (2.0f, y, keys - 4.0f, row), juce::Justification::centredRight, false);
            }
        }

        // VELOCITY lane: a bar per note, a faint line at 100
        {
            const float laneTop = height;
            g.setColour (background.darker (0.25f));
            g.fillRect (keys, laneTop, width - keys, fullHeight - laneTop);
            for (int s = first; s <= last; ++s)
            {
                const float x = stepToX ((float) s);
                if (x < keys || s % (thin ? 16 : 4) != 0)
                    continue;
                g.setColour (line.withMultipliedAlpha (s % 16 == 0 ? 0.8f : 0.3f));
                g.fillRect (x, laneTop, s % 16 == 0 ? 2.0f : 1.0f, fullHeight - laneTop);
            }
            const float barTop = laneTop + 4.0f;
            const float barBottom = fullHeight - 3.0f;
            g.setColour (line.withMultipliedAlpha (0.35f));
            // the accent velocity: a bar reaching this line is an accented note
            g.fillRect (keys, barBottom - (barBottom - barTop) * (float) (look.accentVelocity - 1) / 126.0f, width - keys, 1.0f);
            const float barWidth = juce::jlimit (3.0f, 10.0f, step * 0.45f);
            for (size_t i = 0; i < notes.size(); ++i)
            {
                const float x = stepToX ((float) notes[i].start) + 1.0f;
                if (x < keys || x > width)
                    continue;
                const bool isSelected = i < selected.size() && selected[i];
                const bool pastEnd = notes[i].start >= length;
                const float top = barBottom - (barBottom - barTop) * (float) (notes[i].velocity - 1) / 126.0f;
                const juce::Colour base = notes[i].velocity >= look.accentVelocity ? look.accent : noteColour;
                const juce::Colour fill = pastEnd ? base.withMultipliedAlpha (0.3f) : base.withMultipliedAlpha (0.85f);
                g.setColour (isSelected ? fill.brighter (0.5f) : fill);
                g.fillRect (x, top, barWidth, barBottom - top);
                g.fillEllipse (x + barWidth * 0.5f - 3.0f, top - 3.0f, 6.0f, 6.0f);
            }
            if (endX < width)
            {
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillRect (std::max (keys, endX), laneTop, width - std::max (keys, endX), fullHeight - laneTop);
            }
            g.setColour (body);
            g.fillRect (0.0f, laneTop, keys, fullHeight - laneTop);
            g.setColour (text.withAlpha (0.75f));
            g.setFont (fontOf (std::min (12.0f, keys * 0.34f)));
            g.drawText ("VEL", juce::Rectangle<float> (0.0f, laneTop, keys - 4.0f, fullHeight - laneTop),
                        juce::Justification::centredRight, false);
            g.setColour (line);
            g.fillRect (0.0f, laneTop, width, 1.0f);
        }

        // Ruler: bar numbers and the pattern end marker
        g.setColour (body);
        g.fillRect (0.0f, 0.0f, width, ruler);
        g.setFont (fontOf (ruler * 0.72f));
        for (int bar = first / 16; bar * 16 <= last; ++bar)
        {
            const float x = stepToX ((float) bar * 16.0f);
            if (x < keys || x > width)
                continue;
            g.setColour (text.withAlpha (0.8f));
            g.drawText (juce::String (bar + 1), juce::Rectangle<float> (x + 3.0f, 0.0f, 40.0f, ruler),
                        juce::Justification::centredLeft, false);
        }
        if (endX >= keys && endX <= width)
        {
            g.setColour (noteColour);
            juce::Path marker;
            marker.addTriangle (endX - ruler * 0.45f, 0.0f, endX, ruler, endX, 0.0f);
            g.fillPath (marker);
            g.fillRect (endX - 1.0f, 0.0f, 2.0f, fullHeight);
        }
        g.setColour (line);
        g.fillRect (0.0f, ruler - 1.0f, width, 1.0f);
    }
}
