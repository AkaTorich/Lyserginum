#include "preset_page.h"

#include "tab_look.h"

namespace lyserginum::ui
{
    using tab::kPlate;
    using tab::kCell;
    using tab::kText;
    using tab::kValue;
    using tab::kActive;

    namespace
    {
        constexpr int kGroupsShown = 16;
        const char* const kButtonNames[2] = { "SAVE AS", "INIT" };
    }

    PresetPage::PresetPage (LyserginumProcessor& p, Panel& owner) : processor (p), panel (owner)
    {
        setOpaque (true);
        refresh();
    }

    void PresetPage::refresh()
    {
        auto& memory = processor.memory();
        memory.reload();
        groups.clear();
        int index = 0;
        for (const auto& bank : memory.banks())
        {
            // a run of presets of one category is a group; a bank without categories is one group
            juce::String category = "\x01";
            for (const auto& preset : bank.presets)
            {
                if (preset.category != category)
                {
                    category = preset.category;
                    Group group;
                    group.title = category.isNotEmpty() && category != bank.name ? category : bank.name;
                    group.first = index;
                    groups.push_back (group);
                }
                ++groups.back().count;
                ++index;
            }
        }
        // the group that holds the sound on the panel
        for (int g = 0; g < (int) groups.size(); ++g)
            if (processor.presetIndex >= groups[(size_t) g].first && processor.presetIndex < groups[(size_t) g].first + groups[(size_t) g].count)
                shownGroup = g;
        shownGroup = juce::jlimit (0, juce::jmax (0, (int) groups.size() - 1), shownGroup);
        page = juce::jlimit (0, juce::jmax (0, pages() - 1), page);
        repaint();
    }

    int PresetPage::pages() const
    {
        if (groups.empty())
            return 1;
        return juce::jmax (1, (groups[(size_t) shownGroup].count + kColumns * kRows - 1) / (kColumns * kRows));
    }

    juce::Rectangle<float> PresetPage::listArea() const
    {
        const auto all = getLocalBounds().toFloat().reduced ((float) getHeight() * 0.03f);
        return all.withWidth (all.getWidth() * 0.2f);
    }

    juce::Rectangle<float> PresetPage::gridArea() const
    {
        const auto all = getLocalBounds().toFloat().reduced ((float) getHeight() * 0.03f);
        return all.withTrimmedLeft (all.getWidth() * 0.22f).withTrimmedBottom (all.getHeight() * 0.1f);
    }

    juce::Rectangle<float> PresetPage::groupBounds (int index) const
    {
        const auto area = listArea();
        const float row = area.getHeight() / (float) kGroupsShown;
        return { area.getX(), area.getY() + row * (float) (index - groupScroll), area.getWidth(), row };
    }

    juce::Rectangle<float> PresetPage::placeBounds (int index) const
    {
        const auto area = gridArea();
        const float w = area.getWidth() / (float) kColumns, h = area.getHeight() / (float) kRows;
        return { area.getX() + w * (float) (index / kRows), area.getY() + h * (float) (index % kRows), w, h };
    }

    juce::Rectangle<float> PresetPage::buttonBounds (int index) const
    {
        const auto all = getLocalBounds().toFloat().reduced ((float) getHeight() * 0.03f);
        const auto row = all.withTrimmedLeft (all.getWidth() * 0.22f).withTrimmedTop (all.getHeight() * 0.92f);
        const float w = row.getWidth() * 0.16f;
        return { row.getX() + (w + row.getWidth() * 0.01f) * (float) index, row.getY(), w, row.getHeight() };
    }

