// Lyserginum: the PRESETS tab. Down the left stand the groups: a bank's categories (the factory bank has eight), or the
// bank itself when its presets have none. The shown group's presets fill four columns; a click loads one, the wheel
// turns the pages when a group has more than fit. Under them: SAVE AS (the panel's sound under a new name, into the
// User bank) and INIT (the plain sound, put on the panel; the memory is not touched).
#pragma once

#include "controls.h"
#include "plugin/plugin_processor.h"

namespace lyserginum::ui
{
    class PresetPage : public juce::Component
    {
    public:
        PresetPage (LyserginumProcessor&, Panel&);

        void refresh();                             // the memory is read again (a preset was saved, the tab shown)
        std::function<void (std::function<void (const juce::String&)>)> onAskName;     // the window asks for a name

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

        // For the checks
        int groupCount() const                      { return (int) groups.size(); }
        void clickPreset (int group, int place);

    private:
        struct Group
        {
            juce::String title;
            int first = 0, count = 0;               // places in the row of all presets
        };

        static constexpr int kColumns = 4, kRows = 16;

        juce::Rectangle<float> listArea() const;
        juce::Rectangle<float> gridArea() const;
        juce::Rectangle<float> groupBounds (int index) const;
        juce::Rectangle<float> placeBounds (int index) const;      // on the shown page
        juce::Rectangle<float> buttonBounds (int index) const;     // 0 SAVE AS, 1 INIT
        int pages() const;

        LyserginumProcessor& processor;
        Panel& panel;
        std::vector<Group> groups;
        int shownGroup = 0, page = 0, groupScroll = 0, seenPreset = -2;
    };
}
