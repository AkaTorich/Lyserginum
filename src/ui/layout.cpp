#include "layout.h"

namespace acidum::ui
{
    namespace
    {
        Place centred (float x, float y, float w, float h)     { return { x - w * 0.5f, y - h * 0.5f, w, h }; }

        std::vector<Part> build()
        {
            std::vector<Part> list;
            auto control = [&] (int param, Kind kind, float x, float y, float w, float h, const char* label)
            {
                Part p;
                p.id = paramId (param);
                p.kind = kind;
                p.place = centred (x, y, w, h);
                p.param = param;
                p.label = label;
                list.push_back (p);
            };
            auto button = [&] (const juce::String& id, Kind kind, int action, int index, float x, float y, float w, float h,
                               const char* label, int sign = 0)
            {
                Part p;
                p.id = id;
                p.kind = kind;
                p.place = centred (x, y, w, h);
                p.action = action;
                p.index = index;
                p.label = label;
                p.sign = sign;
                list.push_back (p);
            };
            auto lamp = [&] (const juce::String& id, int light, int index, float x, float y, const char* label = "")
            {
                Part p;
                p.id = id;
                p.kind = Kind::Lamp;
                p.place = centred (x, y, 15.0f, 15.0f);
                p.light = light;
                p.index = index;
                p.label = label;
                list.push_back (p);
            };

            // ---- the top: WAVEFORM and the six knobs, as on the instrument; the memory at the right
            control (kWave, Kind::Lever, 150.0f, 50.0f, 22.0f, 38.0f, "WAVEFORM");
            const float knobs[6] = { 385.0f, 481.0f, 578.0f, 674.0f, 771.0f, 868.0f };
            const int knobParams[6] = { kTune, kCutoff, kResonance, kEnvMod, kDecay, kAccent };
            const char* const knobNames[6] = { "TUNING", "CUT OFF FREQ", "RESONANCE", "ENV MOD", "DECAY", "ACCENT" };
            for (int i = 0; i < 6; ++i)
                control (knobParams[i], Kind::Knob, knobs[i], 82.0f, 50.0f, 50.0f, knobNames[i]);

            button ("preset-", Kind::Button, kPresetPrevious, 0, 948.0f, 50.0f, 30.0f, 24.0f, "", -1);
            button ("preset+", Kind::Button, kPresetNext, 0, 982.0f, 50.0f, 30.0f, 24.0f, "", 1);
            button ("pattern-", Kind::Button, kPatternPrevious, 0, 948.0f, 82.0f, 30.0f, 24.0f, "", -1);
            button ("pattern+", Kind::Button, kPatternNext, 0, 982.0f, 82.0f, 30.0f, 24.0f, "", 1);
            {
                Part p;
                p.id = "display";
                p.kind = Kind::Display;
                p.place = { 1010.0f, 32.0f, 252.0f, 68.0f };
                list.push_back (p);
            }

            // ---- the middle: TEMPO and VOLUME where the instrument has them, the additions between
            control (kTempo, Kind::BigKnob, 190.0f, 232.0f, 84.0f, 84.0f, "TEMPO");
            control (kSync, Kind::Lever, 285.0f, 246.0f, 22.0f, 38.0f, "");
            control (kVolume, Kind::BigKnob, 1140.0f, 232.0f, 84.0f, 84.0f, "VOLUME");

            control (kOverdrive, Kind::ModKnob, 345.0f, 186.0f, 40.0f, 40.0f, "OVERDRIVE");
            control (kAmpDecay, Kind::ModKnob, 445.0f, 186.0f, 40.0f, 40.0f, "AMP DECAY");
            control (kAccentDecay, Kind::ModKnob, 545.0f, 186.0f, 40.0f, 40.0f, "ACCENT DECAY");
            control (kTracking, Kind::ModKnob, 700.0f, 186.0f, 40.0f, 40.0f, "FILTER TRACKING");
            control (kSoftAttack, Kind::ModKnob, 800.0f, 186.0f, 40.0f, 40.0f, "SOFT ATTACK");
            control (kMuffler, Kind::Lever, 915.0f, 188.0f, 22.0f, 38.0f, "MUFFLER");
            control (kSlideTime, Kind::ModKnob, 345.0f, 274.0f, 40.0f, 40.0f, "SLIDE TIME");
            control (kSweepSpeed, Kind::Lever, 445.0f, 272.0f, 22.0f, 38.0f, "SWEEP SPEED");
            control (kAccentSweep, Kind::Lever, 545.0f, 272.0f, 22.0f, 38.0f, "ACC SWEEP");
            control (kHiResonance, Kind::Lever, 630.0f, 272.0f, 22.0f, 38.0f, "HI RESO");
            control (kFilterFm, Kind::ModKnob, 740.0f, 274.0f, 40.0f, 40.0f, "FILTER FM");
            control (kRange, Kind::Lever, 850.0f, 272.0f, 22.0f, 38.0f, "RANGE");

            // ---- the bottom: the sequencer's keys
            button ("clear", Kind::Button, kClearPattern, 0, 95.0f, 415.0f, 72.0f, 34.0f, "PATTERN CLEAR");
            control (kRun, Kind::Toggle, 95.0f, 502.0f, 86.0f, 50.0f, "RUN/STOP");
            lamp ("run.lamp", kRunLight, 0, 38.0f, 456.0f);
            lamp ("gate.lamp", kGateLight, 0, 186.0f, 400.0f, "GATE");
            lamp ("accent.lamp", kAccentLight, 0, 186.0f, 426.0f, "ACCENT");
            lamp ("slide.lamp", kSlideLight, 0, 186.0f, 452.0f, "SLIDE");
            {
                Part p;
                p.id = "length";
                p.kind = Kind::Number;
                p.place = centred (215.0f, 506.0f, 62.0f, 38.0f);
                p.label = "LENGTH";
                list.push_back (p);
            }

            const float white[8] = { 325.0f, 395.0f, 465.0f, 535.0f, 607.0f, 678.0f, 748.0f, 818.0f };
            const int whiteNotes[8] = { 0, 2, 4, 5, 7, 9, 11, 12 };
            for (int i = 0; i < 8; ++i)
            {
                const auto name = "key" + juce::String (whiteNotes[i]);
                button (name, Kind::WhiteKey, kKey, whiteNotes[i], white[i], 506.0f, 46.0f, 52.0f, noteName (whiteNotes[i]));
                lamp (name + ".lamp", kKeyLight, whiteNotes[i], white[i], 460.0f);
            }
            const float black[5] = { 360.0f, 430.0f, 570.0f, 642.0f, 712.0f };
            const int blackNotes[5] = { 1, 3, 6, 8, 10 };
            for (int i = 0; i < 5; ++i)
            {
                const auto name = "key" + juce::String (blackNotes[i]);
                button (name, Kind::BlackKey, kKey, blackNotes[i], black[i], 420.0f, 38.0f, 56.0f, noteName (blackNotes[i]));
                lamp (name + ".lamp", kKeyLight, blackNotes[i], black[i], 376.0f);
            }

            // what the step is, above the four keys that change it, as the instrument prints its time signs there
            button ("note", Kind::Button, kStepNote, 0, 890.0f, 394.0f, 54.0f, 24.0f, "NOTE");
            button ("tie", Kind::Button, kStepTie, 0, 965.0f, 394.0f, 54.0f, 24.0f, "TIE");
            button ("rest", Kind::Button, kStepRest, 0, 1035.0f, 394.0f, 54.0f, 24.0f, "REST");
            lamp ("note.lamp", kNoteLight, 0, 890.0f, 368.0f);
            lamp ("tie.lamp", kTieLight, 0, 965.0f, 368.0f);
            lamp ("rest.lamp", kRestLight, 0, 1035.0f, 368.0f);
            button ("down", Kind::WhiteKey, kStepDown, 0, 890.0f, 506.0f, 46.0f, 52.0f, "DOWN");
            button ("up", Kind::WhiteKey, kStepUp, 0, 965.0f, 506.0f, 46.0f, 52.0f, "UP");
            button ("acc", Kind::WhiteKey, kStepAccent, 0, 1035.0f, 506.0f, 46.0f, 52.0f, "ACCENT");
            button ("sld", Kind::WhiteKey, kStepSlide, 0, 1105.0f, 506.0f, 46.0f, 52.0f, "SLIDE");
            lamp ("down.lamp", kDownLight, 0, 890.0f, 460.0f);
            lamp ("up.lamp", kUpLight, 0, 965.0f, 460.0f);
            lamp ("acc.lamp", kStepAccentLight, 0, 1035.0f, 460.0f);
            lamp ("sld.lamp", kStepSlideLight, 0, 1105.0f, 460.0f);

            button ("back", Kind::Button, kBack, 0, 1215.0f, 415.0f, 72.0f, 34.0f, "BACK");
            button ("next", Kind::Button, kNext, 0, 1215.0f, 502.0f, 86.0f, 50.0f, "WRITE NEXT");

            for (int i = 0; i < 16; ++i)
            {
                Part p;
                p.id = "step" + juce::String (i + 1);
                p.kind = Kind::Step;
                p.place = centred (325.0f + 52.0f * (float) i, 592.0f, 44.0f, 24.0f);
                p.action = kSelectStep;
                p.index = i;
                list.push_back (p);
            }
            return list;
        }
    }

    const std::vector<Part>& parts()
    {
        static const std::vector<Part> list = build();
        return list;
    }

    const Part* partFor (const juce::String& id)
    {
        for (const auto& part : parts())
            if (part.id == id)
                return &part;
        return nullptr;
    }

    int positionsOf (const Part& part)
    {
        if (part.param < 0)
            return 2;
        return juce::roundToInt (info (part.param).maximum - info (part.param).minimum) + 1;
    }

    const char* noteName (int note)
    {
        static const char* const names[13] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C" };
        return names[juce::jlimit (0, 12, note)];
    }
}
