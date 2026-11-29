#include "skin.h"

#include "art.h"
#include "plugin/presets.h"

namespace acidum::ui
{
    namespace
    {
        juce::Image read (const juce::File& folder, const juce::String& name)
        {
            if (name.isEmpty())
                return {};
            const auto file = folder.getChildFile (name);
            if (! file.existsAsFile())
                return {};
            // kept as plain memory pictures: nothing of a skin lives in the graphics card
            auto image = juce::ImageFileFormat::loadFrom (file);
            if (image.isValid())
                image = juce::SoftwareImageType().convert (image);
            return image;
        }

        // A place written as its centre and size
        Place placeFrom (const juce::XmlElement& e, Place fallback)
        {
            const float w = (float) e.getDoubleAttribute ("w", fallback.getWidth());
            const float h = (float) e.getDoubleAttribute ("h", fallback.getHeight());
            const float x = (float) e.getDoubleAttribute ("x", fallback.getCentreX());
            const float y = (float) e.getDoubleAttribute ("y", fallback.getCentreY());
            return { x - w * 0.5f, y - h * 0.5f, w, h };
        }

        juce::Colour colourFrom (const juce::XmlElement& e, const char* name, juce::Colour fallback)
        {
            const auto text = e.getStringAttribute (name).trimCharactersAtStart ("#");
            return text.length() == 6 ? juce::Colour::fromString ("ff" + text) : fallback;
        }

        juce::String colourText (juce::Colour colour)
        {
            return "#" + colour.toDisplayString (false).toLowerCase();
        }

        bool save (const juce::Image& image, const juce::File& file)
        {
            file.deleteFile();
            juce::FileOutputStream stream (file);
            return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream);
        }

        // A picture of moving parts, four pixels to a unit, on a clear ground
        template <typename Draw>
        juce::Image drawn (float w, float h, Draw&& draw)
        {
            constexpr float density = 4.0f;
            juce::Image image (juce::Image::ARGB, juce::roundToInt (w * density), juce::roundToInt (h * density), true,
                               juce::SoftwareImageType());
            juce::Graphics g (image);
            g.addTransform (juce::AffineTransform::scale (density));
            draw (g);
            return image;
        }

        // Written into a skin's folder beside the template: what to draw and how the program uses it
        const char* const kSkinGuide =
            "A skin for Acidum: how to draw it\n"
            "=================================\n\n"
            "The window is one still picture of the instrument (panel.png) with the moving parts laid over it by the\n"
            "program: knobs it turns, levers it moves, buttons and keys it presses, lamps it lights. guide.png shows where\n"
            "every part stands and its name; skin.xml lists the same parts with their places.\n\n"
            "1. panel.png - the whole instrument seen straight from above, with no perspective, in any light you like\n"
            "   (a photograph of the unit in a darkened room, for one). Leave out everything that moves: no knobs, no\n"
            "   lever handles, no buttons, no keys, lamps unlit. Lettering, screws, shadows of the case stay in.\n"
            "   Keep the proportions of the template (width : height as in skin.xml) or change width and height there.\n"
            "   Any pixel size will do: a picture is stretched onto its place.\n"
            "2. The parts, each on a transparent ground, lit as they would be in that scene:\n"
            "   knob.png, knob_big.png, knob_mod.png - a knob POINTING STRAIGHT UP; the program turns it. If the light on\n"
            "     it must not turn with it, draw a strip of frames instead, top to bottom, from the knob's left end to\n"
            "     its right end, and write frames=\"64\" (or how many) in its line of skin.xml.\n"
            "   lever2.png, lever3.png - a strip of frames, top to bottom, one for each position, the lowest position first.\n"
            "   button_up.png / button_down.png, key_white_up / _down, key_black_up / _down - not pressed and pressed.\n"
            "     The program writes a button's name over the common picture; a part given pictures of its own\n"
            "     (up=\"..\" down=\"..\" in its <part> line) is left as drawn.\n"
            "   lamp_off.png / lamp_on.png - the lit one may carry its glow: make the lamp's w and h larger for it.\n"
            "   step_off.png / step_on.png / step_run.png - a step: plain, chosen, sounding. The program writes its number.\n"
            "3. Every part can be moved, resized, given pictures of its own or hidden: its <part> line in skin.xml takes\n"
            "   x and y (the centre), w and h, sweep (a knob's turn in degrees), image / frames, up / down, off / on / run,\n"
            "   hidden=\"1\". So the picture decides where things are: draw first, then set the places to match it.\n"
            "4. <display ground=\"#..\" ink=\"#..\"/> sets the colours of the display and of the LENGTH window.\n\n"
            "Put the folder into Documents\\Acidum\\Skins and choose it in the display's menu (Skin). While it is on, the\n"
            "window reads the folder again whenever a file in it changes: save a picture and see it.\n";

