#include "art.h"

#include <map>

#if __has_include (<LyserginumFonts.h>)
 #include <LyserginumFonts.h>
 #define LYSERGINUM_HAS_FONTS 1
#endif

namespace lyserginum::ui
{
    namespace
    {
        constexpr float kPi = 3.14159265f;
        const juce::Colour kSilver (0xffd0d2d4), kSilverLow (0xffb6b8bb), kPrint (0xff16181a), kLowerPlate (0xff26282b),
                           kLowerPrint (0xffd6d8da), kWell (0xff0e0f10), kRed (0xffff3b30), kKeyPale (0xffe2e3e4),
                           kKeyDark (0xff2c2d30);

        void fitted (juce::Graphics& g, const juce::Image& image, Place bounds)
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);                        // a picture is drawn as strongly as the last colour set
            g.drawImage (image, bounds);
        }

        bool onLowerPlate (const Part& part)            { return kLower.contains (part.place.getCentre()); }
    }

    Art::Art()
    {
       #if LYSERGINUM_HAS_FONTS
        panelFace = juce::Typeface::createSystemTypefaceFor (lyserginumfonts::LyserginumPanel_ttf, (size_t) lyserginumfonts::LyserginumPanel_ttfSize);
        displayFace = juce::Typeface::createSystemTypefaceFor (lyserginumfonts::Afterglow_ttf, (size_t) lyserginumfonts::Afterglow_ttfSize);
       #endif
    }

    juce::Font Art::panelFont (float height) const
    {
        if (panelFace != nullptr)
            return juce::Font (juce::FontOptions (panelFace).withHeight (height));
        return juce::Font (juce::FontOptions (height, juce::Font::bold));
    }

    juce::Font Art::displayFont (float height) const
    {
        if (displayFace != nullptr)
            return juce::Font (juce::FontOptions (displayFace).withHeight (height));
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height, juce::Font::bold));
    }

    // ---- places ----

    Place Art::place (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                if (look->placed)
                    return look->place;
        return part.place;
    }

    bool Art::hidden (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                return look->hidden;
        return false;
    }

    float Art::sweep (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                if (look->hasSweep)
                    return look->sweep;
        return part.kind == Kind::Selector ? selectorSweep (part) : kSweepDegrees;
    }

    float Art::selectorSweep (const Part& part)
    {
        // MODE's four positions stand wide apart, so their long names have room; the seven tracks 30 degrees apart
        const int positions = positionsOf (part);
        return positions == 4 ? 270.0f : 30.0f * (float) juce::jmax (1, positions - 1);
    }

    // ---- the still picture ----

    juce::Image Art::backdrop (float pixels) const
    {
        juce::Image image (juce::Image::RGB, juce::jmax (1, juce::roundToInt (width() * pixels)),
                           juce::jmax (1, juce::roundToInt (height() * pixels)), true, juce::SoftwareImageType());
        juce::Graphics g (image);
        if (current != nullptr && current->panel.isValid())
        {
            g.fillAll (juce::Colours::black);
            fitted (g, current->panel, image.getBounds().toFloat());
            return image;
        }
        g.addTransform (juce::AffineTransform::scale (pixels));
        drawPlate (g);
        return image;
    }

    void Art::drawPlate (juce::Graphics& g) const
    {
        const Place all (0.0f, 0.0f, (float) kWidth, (float) kHeight);
        // the brushed silver plate
        g.setGradientFill (juce::ColourGradient (kSilver, 0.0f, 0.0f, kSilverLow, 0.0f, (float) kHeight, false));
        g.fillRect (all);
        for (int line = 0; line < kHeight; ++line)
        {
            const int grain = (line * 7919) % 5;
            g.setColour (grain < 2 ? juce::Colours::white.withAlpha (0.05f) : juce::Colours::black.withAlpha (0.012f * (float) grain));
            g.fillRect (0.0f, (float) line, (float) kWidth, 1.0f);
        }
        g.setColour (kPrint.withAlpha (0.55f));
        g.drawRect (all.reduced (0.5f), 1.0f);
        // the rules that part the panel, as on the instrument
        g.setColour (kPrint);
        g.fillRect (22.0f, 126.0f, 1256.0f, 1.6f);

        // the lower plate with the keys
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (kLower.translated (0.0f, 1.5f), 7.0f);
        g.setGradientFill (juce::ColourGradient (kLowerPlate.brighter (0.08f), 0.0f, kLower.getY(), kLowerPlate.darker (0.2f), 0.0f, kLower.getBottom(), false));
        g.fillRoundedRectangle (kLower, 7.0f);
        g.setColour (kWell);
        g.drawRoundedRectangle (kLower, 7.0f, 1.2f);
        g.setColour (kLowerPrint.withAlpha (0.35f));
        g.drawRoundedRectangle (Place (288.0f, 346.0f, 572.0f, 204.0f), 4.0f, 1.0f);       // round the notes
        g.drawRoundedRectangle (Place (858.0f, 346.0f, 284.0f, 204.0f), 4.0f, 1.0f);       // round the step's keys

        // the name
        g.setColour (kPrint);
        g.setFont (panelFont (38.0f).withExtraKerningFactor (0.12f));
        g.drawText ("LYSERGINUM", kLogo, juce::Justification::centredLeft, false);

        auto caption = [&] (const juce::String& text, float x, float y, float height, juce::Colour colour,
                            juce::Justification side = juce::Justification::centred)
        {
            g.setColour (colour);
            g.setFont (panelFont (height).withExtraKerningFactor (0.06f));
            const Place area = side == juce::Justification::centredLeft ? Place (x, y - height * 0.6f, 160.0f, height * 1.2f)
                                                                        : Place (x - 80.0f, y - height * 0.6f, 160.0f, height * 1.2f);
            g.drawText (text, area, side, false);
        };
        auto ticks = [&] (juce::Point<float> centre, float radius, float length, juce::Colour colour)
        {
            g.setColour (colour);
            for (int tick = 0; tick <= 10; ++tick)
            {
                const float angle = (((float) tick / 10.0f) - 0.5f) * kSweepDegrees * kPi / 180.0f;
                g.drawLine (centre.x + std::sin (angle) * radius, centre.y - std::cos (angle) * radius,
                            centre.x + std::sin (angle) * (radius + length), centre.y - std::cos (angle) * (radius + length), 1.3f);
            }
        };

        for (const auto& part : parts())
        {
            const Place at = part.place;
            const auto centre = at.getCentre();
            const juce::Colour print = onLowerPlate (part) ? kLowerPrint : kPrint;
            switch (part.kind)
            {
                case Kind::Knob:
                    caption (part.label, centre.x, at.getY() - 20.0f, 10.0f, print);
                    ticks (centre, at.getWidth() * 0.5f + 3.0f, 4.0f, print.withAlpha (0.8f));
                    break;
                case Kind::BigKnob:
                    caption (part.label, centre.x, at.getY() - 24.0f, 12.0f, print);
                    ticks (centre, at.getWidth() * 0.5f + 5.0f, 7.0f, print);
                    break;
                case Kind::Lever:
                {
                    // the positions' names beside the lever, the lowest at the bottom
                    const auto names = choicesOf (part.param);
                    const int positions = names.size();
                    for (int p = 0; p < positions; ++p)
                    {
                        const float y = at.getBottom() - 7.0f - (at.getHeight() - 14.0f) * (float) p / (float) juce::jmax (1, positions - 1);
                        caption (names[p].toUpperCase(), at.getRight() + 5.0f, y, 7.5f, print.withAlpha (0.85f), juce::Justification::centredLeft);
                    }
                    if (part.label.isNotEmpty())
                        caption (part.label, centre.x + 10.0f, part.param == kWave ? at.getY() - 12.0f : at.getBottom() + 13.0f, 8.5f, print);
                    break;
                }
                case Kind::Selector:
                {
                    // the positions round it, its name over it
                    const auto names = choicesOf (part.param);
                    const int positions = names.size();
                    const float sweepAll = selectorSweep (part), radius = at.getWidth() * 0.5f;
                    caption (part.label, centre.x, at.getY() - 52.0f, 10.0f, print);
                    g.setColour (print);
                    for (int p = 0; p < positions; ++p)
                    {
                        const float a = (((float) p / (float) juce::jmax (1, positions - 1)) - 0.5f) * sweepAll * kPi / 180.0f;
                        g.drawLine (centre.x + std::sin (a) * (radius + 2.0f), centre.y - std::cos (a) * (radius + 2.0f),
                                    centre.x + std::sin (a) * (radius + 7.0f), centre.y - std::cos (a) * (radius + 7.0f), 1.3f);
                        const float out = part.param == kTrack ? 16.0f : 22.0f;
                        const auto at2 = centre.translated (std::sin (a) * (radius + out), -std::cos (a) * (radius + out));
                        caption (names[p].toUpperCase(), at2.x, at2.y, part.param == kTrack ? 9.0f : 7.0f, print);
                    }
                    if (part.param == kTrack)
                    {
                        // the pattern groups the tracks use: I (1, 2), II (3, 4), III (5, 6), IV (7)
                        const char* const groups[4] = { "I", "II", "III", "IV" };
                        const float middles[4] = { 0.5f, 2.5f, 4.5f, 6.0f };
                        for (int i = 0; i < 4; ++i)
                        {
                            const float a = ((middles[i] / 6.0f) - 0.5f) * sweepAll * kPi / 180.0f;
                            const auto at2 = centre.translated (std::sin (a) * (radius + 32.0f), -std::cos (a) * (radius + 32.0f));
                            caption (groups[i], at2.x, at2.y, 8.0f, print.withAlpha (0.8f));
                        }
                    }
                    break;
                }
                case Kind::WhiteKey:
                    caption (part.label, centre.x, part.action == kKey ? at.getBottom() + 12.0f : at.getY() - 40.0f, 9.5f, print);
                    {
                        // the second meanings printed under the keys: PATTERN 1 ... 8, the numbers, STEP, triplets, A, B
                        static const std::map<int, const char*> patterns { { 0, "1" }, { 2, "2" }, { 4, "3" }, { 5, "4" },
                                                                           { 7, "5" }, { 9, "6" }, { 11, "7" }, { 12, "8" } };
                        const char* second = nullptr;
                        if (part.action == kKey)
                        {
                            const auto found = patterns.find (part.index);
                            second = found != patterns.end() ? found->second : nullptr;
                        }
                        else if (part.action == kStepDown)      second = "STEP  9";
                        else if (part.action == kStepUp)        second = "TRIPLET  0";
                        else if (part.action == kStepAccent)    second = "A  100";
                        else if (part.action == kStepSlide)     second = "B  200";
                        else if (part.action == kFunction)      second = "BAR";
                        if (second != nullptr)
                            caption (second, centre.x, at.getBottom() + (part.action == kKey ? 25.0f : 12.0f), 8.0f, print.withAlpha (0.8f));
                    }
                    break;
                case Kind::BlackKey:
                    caption (part.label, centre.x, at.getY() - 33.0f, 9.5f, print);
                    if (part.index == 1 || part.index == 3)
                        caption (part.index == 1 ? "DEL" : "INS", centre.x, at.getBottom() + 7.0f, 7.5f, print.withAlpha (0.8f));
                    break;
                case Kind::Button:
                    // what the instrument prints over and under its switches
                    if (part.action == kClearPattern)   caption ("D.C.  BAR RESET", centre.x, at.getY() - 10.0f, 8.0f, print);
                    if (part.action == kBack)           caption ("SEGNO", centre.x, at.getY() - 10.0f, 8.0f, print);
                    if (part.action == kNext)
                    {
                        caption ("D.S.", centre.x, at.getY() - 10.0f, 8.0f, print);
                        caption ("TAP", centre.x, at.getBottom() + 11.0f, 8.0f, print);
                    }
                    if (part.action == kTimeMode)
                    {
                        // the time signs over DOWN, UP, ACCENT
                        caption ("NOTE", 890.0f, 422.0f, 8.0f, print);
                        caption ("TIE", 965.0f, 422.0f, 8.0f, print);
                        caption ("REST", 1035.0f, 422.0f, 8.0f, print);
                    }
                    break;
                case Kind::Lamp:
                    if (part.label.isNotEmpty())
                        caption (part.label, at.getRight() + 6.0f, centre.y, 8.0f, print, juce::Justification::centredLeft);
                    break;
                case Kind::Number:
                    caption (part.label, centre.x, at.getBottom() + 12.0f, 8.5f, print);
                    break;
                default:
                    break;
            }
        }
        // the ends of TEMPO's and VOLUME's scales
        caption ("SLOW", 142.0f, 286.0f, 8.0f, kPrint);
        caption ("FAST", 238.0f, 286.0f, 8.0f, kPrint);
        caption ("MIN", 1092.0f, 286.0f, 8.0f, kPrint);
        caption ("MAX", 1188.0f, 286.0f, 8.0f, kPrint);
    }

    // ---- the moving parts ----

    void Art::drawKnob (juce::Graphics& g, Place bounds, const Part& part, float position) const
    {
        const float degrees = (juce::jlimit (0.0f, 1.0f, position) - 0.5f) * sweep (part);
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            const auto& image = picture->image;
            if (picture->frames > 1)
            {
                // a strip of frames, top to bottom
                const int frameHeight = image.getHeight() / picture->frames;
                const int frame = juce::jlimit (0, picture->frames - 1, juce::roundToInt (position * (float) (picture->frames - 1)));
                g.drawImage (image, juce::roundToInt (bounds.getX()), juce::roundToInt (bounds.getY()),
                             juce::roundToInt (bounds.getWidth()), juce::roundToInt (bounds.getHeight()),
                             0, frame * frameHeight, image.getWidth(), frameHeight);
                return;
            }
            // one picture pointing straight up, turned about its middle
            g.drawImageTransformed (image, juce::AffineTransform::scale (bounds.getWidth() / (float) image.getWidth(),
                                                                         bounds.getHeight() / (float) image.getHeight())
                                               .translated (bounds.getX(), bounds.getY())
                                               .rotated (degrees * kPi / 180.0f, bounds.getCentreX(), bounds.getCentreY()));
            return;
        }

        const auto centre = bounds.getCentre();
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float angle = degrees * kPi / 180.0f;
        auto disc = [&] (float radius, juce::Point<float> at) { return Place (radius * 2.0f, radius * 2.0f).withCentre (at); };
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (disc (r * 0.98f, centre.translated (0.0f, r * 0.07f)));

        // a silver knob: a dark skirt, a milled rim, a bright cap, a black line
        g.setColour (juce::Colour (0xff2a2b2e));
        g.fillEllipse (disc (r * 0.94f, centre));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f3f4), centre.x, centre.y - r, juce::Colour (0xff8d9094), centre.x, centre.y + r, false));
        g.fillEllipse (disc (r * 0.84f, centre));
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        const int mills = part.kind == Kind::BigKnob ? 44 : 30;
        for (int i = 0; i < mills; ++i)
        {
            const float a = (float) i / (float) mills * 2.0f * kPi;
            g.drawLine (centre.x + std::sin (a) * r * 0.7f, centre.y - std::cos (a) * r * 0.7f,
                        centre.x + std::sin (a) * r * 0.84f, centre.y - std::cos (a) * r * 0.84f, 0.8f);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e7e8), centre.x, centre.y - r * 0.6f, juce::Colour (0xffb0b3b6), centre.x, centre.y + r * 0.6f, false));
        g.fillEllipse (disc (r * 0.62f, centre));
        g.setColour (kPrint);
        g.drawLine (centre.x + std::sin (angle) * r * 0.12f, centre.y - std::cos (angle) * r * 0.12f,
                    centre.x + std::sin (angle) * r * 0.84f, centre.y - std::cos (angle) * r * 0.84f, juce::jmax (1.6f, r * 0.11f));
    }

    void Art::drawLever (juce::Graphics& g, Place bounds, const Part& part, int position) const
    {
        const int positions = juce::jmax (2, positionsOf (part));
        position = juce::jlimit (0, positions - 1, position);
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            const auto& image = picture->image;
            const int frames = juce::jmax (1, picture->frames);
            const int frameHeight = image.getHeight() / frames;
            const int frame = juce::jlimit (0, frames - 1, position);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            g.drawImage (image, juce::roundToInt (bounds.getX()), juce::roundToInt (bounds.getY()),
                         juce::roundToInt (bounds.getWidth()), juce::roundToInt (bounds.getHeight()),
                         0, frame * frameHeight, image.getWidth(), frameHeight);
            return;
        }

        const float u = bounds.getWidth() / 22.0f;
        const Place slot = bounds.reduced (4.0f * u, 1.5f * u);
        g.setColour (kWell);
        g.fillRoundedRectangle (slot, 3.0f * u);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (slot, 3.0f * u, 1.0f * u);
        const float travel = bounds.getHeight() - 14.0f * u;
        const float y = bounds.getBottom() - 7.0f * u - travel * (float) position / (float) (positions - 1);
        const Place handle (bounds.getX() + 1.0f * u, y - 5.5f * u, bounds.getWidth() - 2.0f * u, 11.0f * u);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (handle.translated (0.0f, 1.2f * u), 2.5f * u);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f5f6), 0.0f, handle.getY(), juce::Colour (0xff86898d), 0.0f, handle.getBottom(), false));
        g.fillRoundedRectangle (handle, 2.5f * u);
        g.setColour (kPrint.withAlpha (0.7f));
        g.fillRect (handle.withSizeKeepingCentre (handle.getWidth() - 7.0f * u, 1.3f * u));
    }

    void Art::drawButton (juce::Graphics& g, Place bounds, const Part& part, bool down) const
    {
        const PartLook* look = current != nullptr ? current->lookOf (part) : nullptr;
        juce::Image picture;
        bool ownPicture = false;
        if (current != nullptr)
        {
            if (look != nullptr && (down ? look->second : look->first).isValid())
            {
                picture = down ? look->second : look->first;
                ownPicture = true;
            }
            else if (part.kind == Kind::WhiteKey)   picture = down ? current->whiteDown : current->whiteUp;
            else if (part.kind == Kind::BlackKey)   picture = down ? current->blackDown : current->blackUp;
            else                                    picture = down ? current->buttonDown : current->buttonUp;
        }

        const float u = juce::jmin (bounds.getHeight() / 30.0f, bounds.getWidth() / 30.0f);
        const bool dark = part.kind == Kind::BlackKey;
        if (picture.isValid())
            fitted (g, picture, bounds);
        else
        {
            const Place body = bounds.reduced (1.5f * u);
            const float corner = 3.0f * u;
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRoundedRectangle (body.translated (0.0f, 1.6f * u), corner);
            const juce::Colour top = dark ? kKeyDark.brighter (0.25f) : kKeyPale, low = dark ? kKeyDark.darker (0.3f) : kKeyPale.darker (0.32f);
            const Place face = down ? body.translated (0.0f, 1.2f * u) : body;
            g.setGradientFill (juce::ColourGradient (down ? top.darker (0.25f) : top, 0.0f, face.getY(), down ? low.darker (0.2f) : low, 0.0f, face.getBottom(), false));
            g.fillRoundedRectangle (face, corner);
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.drawRoundedRectangle (face, corner, 1.0f * u);
            g.setColour (juce::Colours::white.withAlpha (dark ? 0.12f : 0.5f));
            g.fillRect (face.reduced (4.0f * u, 0.0f).withHeight (1.2f * u).translated (0.0f, 2.0f * u));
        }

        // an arrow on the memory's buttons, the name on the others (a part with pictures of its own carries its own)
        const auto centre = bounds.getCentre().translated (0.0f, down ? 1.0f * u : 0.0f);
        g.setColour (dark ? kLowerPrint : kPrint);
        if (part.sign != 0)
        {
            juce::Path arrow;
            const float s = 5.0f * u * (float) part.sign;
            arrow.addTriangle (centre.x - s, centre.y - 5.5f * u, centre.x - s, centre.y + 5.5f * u, centre.x + s, centre.y);
            g.fillPath (arrow);
        }
        else if (! ownPicture && (part.kind == Kind::Button || part.kind == Kind::Toggle) && part.label.isNotEmpty())
        {
            g.setFont (panelFont (juce::jmin (11.0f * u, bounds.getWidth() * 0.2f)).withExtraKerningFactor (0.05f));
            g.drawFittedText (part.label, bounds.translated (0.0f, down ? 1.0f * u : 0.0f).reduced (3.0f * u).toNearestInt(),
                              juce::Justification::centred, 2, 0.8f);
        }
    }

    void Art::drawLamp (juce::Graphics& g, Place bounds, const Part& part, bool on) const
    {
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            const auto& own = look != nullptr ? (on ? look->second : look->first) : juce::Image();
            const auto& picture = own.isValid() ? own : (on ? current->lampOn : current->lampOff);
            if (picture.isValid())
            {
                fitted (g, picture, bounds);
                return;
            }
        }
        const auto centre = bounds.getCentre();
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto disc = [&] (float radius) { return Place (radius * 2.0f, radius * 2.0f).withCentre (centre); };
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (kRed.withAlpha (0.6f), centre.x, centre.y, kRed.withAlpha (0.0f), centre.x + r, centre.y, true));
            g.fillEllipse (disc (r));
        }
        g.setColour (kWell);
        g.fillEllipse (disc (r * 0.6f));
        g.setColour (on ? kRed : kRed.withMultipliedBrightness (0.28f));
        g.fillEllipse (disc (r * 0.46f));
        if (on)
        {
            g.setColour (juce::Colours::white.withAlpha (0.75f));
            g.fillEllipse (Place (r * 0.3f, r * 0.3f).withCentre (centre.translated (-r * 0.1f, -r * 0.1f)));
        }
    }

    void Art::drawStep (juce::Graphics& g, Place bounds, const Part& part, int state, bool beyond) const
    {
        juce::Image picture;
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            if (look != nullptr)
                picture = state == kStepSounding ? look->third : state == kStepChosen ? look->second : look->first;
            if (! picture.isValid())
                picture = state == kStepSounding ? current->stepRun : state == kStepChosen ? current->stepOn : current->stepOff;
        }
        const Place cell = bounds.reduced (1.0f);
        const float corner = cell.getHeight() * 0.2f;
        if (picture.isValid())
            fitted (g, picture, bounds);
        else
        {
            g.setColour (state == kStepSounding ? kRed : state == kStepChosen ? kRed.withMultipliedBrightness (0.5f) : kWell);
            g.fillRoundedRectangle (cell, corner);
            g.setColour (state == kStepPlain ? juce::Colours::black : kRed.brighter (0.3f));
            g.drawRoundedRectangle (cell, corner, 1.0f);
        }
        if (part.index < 0)                             // a bare picture for a skin
            return;
        g.setColour ((state == kStepPlain ? kLowerPrint.withAlpha (0.7f) : juce::Colours::white).withMultipliedAlpha (beyond ? 0.35f : 1.0f));
        g.setFont (panelFont (cell.getHeight() * 0.6f));
        g.drawText (juce::String (part.index + 1), cell, juce::Justification::centred, false);
    }

    void Art::drawNumber (juce::Graphics& g, Place bounds, const Part&, const juce::String& text) const
    {
        static const Skin defaults;
        const auto ground = current != nullptr ? current->displayGround : defaults.displayGround;
        const auto ink = current != nullptr ? current->displayInk : defaults.displayInk;
        g.setColour (ground);
        g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.12f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (bounds.reduced (0.5f), bounds.getHeight() * 0.12f, 1.0f);
        g.setColour (ink);
        g.setFont (displayFont (bounds.getHeight() * 0.62f));
        g.drawText (text, bounds, juce::Justification::centred, false);
    }

    void Art::drawDisplay (juce::Graphics& g, Place bounds, const juce::String& upper, const juce::String& lower) const
    {
        static const Skin defaults;
        const auto ground = current != nullptr ? current->displayGround : defaults.displayGround;
        const auto ink = current != nullptr ? current->displayInk : defaults.displayInk;
        g.setColour (ground);
        g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.07f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (bounds.reduced (0.5f), bounds.getHeight() * 0.07f, 1.0f);
        const Place inner = bounds.reduced (bounds.getHeight() * 0.14f, bounds.getHeight() * 0.1f);
        const float row = inner.getHeight() * 0.5f;
        g.setFont (displayFont (row * 0.8f));
        g.setColour (ink.withAlpha (0.8f));
        g.drawText (upper.toUpperCase(), inner.withHeight (row), juce::Justification::centredLeft, true);
        g.setColour (ink);
        g.drawText (lower.toUpperCase(), inner.withTrimmedTop (row), juce::Justification::centredLeft, true);
    }
}
