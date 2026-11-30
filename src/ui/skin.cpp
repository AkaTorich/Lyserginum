#include "skin.h"

#include "art.h"
#include "plugin/presets.h"

namespace lyserginum::ui
{
    namespace
    {
        juce::String colourText (juce::Colour colour)
        {
            return "#" + colour.toDisplayString (false).toLowerCase();
        }

        bool save (const juce::Image& image, const juce::File& file)
        {
            return skinlib::savePng (image, file);
        }

        // A picture of moving parts, four pixels to a unit, on a clear ground
        juce::Image drawn (float w, float h, const std::function<void (juce::Graphics&)>& draw)
        {
            return skinlib::drawn (w, h, 4.0f, draw);
        }

        // Written into a skin's folder beside the template: what to draw and how the program uses it
        const char* const kSkinGuide =
            "A skin for Lyserginum: how to draw it\n"
            "=====================================\n\n"
            "The window is one still picture of the instrument (panel.png) with the moving parts laid over it by the\n"
            "program: knobs it turns, levers it moves, buttons and keys it presses, lamps it lights. guide.png shows where\n"
            "every part stands and its name; skin.xml lists the same parts with their places.\n\n"
            "1. panel.png - the whole instrument seen straight from above, with no perspective, in any light you like\n"
            "   (a photograph of the unit in a darkened room, for one). Leave out everything that moves: no knobs, no\n"
            "   lever handles, no buttons, no keys, lamps unlit. Lettering, screws, shadows of the case stay in.\n"
            "   Keep the proportions of the template (width : height as in skin.xml) or change width and height there.\n"
            "   Any pixel size will do: a picture is stretched onto its place.\n"
            "2. The parts, each on a transparent ground, lit as they would be in that scene:\n"
            "   knob.png, knob_big.png - a knob POINTING STRAIGHT UP; the program turns it. If the light on it must\n"
            "     not turn with it, draw a strip of frames instead, top to bottom, from the knob's left end to its\n"
            "     right end, and write frames=\"64\" (or how many) in its line of skin.xml.\n"
            "   lever2.png - a strip of two frames, top to bottom, the lower position first.\n"
            "   button_up.png / button_down.png, key_white_up / _down, key_black_up / _down - not pressed and pressed.\n"
            "     The program writes a button's name over the common picture; a part given pictures of its own\n"
            "     (up=\"..\" down=\"..\" in its <part> line) is left as drawn.\n"
            "   lamp_off.png / lamp_on.png - the lit one may carry its glow: make the lamp's w and h larger for it.\n"
            "   step_off.png / step_on.png / step_run.png - a step: plain, chosen, sounding. The program writes its number.\n"
            "3. Every part can be moved, resized, given pictures of its own or hidden: its <part> line in skin.xml takes\n"
            "   x and y (the centre), w and h, sweep (a knob's turn in degrees), image / frames, up / down, off / on / run,\n"
            "   hidden=\"1\". So the picture decides where things are: draw first, then set the places to match it.\n"
            "4. <display ground=\"#..\" ink=\"#..\"/> sets the colours of the display and of the LENGTH window.\n\n"
            "Put the folder into Documents\\Lyserginum\\Skins and choose it in the display's menu (Skin). While it is on, the\n"
            "window reads the folder again whenever a file in it changes: save a picture and see it.\n";

        // Written beside it: what to ask a picture-making assistant for, message by message
        const char* const kSkinPrompt =
            "Requests for a picture-making assistant (ChatGPT): a photorealistic skin for Lyserginum\n"
            "=======================================================================================\n\n"
            "Send them one at a time. Attach guide.png and panel.png from this folder to the first one, and the\n"
            "picture it returned to each of the next, so every part is lit like the panel.\n\n"
            "--- 1: the panel ---\n"
            "Attached: guide.png (the layout: every part's place is a magenta frame with its name) and panel.png (the\n"
            "same layout drawn plainly). Make a photorealistic picture of this instrument: a small silver 1980s bass line\n"
            "synthesizer with a brushed aluminium-look plastic top and a dark lower plate, photographed from straight\n"
            "above with no perspective and no lens distortion, in a darkened room: one soft warm light from the upper\n"
            "left, deep shadows around the case, fine scratches, dust and wear of an instrument that has been played\n"
            "for forty years. Keep EXACTLY the layout, proportions (1300 : 636) and lettering of panel.png: every label\n"
            "stays where it is, readable, the name LYSERGINUM at the upper left, no other brand names or logos.\n"
            "Leave out everything that moves: where a knob stands show only its bare shaft hole and scale, where a\n"
            "lever, a button or a key stands show the empty recess, lamps unlit, the display dark. The picture fills\n"
            "the frame edge to edge, 2600 x 1272 pixels. Save as panel.png.\n\n"
            "--- 2: the knobs ---\n"
            "For the panel you made: two knobs, each alone on a fully transparent ground, seen from straight above,\n"
            "lit by the same light, POINTING STRAIGHT UP (its line at twelve o'clock), square pictures, the knob\n"
            "touching the edges: knob.png - a small silver knob with a milled rim and a black line (the six along the\n"
            "top), 256 x 256; knob_big.png - the same kind, larger and heavier (TEMPO, VOLUME), 384 x 384.\n\n"
            "--- 3: the levers ---\n"
            "A small metal slide switch seen from straight above, on a transparent ground, lit the same way.\n"
            "lever2.png: two frames stacked top to bottom in one picture 88 x 304 (each frame 88 x 152): the handle\n"
            "at the bottom of its slot in the first frame, at the top in the second.\n\n"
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

