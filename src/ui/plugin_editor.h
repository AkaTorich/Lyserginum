// Lyserginum: the window. A strip over the panel switches three tabs: SYNTH (the panel), ARP (the arpeggiator with
// the Melody Atoms generators, a piano roll, accents and slides: Code\Libraries\Arpeggiator) and PRESETS (the memory,
// Code\Libraries\PresetMenu); the strip's right end shows the PRESETS tab's messages. The panel is built from the list of parts (layout.h): one component
// a part, placed where the built-in look or the skin puts it. The panel without its moving parts is one still
// picture, drawn once for the window's size; fifteen times a second the timer lets every part compare what it shows
// with what it should show, and only what changed is painted again.
// The step sequencer is written as on the instrument: a step is chosen (its button in the bottom row, BACK, NEXT),
// a key gives it its note and moves on to the next step, DOWN / UP / ACCENT / SLIDE and NOTE / TIE / REST change the
// chosen step; the lamps show what it holds.
// A click on the display opens the memory's menu: presets, patterns, the skin, the accent velocity.
#pragma once

#include "controls.h"
#include "plugin/plugin_processor.h"

#include "arpeggiator/arp_page.h"
#include "presetmenu/preset_page.h"

namespace lyserginum::ui
{
    class LyserginumEditor : public juce::AudioProcessorEditor,
                             public Panel,
                             private juce::Timer
    {
    public:
        explicit LyserginumEditor (LyserginumProcessor&);
        ~LyserginumEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;

        // Panel
        void paintBehind (juce::Graphics&, juce::Component&) override;
        const Art& art() const override                 { return panelArt; }
        void touched (int param) override;

        // For the checks
        void showTab (int tab);
        void chooseSkin (const juce::String& name);     // empty: the built-in look
        juce::File exportSkinTemplate();
        juce::PopupMenu memoryMenu();
        arpeggiator::ArpPage& arpPage()                 { return *arp; }
        presetmenu::PresetPage& presetPage()            { return *presets; }
        void press (const juce::String& partId);        // as a click on that button, key or step
        // what the window has drawn so far: whole-window paints, parts painted, still pictures made, skins read
        static std::atomic<int> windowPaints, partPaints, backdropsMade, skinsRead;

    private:
        enum { kSynthTab, kArpTab, kPresetTab, kNumTabs };

        void timerCallback() override;
        void makeBackdrop();
        void act (const Part& part);                    // a button went down
        void letGo (const Part& part);                  // and came up
        void syncConsole();
        static int switchOf (const Part& part);
        juce::Rectangle<int> tabBounds (int tab) const;
        juce::Rectangle<int> messageBounds() const;     // the strip's right end
        void menuChosen (int item);
        void askName (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done);
        static juce::String savedSkin();
        static void rememberSkin (const juce::String& name);

        LyserginumProcessor& processor;
        Art panelArt;
        std::unique_ptr<Skin> skin;
        juce::int64 skinStamp = 0;

        juce::Image backdrop;
        float backdropScale = 0.0f, scale = 1.0f;
        juce::Point<int> origin;                        // the panel's corner in the window: under the tab strip

        // the parts, each kind in its own list; `all` holds every one of them in the order of the list of parts
        std::vector<std::unique_ptr<ParamControl>> paramControls;
        std::vector<std::unique_ptr<PushButton>> buttons;
        std::vector<std::unique_ptr<LampLight>> lamps;
        std::vector<std::unique_ptr<StepButton>> steps;
        std::unique_ptr<NumberWindow> length;
        std::unique_ptr<Display> display;
        std::vector<PartComponent*> all;
        std::unique_ptr<arpeggiator::ArpPage> arp;
        std::unique_ptr<presetmenu::PresetPage> presets;

        int tab = kSynthTab, ticks = 0, touchedParam = -1, touchedTicks = 0, seenState = -1, seenPreset = -2;
        int seenMessages = 0, messageTicks = 0;         // the PRESETS tab's message: shown for two seconds

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LyserginumEditor)
    };
}