    void PresetPage::paint (juce::Graphics& g)
    {
        g.fillAll (kPlate);
        const auto& art = panel.art();
        const float font = juce::jmax (10.0f, (float) getHeight() * 0.026f);

        for (int i = groupScroll; i < (int) groups.size() && i < groupScroll + kGroupsShown; ++i)
        {
            const auto cell = groupBounds (i).reduced (2.0f);
            g.setColour (i == shownGroup ? kActive : kCell);
            g.fillRoundedRectangle (cell, 3.0f);
            g.setColour (i == shownGroup ? juce::Colours::white : kValue);
            g.setFont (art.panelFont (font));
            g.drawText (groups[(size_t) i].title.toUpperCase(), cell.reduced (font * 0.6f, 0.0f), juce::Justification::centredLeft, true);
        }

        if (! groups.empty())
        {
            const auto& group = groups[(size_t) shownGroup];
            const int perPage = kColumns * kRows;
            for (int i = 0; i < perPage; ++i)
            {
                const int place = page * perPage + i;
                if (place >= group.count)
                    break;
                const int index = group.first + place;
                const auto* preset = processor.memory().presetAt (index);
                if (preset == nullptr)
                    continue;
                const auto cell = placeBounds (i).reduced (2.0f);
                const bool current = index == processor.presetIndex;
                g.setColour (current ? kActive : kCell);
                g.fillRoundedRectangle (cell, 3.0f);
                g.setColour (kValue.withAlpha (0.5f));
                g.setFont (art.panelFont (font * 0.8f));
                g.drawText (juce::String (place + 1), cell.withWidth (font * 2.4f), juce::Justification::centredRight, false);
                g.setColour (current ? juce::Colours::white : kText);
                g.setFont (art.panelFont (font));
                g.drawText (preset->name, cell.withTrimmedLeft (font * 3.0f), juce::Justification::centredLeft, true);
            }
            if (pages() > 1)
            {
                g.setColour (kValue);
                g.setFont (art.panelFont (font * 0.9f));
                g.drawText ("PAGE " + juce::String (page + 1) + " / " + juce::String (pages()),
                            buttonBounds (4), juce::Justification::centredLeft, false);
            }
        }

        for (int i = 0; i < 2; ++i)
        {
            const auto cell = buttonBounds (i);
            g.setColour (kCell);
            g.fillRoundedRectangle (cell, 3.0f);
            g.setColour (kValue.withAlpha (0.5f));
            g.drawRoundedRectangle (cell, 3.0f, 1.0f);
            g.setColour (kText);
            g.setFont (art.panelFont (font));
            g.drawText (kButtonNames[i], cell, juce::Justification::centred, false);
        }
        seenPreset = processor.presetIndex;
    }

    void PresetPage::clickPreset (int group, int place)
    {
        if (group < 0 || group >= (int) groups.size() || place < 0 || place >= groups[(size_t) group].count)
            return;
        shownGroup = group;
        processor.loadPreset (groups[(size_t) group].first + place);
        repaint();
    }

    void PresetPage::mouseDown (const juce::MouseEvent& e)
    {
        for (int i = groupScroll; i < (int) groups.size() && i < groupScroll + kGroupsShown; ++i)
            if (groupBounds (i).contains (e.position))
            {
                shownGroup = i;
                page = 0;
                repaint();
                return;
            }
        if (gridArea().contains (e.position) && ! groups.empty())
        {
            for (int i = 0; i < kColumns * kRows; ++i)
                if (placeBounds (i).contains (e.position))
                {
                    clickPreset (shownGroup, page * kColumns * kRows + i);
                    return;
                }
        }
        if (buttonBounds (0).contains (e.position) && onAskName)
        {
            const juce::Component::SafePointer<PresetPage> safe (this);
            onAskName ([safe] (const juce::String& name)
            {
                if (safe != nullptr)
                {
                    safe->processor.savePreset (name);
                    safe->refresh();
                }
            });
        }
        else if (buttonBounds (1).contains (e.position))
        {
            processor.setSound (plainSound());
            processor.presetName = "Init";
            processor.presetIndex = -1;
            repaint();
        }
    }

    void PresetPage::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        if (wheel.deltaY == 0.0f)
            return;
        const int step = wheel.deltaY > 0.0f ? -1 : 1;
        if (listArea().contains (e.position))
            groupScroll = juce::jlimit (0, juce::jmax (0, (int) groups.size() - kGroupsShown), groupScroll + step);
        else
            page = juce::jlimit (0, pages() - 1, page + step);
        repaint();
    }
}
