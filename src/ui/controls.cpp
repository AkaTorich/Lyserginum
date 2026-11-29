#include "controls.h"

namespace lyserginum::ui
{
    namespace
    {
        constexpr float kDragPixels = 220.0f;       // a knob's whole turn, in pixels of the mouse's way
        constexpr float kPixelsPerStep = 7.0f;      // the mouse's way for one step of a number
        constexpr float kPixelsPerPosition = 22.0f; // the mouse's way from one position of a selector to the next
    }

    ParamControl::ParamControl (Panel& p, juce::AudioProcessorValueTreeState& state, const Part& part)
        : PartComponent (p, part), parameter (state.getParameter (paramId (part.param)))
    {
    }

    void ParamControl::sync()
    {
        const float value = parameter != nullptr ? parameter->getValue() : 0.0f;
        if (value != shown)
        {
            shown = value;
            repaint();
        }
    }

    int ParamControl::position() const
    {
        return parameter != nullptr ? juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue())) : 0;
    }

    void ParamControl::setNormalised (float value)
    {
        if (parameter == nullptr)
            return;
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, value));
        panel.touched (info.param);
        sync();
    }

    void ParamControl::setPosition (int position)
    {
        if (parameter == nullptr)
            return;
        const auto& p = lyserginum::info (info.param);
        const float value = juce::jlimit (p.minimum, p.maximum, (float) position);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        parameter->endChangeGesture();
        panel.touched (info.param);
        sync();
    }

    void ParamControl::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        const auto bounds = getLocalBounds().toFloat();
        const auto& art = panel.art();
        if (isKnob())
            art.drawKnob (g, bounds, info, juce::jmax (0.0f, shown));
        else if (info.kind == Kind::Selector)
            art.drawKnob (g, bounds, info, (float) position() / (float) juce::jmax (1, positionsOf (info) - 1));
        else if (info.kind == Kind::Lever)
            art.drawLever (g, bounds, info, position());
        else
            art.drawButton (g, bounds, info, position() > 0);
    }

    void ParamControl::mouseDown (const juce::MouseEvent& e)
    {
        if (parameter == nullptr || e.mods.isPopupMenu())
            return;
        if (isKnob())
        {
            dragging = true;
            dragStart = parameter->getValue();
            parameter->beginChangeGesture();
            panel.touched (info.param);
        }
        else if (info.kind == Kind::Toggle)
            setPosition (position() > 0 ? 0 : 1);
        else if (info.kind == Kind::Selector)
        {
            // turned by dragging, like a knob, from one position to the next
            turning = true;
            dragStart = (float) position();
        }
        else
        {
            // a lever: a click above the middle moves it up, below it down; two positions simply change over
            if (positionsOf (info) == 2)
                setPosition (1 - position());
            else
                setPosition (position() + (e.position.y < (float) getHeight() * 0.5f ? 1 : -1));
        }
    }

    void ParamControl::mouseDrag (const juce::MouseEvent& e)
    {
        if (turning)
        {
            const int wanted = juce::roundToInt (dragStart - (float) e.getDistanceFromDragStartY() / kPixelsPerPosition);
            const int limited = juce::jlimit (0, positionsOf (info) - 1, wanted);
            if (limited != position())
                setPosition (limited);
            return;
        }
        if (! dragging)
            return;
        const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
        setNormalised (dragStart - (float) e.getDistanceFromDragStartY() / kDragPixels * fine);
    }

    void ParamControl::mouseUp (const juce::MouseEvent&)
    {
        if (dragging && parameter != nullptr)
            parameter->endChangeGesture();
        dragging = false;
        turning = false;
    }

    void ParamControl::mouseDoubleClick (const juce::MouseEvent&)
    {
        if (parameter == nullptr || ! isKnob())
            return;
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
        parameter->endChangeGesture();
        panel.touched (info.param);
        sync();
    }

    void ParamControl::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        if (parameter == nullptr || wheel.deltaY == 0.0f)
            return;
        if (isKnob())
        {
            parameter->beginChangeGesture();
            setNormalised (parameter->getValue() + (wheel.deltaY > 0.0f ? 1.0f : -1.0f) * (e.mods.isShiftDown() ? 0.002f : 0.01f));
            parameter->endChangeGesture();
        }
        else if (info.kind == Kind::Lever || info.kind == Kind::Selector)
            setPosition (position() + (wheel.deltaY > 0.0f ? 1 : -1));
    }

    // ---- buttons and keys ----

    void PushButton::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawButton (g, getLocalBounds().toFloat(), info, down || latched);
    }

    void PushButton::mouseDown (const juce::MouseEvent& e)
    {
        if (latched)
        {
            // held by a right click: any click lets it go
            latched = false;
            repaint();
            if (onRelease)
                onRelease();
            return;
        }
        down = true;
        latched = e.mods.isPopupMenu();
        repaint();
        if (onClick)
            onClick();
    }

    void PushButton::mouseUp (const juce::MouseEvent&)
    {
        if (! down)
            return;
        down = false;
        repaint();
        if (! latched && onRelease)
            onRelease();
    }

    // ---- lamps ----

    void LampLight::set (bool on)
    {
        if (on != lit)
        {
            lit = on;
            repaint();
        }
    }

    void LampLight::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawLamp (g, getLocalBounds().toFloat(), info, lit);
    }

    // ---- steps ----

    void StepButton::set (int state, bool beyond)
    {
        if (state != shownState || beyond != shownBeyond)
        {
            shownState = state;
            shownBeyond = beyond;
            repaint();
        }
    }

    void StepButton::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawStep (g, getLocalBounds().toFloat(), info, shownState, shownBeyond);
    }

    void StepButton::mouseDown (const juce::MouseEvent&)
    {
        if (onClick)
            onClick();
    }

    // ---- the number's window ----

    void NumberWindow::set (int value)
    {
        if (value != shown)
        {
            shown = value;
            repaint();
        }
    }

    void NumberWindow::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawNumber (g, getLocalBounds().toFloat(), info, juce::String (shown));
    }

    void NumberWindow::mouseDown (const juce::MouseEvent&)
    {
        dragStart = shown;
    }

    void NumberWindow::mouseDrag (const juce::MouseEvent& e)
    {
        if (onChange)
            onChange (dragStart + juce::roundToInt (-(float) e.getDistanceFromDragStartY() / kPixelsPerStep));
    }

    void NumberWindow::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
    {
        if (onChange && wheel.deltaY != 0.0f)
            onChange (shown + (wheel.deltaY > 0.0f ? 1 : -1));
    }

    // ---- the display ----

    void Display::setLines (const juce::String& upper, const juce::String& lower)
    {
        if (upper != upperLine || lower != lowerLine)
        {
            upperLine = upper;
            lowerLine = lower;
            repaint();
        }
    }

    void Display::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawDisplay (g, getLocalBounds().toFloat(), upperLine, lowerLine);
    }

    void Display::mouseDown (const juce::MouseEvent&)
    {
        if (onClick)
            onClick();
    }
}