    const Picture* Skin::pictureFor (const Part& part) const
    {
        if (const auto* look = lookOf (part))
            if (look->image.valid())
                return &look->image;
        const Picture* picture = nullptr;
        switch (part.kind)
        {
            case Kind::Knob:
            case Kind::Selector: picture = &knob; break;
            case Kind::BigKnob: picture = bigKnob.valid() ? &bigKnob : &knob; break;
            case Kind::Lever:   picture = &lever2; break;
            default:            break;
        }
        return picture != nullptr && picture->valid() ? picture : nullptr;
    }

    juce::File Skin::skinsFolder()
    {
        return skinlib::skinsFolder (dataFolder());
    }

    juce::StringArray Skin::available()
    {
        return skinlib::available (dataFolder());
    }

    std::unique_ptr<Skin> Skin::load (const juce::File& folder)
    {
        // the parts Lyserginum has, each with its place in the built-in look; a lever's own picture has a frame for
        // each position, a lamp's and a step's pictures are off and on (and a step's run)
        auto file = skinlib::SkinFile::read (folder, (float) kWidth, (float) kHeight,
                                             [] (const juce::String& id, skinlib::PartInfo& info)
                                             {
                                                 const auto* part = partFor (id);
                                                 if (part == nullptr)
                                                     return false;
                                                 info.place = part->place;
                                                 info.frames = part->kind == Kind::Lever ? positionsOf (*part) : 1;
                                                 info.offOn = part->kind == Kind::Lamp || part->kind == Kind::Step;
                                                 return true;
                                             });
        if (file == nullptr)
            return nullptr;

        auto skin = std::make_unique<Skin>();
        static_cast<skinlib::SkinFile&> (*skin) = std::move (*file);
        skin->knob = skin->picture ("knob");
        skin->bigKnob = skin->picture ("bigknob");
        // the two-position lever's strip (a <lever> without its positions is that one): always two frames
        skin->lever2 = skin->picture (skin->has ("lever:2") ? "lever:2" : "lever");
        skin->lever2.frames = 2;
        skin->buttonUp = skin->image ("button", "up");
        skin->buttonDown = skin->image ("button", "down");
        skin->whiteUp = skin->image ("whitekey", "up");
        skin->whiteDown = skin->image ("whitekey", "down");
        skin->blackUp = skin->image ("blackkey", "up");
        skin->blackDown = skin->image ("blackkey", "down");
        skin->lampOff = skin->image ("lamp", "off");
        skin->lampOn = skin->image ("lamp", "on");
        skin->stepOff = skin->image ("step", "off");
        skin->stepOn = skin->image ("step", "on");
        skin->stepRun = skin->image ("step", "run");
        skin->displayGround = skin->colour ("display", "ground", skin->displayGround);
        skin->displayInk = skin->colour ("display", "ink", skin->displayInk);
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

        {
            const Part& part = sample (Kind::Lever, 2);
            const Place box = part.place.withZeroOrigin();
            ok = save (drawn (box.getWidth(), box.getHeight() * 2.0f, [&] (juce::Graphics& g)
                       {
                           for (int p = 0; p < 2; ++p)
                               plain.drawLever (g, box.translated (0.0f, box.getHeight() * (float) p), part, p);
                       }), folder.getChildFile ("lever2.png")) && ok;
            auto* e = xml.createNewChildElement ("lever");
            e->setAttribute ("positions", 2);
            e->setAttribute ("image", "lever2.png");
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

        // every part with its place: move, resize or hide any of them (a knob's line says its turn)
        std::vector<skinlib::PartLine> lines;
        for (const auto& part : parts())
        {
            float sweep = 0.0f;
            if (part.kind == Kind::Knob || part.kind == Kind::BigKnob)
                sweep = kSweepDegrees;
            if (part.kind == Kind::Selector)
                sweep = Art::selectorSweep (part);
            lines.push_back ({ part.id, part.place, sweep });
        }
        skinlib::addPartLines (xml, lines);
        // the map of the parts: every part's place and name over the panel, for whoever draws
        constexpr float density = 2.0f;
        ok = save (skinlib::guide (plain.backdrop (density), (float) kWidth, (float) kHeight, density, lines, plain.panelFont (7.0f)),
                   folder.getChildFile ("guide.png")) && ok;
        ok = folder.getChildFile ("README.txt").replaceWithText (kSkinGuide) && ok;
        ok = folder.getChildFile ("PROMPT.txt").replaceWithText (kSkinPrompt) && ok;
        return xml.writeTo (folder.getChildFile ("skin.xml")) && ok;
    }
}