        // Written beside it: what to ask a picture-making assistant for, message by message
        const char* const kSkinPrompt =
            "Requests for a picture-making assistant (ChatGPT): a photorealistic skin for Acidum\n"
            "===================================================================================\n\n"
            "Send them one at a time. Attach guide.png and panel.png from this folder to the first one, and the\n"
            "picture it returned to each of the next, so every part is lit like the panel.\n\n"
            "--- 1: the panel ---\n"
            "Attached: guide.png (the layout: every part's place is a magenta frame with its name) and panel.png (the\n"
            "same layout drawn plainly). Make a photorealistic picture of this instrument: a small silver 1980s bass line\n"
            "synthesizer with a brushed aluminium-look plastic top and a dark lower plate, photographed from straight\n"
            "above with no perspective and no lens distortion, in a darkened room: one soft warm light from the upper\n"
            "left, deep shadows around the case, fine scratches, dust and wear of an instrument that has been played\n"
            "for forty years. Keep EXACTLY the layout, proportions (1300 : 636) and lettering of panel.png: every label\n"
            "stays where it is, readable, the name ACIDUM at the upper left, no other brand names or logos.\n"
            "Leave out everything that moves: where a knob stands show only its bare shaft hole and scale, where a\n"
            "lever, a button or a key stands show the empty recess, lamps unlit, the display dark. The picture fills\n"
            "the frame edge to edge, 2600 x 1272 pixels. Save as panel.png.\n\n"
            "--- 2: the knobs ---\n"
            "For the panel you made: three knobs, each alone on a fully transparent ground, seen from straight above,\n"
            "lit by the same light, POINTING STRAIGHT UP (its line at twelve o'clock), square pictures, the knob\n"
            "touching the edges: knob.png - a small silver knob with a milled rim and a black line (the six along the\n"
            "top), 256 x 256; knob_big.png - the same kind, larger and heavier (TEMPO, VOLUME), 384 x 384;\n"
            "knob_mod.png - a small black knob with a white line (the added controls), 256 x 256.\n\n"
            "--- 3: the levers ---\n"
            "A small metal slide switch seen from straight above, on a transparent ground, lit the same way.\n"
            "lever2.png: two frames stacked top to bottom in one picture 88 x 304 (each frame 88 x 152): the handle\n"
            "at the bottom of its slot in the first frame, at the top in the second. lever3.png: three frames,\n"
            "88 x 456: the handle at the bottom, in the middle, at the top.\n\n"
            "--- 4: buttons and keys ---\n"
            "On a transparent ground, from straight above, lit the same way, each not pressed and pressed (the pressed\n"
            "one a little darker and lower, its shadow shorter): button_up.png / button_down.png - a flat light grey\n"
            "plastic button with no lettering, 288 x 136; key_white_up.png / key_white_down.png - a light silver key\n"
            "cap, 184 x 208; key_black_up.png / key_black_down.png - a black key cap, 152 x 224.\n\n"
            "--- 5: lamps and steps ---\n"
            "lamp_off.png / lamp_on.png - a small red LED, dark and lit; the lit one glows into the dark around it;\n"
            "120 x 120, transparent ground. step_off.png / step_on.png / step_run.png - a small dark window with no\n"
            "number, 176 x 96: unlit, dimly red, brightly red.\n\n"
            "Put every picture into this folder under these names. If the panel came out with parts in other places\n"
            "than guide.png shows, change x, y, w, h of those parts' lines in skin.xml to match the picture.\n";

        // The first part of a kind: the one the kind's picture is drawn from
        const Part& sample (Kind kind, int positions = 0)
        {
            for (const auto& part : parts())
                if (part.kind == kind && (positions == 0 || positionsOf (part) == positions))
                    return part;
            return parts().front();
        }
    }

    const PartLook* Skin::lookOf (const Part& part) const
    {
        const auto found = looks.find (part.id);
        return found != looks.end() ? &found->second : nullptr;
    }

    const Picture* Skin::pictureFor (const Part& part) const
    {
        if (const auto* look = lookOf (part))
            if (look->image.valid())
                return &look->image;
        const Picture* picture = nullptr;
        switch (part.kind)
        {
            case Kind::Knob:    picture = &knob; break;
            case Kind::BigKnob: picture = bigKnob.valid() ? &bigKnob : &knob; break;
            case Kind::ModKnob: picture = modKnob.valid() ? &modKnob : &knob; break;
            case Kind::Lever:   picture = positionsOf (part) == 3 ? &lever3 : &lever2; break;
            default:            break;
        }
        return picture != nullptr && picture->valid() ? picture : nullptr;
    }

    juce::File Skin::skinsFolder()
    {
        return dataFolder().getChildFile ("Skins");
    }

    juce::StringArray Skin::available()
    {
        juce::StringArray names;
        for (const auto& folder : skinsFolder().findChildFiles (juce::File::findDirectories, false))
            if (folder.getChildFile ("skin.xml").existsAsFile())
                names.add (folder.getFileName());
        names.sort (true);
        return names;
    }

    juce::int64 Skin::stampOf (const juce::File& folder)
    {
        juce::int64 stamp = 0;
        for (const auto& file : folder.findChildFiles (juce::File::findFiles, false))
            stamp += file.getLastModificationTime().toMilliseconds() + file.getSize();
        return stamp;
    }

    std::unique_ptr<Skin> Skin::load (const juce::File& folder)
    {
        const auto xml = juce::parseXML (folder.getChildFile ("skin.xml"));
        if (xml == nullptr || ! xml->hasTagName ("skin"))
            return nullptr;

        auto skin = std::make_unique<Skin>();
        skin->folder = folder;
        skin->name = xml->getStringAttribute ("name", folder.getFileName());
        skin->width = (float) xml->getDoubleAttribute ("width", kWidth);
        skin->height = (float) xml->getDoubleAttribute ("height", kHeight);

        auto picture = [&] (const juce::XmlElement& e)
        {
            Picture p;
            p.image = read (folder, e.getStringAttribute ("image"));
            p.frames = juce::jmax (1, e.getIntAttribute ("frames", 1));
            return p;
        };
        auto image = [&] (const juce::XmlElement& e, const char* name) { return read (folder, e.getStringAttribute (name)); };

        for (auto* e : xml->getChildIterator())
        {
            if (e->hasTagName ("panel"))            skin->panel = image (*e, "image");
            else if (e->hasTagName ("knob"))        skin->knob = picture (*e);
            else if (e->hasTagName ("bigknob"))     skin->bigKnob = picture (*e);
            else if (e->hasTagName ("modknob"))     skin->modKnob = picture (*e);
            else if (e->hasTagName ("lever"))
            {
                Picture p;
                p.image = image (*e, "image");
                p.frames = juce::jlimit (2, 3, e->getIntAttribute ("positions", 2));
                (p.frames == 3 ? skin->lever3 : skin->lever2) = p;
            }
            else if (e->hasTagName ("button"))      { skin->buttonUp = image (*e, "up"); skin->buttonDown = image (*e, "down"); }
            else if (e->hasTagName ("whitekey"))    { skin->whiteUp = image (*e, "up"); skin->whiteDown = image (*e, "down"); }
            else if (e->hasTagName ("blackkey"))    { skin->blackUp = image (*e, "up"); skin->blackDown = image (*e, "down"); }
            else if (e->hasTagName ("lamp"))        { skin->lampOff = image (*e, "off"); skin->lampOn = image (*e, "on"); }
            else if (e->hasTagName ("step"))
            {
                skin->stepOff = image (*e, "off");
                skin->stepOn = image (*e, "on");
                skin->stepRun = image (*e, "run");
            }
            else if (e->hasTagName ("display"))
            {
                skin->displayGround = colourFrom (*e, "ground", skin->displayGround);
                skin->displayInk = colourFrom (*e, "ink", skin->displayInk);
            }
            else if (e->hasTagName ("part"))
            {
                const auto* part = partFor (e->getStringAttribute ("id"));
                if (part == nullptr)
                    continue;
                PartLook look;
                look.placed = e->hasAttribute ("x") || e->hasAttribute ("y") || e->hasAttribute ("w") || e->hasAttribute ("h");
                look.place = placeFrom (*e, part->place);
                look.hidden = e->getIntAttribute ("hidden") != 0;
                look.hasSweep = e->hasAttribute ("sweep");
                look.sweep = (float) e->getDoubleAttribute ("sweep", kSweepDegrees);
                if (e->getStringAttribute ("image").isNotEmpty())
                {
                    look.image = picture (*e);
                    if (part->kind == Kind::Lever && ! e->hasAttribute ("frames"))
                        look.image.frames = positionsOf (*part);
                }
                const bool lit = part->kind == Kind::Lamp || part->kind == Kind::Step;
                look.first = image (*e, lit ? "off" : "up");
                look.second = image (*e, lit ? "on" : "down");
                look.third = image (*e, "run");
                skin->looks[part->id] = look;
            }
        }
        return skin;
    }

    bool exportSkin (const juce::File& folder)
    {
        if (! folder.createDirectory())
            return false;

        // the built-in drawing, not a skin that may be on now
        Art plain;
        bool ok = save (plain.backdrop (2.0f), folder.getChildFile ("panel.png"));

        juce::XmlElement xml ("skin");
        xml.setAttribute ("name", folder.getFileName());
        xml.setAttribute ("width", kWidth);
        xml.setAttribute ("height", kHeight);
        xml.createNewChildElement ("panel")->setAttribute ("image", "panel.png");

        // one picture for each kind of part, drawn from the first part of the kind
        auto knob = [&] (const char* tag, const char* file, Kind kind)
        {
            const Part& part = sample (kind);
            const Place box = part.place.withZeroOrigin();
            ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawKnob (g, box, part, 0.5f); }),
                       folder.getChildFile (file)) && ok;
            auto* e = xml.createNewChildElement (tag);
            e->setAttribute ("image", file);
            e->setAttribute ("frames", 1);
        };
        knob ("knob", "knob.png", Kind::Knob);
        knob ("bigknob", "knob_big.png", Kind::BigKnob);
        knob ("modknob", "knob_mod.png", Kind::ModKnob);

        for (int positions = 2; positions <= 3; ++positions)
        {
            const Part& part = sample (Kind::Lever, positions);
            const Place box = part.place.withZeroOrigin();
            const juce::String file = positions == 3 ? "lever3.png" : "lever2.png";
            ok = save (drawn (box.getWidth(), box.getHeight() * (float) positions, [&] (juce::Graphics& g)
                       {
                           for (int p = 0; p < positions; ++p)
                               plain.drawLever (g, box.translated (0.0f, box.getHeight() * (float) p), part, p);
                       }), folder.getChildFile (file)) && ok;
            auto* e = xml.createNewChildElement ("lever");
            e->setAttribute ("positions", positions);
            e->setAttribute ("image", file);
        }

        auto pressed = [&] (const char* tag, const juce::String& stem, Kind kind)
        {
            // drawn bare: the program writes a button's name or arrow over the picture
            Part part = sample (kind);
            part.label.clear();
            part.sign = 0;
            const Place box = part.place.withZeroOrigin();
            auto* e = xml.createNewChildElement (tag);
            for (int down = 0; down < 2; ++down)
            {
                const juce::String file = stem + (down == 1 ? "_down.png" : "_up.png");
                ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawButton (g, box, part, down == 1); }),
                           folder.getChildFile (file)) && ok;
                e->setAttribute (down == 1 ? "down" : "up", file);
            }
        };
        pressed ("button", "button", Kind::Button);
        pressed ("whitekey", "key_white", Kind::WhiteKey);
        pressed ("blackkey", "key_black", Kind::BlackKey);

        {
            const Part& part = sample (Kind::Lamp);
            const Place box = part.place.withZeroOrigin();
            auto* e = xml.createNewChildElement ("lamp");
            for (int lit = 0; lit < 2; ++lit)
            {
                const juce::String file = lit == 1 ? "lamp_on.png" : "lamp_off.png";
                ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawLamp (g, box, part, lit == 1); }),
                           folder.getChildFile (file)) && ok;
                e->setAttribute (lit == 1 ? "on" : "off", file);
            }
        }
        {
            Part part = sample (Kind::Step);
            part.index = -1;                            // no number: the program writes it
            const Place box = part.place.withZeroOrigin();
            auto* e = xml.createNewChildElement ("step");
            const char* const names[3] = { "off", "on", "run" };
            for (int state = 0; state < 3; ++state)
            {
                const juce::String file = juce::String ("step_") + names[state] + ".png";
                ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawStep (g, box, part, state, false); }),
                           folder.getChildFile (file)) && ok;
                e->setAttribute (names[state], file);
            }
        }

        const Skin defaults;
        auto* display = xml.createNewChildElement ("display");
        display->setAttribute ("ground", colourText (defaults.displayGround));
        display->setAttribute ("ink", colourText (defaults.displayInk));

        // every part with its place: move, resize or hide any of them
        for (const auto& part : parts())
        {
            auto* e = xml.createNewChildElement ("part");
            e->setAttribute ("id", part.id);
            e->setAttribute ("x", juce::String (part.place.getCentreX(), 1));
            e->setAttribute ("y", juce::String (part.place.getCentreY(), 1));
            e->setAttribute ("w", juce::String (part.place.getWidth(), 1));
            e->setAttribute ("h", juce::String (part.place.getHeight(), 1));
            if (part.kind == Kind::Knob || part.kind == Kind::BigKnob || part.kind == Kind::ModKnob)
                e->setAttribute ("sweep", juce::String (kSweepDegrees, 0));
        }
        // the map of the parts: every part's place and name over the panel, for whoever draws
        {
            constexpr float density = 2.0f;
            juce::Image guide (juce::Image::ARGB, juce::roundToInt (kWidth * density), juce::roundToInt (kHeight * density), true,
                               juce::SoftwareImageType());
            juce::Graphics g (guide);
            g.drawImageAt (plain.backdrop (density), 0, 0);
            g.addTransform (juce::AffineTransform::scale (density));
            g.setFont (plain.panelFont (7.0f));
            for (const auto& part : parts())
            {
                g.setColour (juce::Colour (0xffff00c8));
                g.drawRect (part.place, 0.8f);
                g.setColour (juce::Colour (0xff0050ff));
                g.drawText (part.id, part.place.withSizeKeepingCentre (90.0f, 9.0f), juce::Justification::centred, false);
            }
            ok = save (guide, folder.getChildFile ("guide.png")) && ok;
        }
        ok = folder.getChildFile ("README.txt").replaceWithText (kSkinGuide) && ok;
        ok = folder.getChildFile ("PROMPT.txt").replaceWithText (kSkinPrompt) && ok;
        return xml.writeTo (folder.getChildFile ("skin.xml")) && ok;
    }
}
