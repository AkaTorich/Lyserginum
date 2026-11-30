#include "plugin_editor.h"

#include "tab_look.h"

#include "skinlib/skin_file.h"

namespace lyserginum::ui
{
    namespace
    {
        constexpr int kTimerHz = 15;
        constexpr int kTouchedTicks = 22;               // how long the display shows a moved control: 1.5 s
        constexpr int kMessageTicks = 30;               // how long the strip shows a message of the PRESETS tab: 2 s
        constexpr int kSkinCheckTicks = 30;             // the skin's folder is looked at every 2 s
        constexpr float kMinScale = 0.6f, kMaxScale = 2.0f;
        const char* const kTabNames[] = { "SYNTH", "ARP", "PRESETS" };

        // the menu's items
        enum
        {
            kSavePreset = 1, kSavePattern, kExportSkin, kPrecisionNormal, kPrecisionHigh, kBuiltInSkin = 10, kFirstSkin = 11,
            kFirstVelocity = 200, kFirstPreset = 1000, kFirstPattern = 100000
        };
        const int kVelocities[] = { 64, 80, 96, 100, 110, 120, 127 };

        juce::File settingsFile()
        {
            return dataFolder().getChildFile ("settings.xml");
        }
    }

    std::atomic<int> LyserginumEditor::windowPaints { 0 }, LyserginumEditor::partPaints { 0 }, LyserginumEditor::backdropsMade { 0 },
                     LyserginumEditor::skinsRead { 0 };

    LyserginumEditor::LyserginumEditor (LyserginumProcessor& p)
        : juce::AudioProcessorEditor (p), processor (p)
    {
        setOpaque (true);
        for (const auto& part : parts())
        {
            PartComponent* made = nullptr;
            switch (part.kind)
            {
                case Kind::BigKnob:
                case Kind::Knob:
                case Kind::Lever:
                case Kind::Toggle:
                case Kind::Selector:
                    paramControls.push_back (std::make_unique<ParamControl> (*this, processor.state(), part));
                    made = paramControls.back().get();
                    break;
                case Kind::Button:
                case Kind::WhiteKey:
                case Kind::BlackKey:
                    buttons.push_back (std::make_unique<PushButton> (*this, part));
                    buttons.back()->onClick = [this, part] { act (part); };
                    buttons.back()->onRelease = [this, part] { letGo (part); };
                    made = buttons.back().get();
                    break;
                case Kind::Lamp:
                    lamps.push_back (std::make_unique<LampLight> (*this, part));
                    made = lamps.back().get();
                    break;
                case Kind::Step:
                    steps.push_back (std::make_unique<StepButton> (*this, part));
                    steps.back()->onClick = [this, part] { act (part); };
                    made = steps.back().get();
                    break;
                case Kind::Number:
                    length = std::make_unique<NumberWindow> (*this, part);
                    length->onChange = [this] (int) {};
                    made = length.get();
                    break;
                case Kind::Display:
                    display = std::make_unique<Display> (*this, part);
                    display->onClick = [this]
                    {
                        const juce::Component::SafePointer<LyserginumEditor> safe (this);
                        // drawn inside the plugin's own window, as in the rest of the line: a menu in a window
                        // of its own flickers in a host
                        memoryMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (display.get()).withParentComponent (this),
                                                    [safe] (int item)
                                                    {
                                                        if (safe != nullptr && item != 0)
                                                            safe->menuChosen (item);
                                                    });
                    };
                    made = display.get();
                    break;
            }
            if (made != nullptr)
            {
                addAndMakeVisible (*made);
                all.push_back (made);
            }
        }

        // the ARP and PRESETS tabs, the libraries' own, in the panel's lettering and the instrument's colours; the ARP
        // tab with ACCENT and SLIDE: a note at or above the ACCENT VELOCITY of the display's menu is accented
        const auto font = [this] (float height) { return panelArt.panelFont (height); };
        arpeggiator::Host arpHost;
        arpHost.sequencer = &processor.arp();
        arpHost.dataFolder = dataFolder();
        arpHost.extension = ".lyserginumarp";
        arpHost.colours = tab::arpColours();
        arpHost.font = font;
        arpHost.articulation = true;
        arpHost.accentVelocity = [this]
        {
            return juce::roundToInt (processor.state().getRawParameterValue (paramId (kAccentVelocity))->load());
        };
        arp = std::make_unique<arpeggiator::ArpPage> (arpHost);
        addChildComponent (*arp);
        presets = std::make_unique<presetmenu::PresetPage> (processor, presetmenu::Look { tab::presetColours(), font });
        presets->onLoaded = [this] { timerCallback(); };
        addChildComponent (*presets);
        seenMessages = processor.messages;

        setResizable (true, true);
        if (processor.editorWidth.load() > 0)           // opened again: the size it had
            setSize (processor.editorWidth.load(), 10);
        chooseSkin (savedSkin());
        showTab (juce::jlimit (0, (int) kNumTabs - 1, processor.shownTab.load()));
        timerCallback();                                // everything shows its value from the first picture on
        startTimerHz (kTimerHz);
    }

    LyserginumEditor::~LyserginumEditor()
    {
        stopTimer();
    }

    // ---- the look ----

    juce::String LyserginumEditor::savedSkin()
    {
        if (const auto xml = juce::parseXML (settingsFile()))
            return xml->getStringAttribute ("skin");
        return {};
    }

    void LyserginumEditor::rememberSkin (const juce::String& name)
    {
        juce::XmlElement xml ("Lyserginum");
        xml.setAttribute ("skin", name);
        settingsFile().getParentDirectory().createDirectory();
        xml.writeTo (settingsFile());
    }

    void LyserginumEditor::chooseSkin (const juce::String& name)
    {
        std::unique_ptr<Skin> loaded;
        if (name.isNotEmpty())
        {
            loaded = Skin::load (Skin::skinsFolder().getChildFile (name));
            ++skinsRead;
        }
        panelArt.setSkin (loaded.get());
        skin = std::move (loaded);
        skinStamp = skin != nullptr ? Skin::stampOf (skin->folder) : 0;
        backdrop = {};

        // the window keeps the panel's proportions, whatever the skin's units are
        const float w = panelArt.width(), h = panelArt.height() + (float) kTabStrip;
        const float now = getWidth() > 0 ? (float) getWidth() / w : 1.0f;
        if (auto* limits = getConstrainer())
        {
            limits->setFixedAspectRatio ((double) w / (double) h);
            limits->setSizeLimits (juce::roundToInt (w * kMinScale), juce::roundToInt (h * kMinScale),
                                   juce::roundToInt (w * kMaxScale), juce::roundToInt (h * kMaxScale));
        }
        setSize (juce::roundToInt (w * now), juce::roundToInt (h * now));
        resized();
        showTab (tab);                                  // a skin may hide parts
        repaint();
    }

    juce::File LyserginumEditor::exportSkinTemplate()
    {
        // a new folder every time: what is being drawn in an older one is never written over
        const auto folder = skinlib::newTemplateFolder (dataFolder());
        return exportSkin (folder) ? folder : juce::File();
    }

    void LyserginumEditor::makeBackdrop()
    {
        // drawn in the screen's own pixels, so it stays sharp on a scaled display
        const float pixels = scale * (float) juce::Component::getApproximateScaleFactorForComponent (this);
        if (backdrop.isValid() && pixels == backdropScale)
            return;
        backdropScale = pixels;
        backdrop = panelArt.backdrop (pixels);
        ++backdropsMade;
    }

    void LyserginumEditor::paintBehind (juce::Graphics& g, juce::Component& component)
    {
        makeBackdrop();
        ++partPaints;
        const auto area = component.getBounds() - origin;
        const float ratio = backdropScale / scale;
        g.setOpacity (1.0f);                            // a picture is drawn as strongly as the last colour set
        g.drawImage (backdrop, 0, 0, component.getWidth(), component.getHeight(),
                     juce::roundToInt ((float) area.getX() * ratio), juce::roundToInt ((float) area.getY() * ratio),
                     juce::roundToInt ((float) area.getWidth() * ratio), juce::roundToInt ((float) area.getHeight() * ratio));
    }

    // ---- the window ----

    juce::Rectangle<int> LyserginumEditor::tabBounds (int index) const
    {
        const int width = juce::roundToInt (96.0f * scale);
        return { juce::roundToInt (10.0f * scale) + index * width, 0, width, origin.y };
    }

    juce::Rectangle<int> LyserginumEditor::messageBounds() const
    {
        const int left = tabBounds (kNumTabs - 1).getRight() + juce::roundToInt (20.0f * scale);
        return { left, 0, juce::jmax (0, getWidth() - left - juce::roundToInt (14.0f * scale)), origin.y };
    }

    void LyserginumEditor::paint (juce::Graphics& g)
    {
        ++windowPaints;
        // the strip of tabs
        g.setColour (tab::kStrip);
        g.fillRect (0, 0, getWidth(), origin.y);
        g.setFont (panelArt.panelFont (12.0f * scale).withExtraKerningFactor (0.12f));
        for (int i = 0; i < kNumTabs; ++i)
        {
            const auto area = tabBounds (i);
            if (i == tab)
            {
                g.setColour (tab::kPlate);
                g.fillRect (area.withTrimmedTop (juce::roundToInt (3.0f * scale)));
                g.setColour (tab::kActive);
                g.fillRect (area.withHeight (juce::roundToInt (3.0f * scale)));
            }
            g.setColour (i == tab ? tab::kText : tab::kValue.withAlpha (0.6f));
            g.drawText (kTabNames[i], area, juce::Justification::centred, false);
        }
        if (messageTicks > 0)
        {
            g.setColour (tab::kActive);
            g.drawText (processor.message.toUpperCase(), messageBounds(), juce::Justification::centredRight, true);
        }

        if (tab == kSynthTab)
        {
            makeBackdrop();
            g.setOpacity (1.0f);
            g.drawImage (backdrop, juce::Rectangle<float> ((float) origin.x, (float) origin.y,
                                                           panelArt.width() * scale, panelArt.height() * scale));
        }
    }

    void LyserginumEditor::resized()
    {
        scale = (float) getWidth() / panelArt.width();
        origin = { 0, juce::roundToInt ((float) kTabStrip * scale) };
        for (auto* component : all)
        {
            const Place at = panelArt.place (component->part());
            component->setBounds (juce::Rectangle<float> (at.getX() * scale, at.getY() * scale, at.getWidth() * scale, at.getHeight() * scale)
                                      .translated ((float) origin.x, (float) origin.y).toNearestInt());
        }
        if (arp != nullptr)
            arp->setBounds (0, origin.y, getWidth(), getHeight() - origin.y);
        if (presets != nullptr)
            presets->setBounds (0, origin.y, getWidth(), getHeight() - origin.y);
        processor.editorWidth.store (getWidth());
    }

    void LyserginumEditor::showTab (int index)
    {
        tab = juce::jlimit (0, (int) kNumTabs - 1, index);
        processor.shownTab.store (tab);
        const bool synth = tab == kSynthTab;
        for (auto* component : all)
            component->setVisible (synth && ! panelArt.hidden (component->part()));
        if (arp != nullptr)
            arp->setVisible (tab == kArpTab);
        if (presets != nullptr)
        {
            if (tab == kPresetTab)
                presets->refresh();
            presets->setVisible (tab == kPresetTab);
        }
        repaint();
    }

    void LyserginumEditor::mouseDown (const juce::MouseEvent& e)
    {
        for (int i = 0; i < kNumTabs; ++i)
            if (tabBounds (i).contains (e.getPosition()))
                showTab (i);
    }

    void LyserginumEditor::touched (int param)
    {
        touchedParam = param;
        touchedTicks = kTouchedTicks;
    }

    // ---- the buttons ----

    void LyserginumEditor::press (const juce::String& partId)
    {
        if (const auto* part = partFor (partId))
        {
            act (*part);
            letGo (*part);
        }
    }

    // The instrument's switch a part stands for, -1 for the parts that are not its sequencer's
    int LyserginumEditor::switchOf (const Part& part)
    {
        switch (part.action)
        {
            case kClearPattern: return Console303::kClear;
            case kPitchMode:    return Console303::kPitch;
            case kFunction:     return Console303::kFunction;
            case kTimeMode:     return Console303::kTime;
            case kBack:         return Console303::kBack;
            case kNext:         return Console303::kTap;
            case kStepDown:     return Console303::kDown;
            case kStepUp:       return Console303::kUp;
            case kStepAccent:   return Console303::kAccent;
            case kStepSlide:    return Console303::kSlide;
            case kKey:          return Console303::kKey + part.index;
            default:            return -1;
        }
    }

    void LyserginumEditor::syncConsole()
    {
        processor.console().setKnobs (juce::roundToInt (processor.state().getRawParameterValue (paramId (kSeqMode))->load()),
                                      juce::roundToInt (processor.state().getRawParameterValue (paramId (kTrack))->load()));
    }

    void LyserginumEditor::act (const Part& part)
    {
        switch (part.action)
        {
            case kPresetPrevious:   processor.stepPreset (-1); return;
            case kPresetNext:       processor.stepPreset (1); return;
            case kPatternPrevious:  processor.stepPatternBy (-1); break;
            case kPatternNext:      processor.stepPatternBy (1); break;
            default:
                // the sequencer's switches work as the instrument's do (seq/console303.cpp)
                if (const int sw = switchOf (part); sw >= 0)
                {
                    syncConsole();
                    processor.console().press (sw);
                }
                break;
        }
        timerCallback();
    }

    void LyserginumEditor::letGo (const Part& part)
    {
        if (const int sw = switchOf (part); sw >= 0)
        {
            syncConsole();
            processor.console().release (sw);
            timerCallback();
        }
    }

    void LyserginumEditor::timerCallback()
    {
        ++ticks;
        const int state = processor.stateVersion.load();
        if (state != seenState)
        {
            seenState = state;
            arp->loadFromSequencer();
        }

        if (tab == kSynthTab)
        {
            for (auto& control : paramControls)
                control->sync();

            syncConsole();
            const bool running = processor.state().getRawParameterValue (paramId (kRun))->load() > 0.5f;
            const int count = running ? processor.link().playingCount.load() : processor.console().steps();
            const int sounding = processor.currentStep();
            const auto lit = processor.console().lamps ((ticks / 3) % 2 == 0);

            for (auto& lamp : lamps)
            {
                const auto& part = lamp->part();
                bool on = false;
                switch (part.light)
                {
                    case kGateLight:        on = processor.gateLight.load (std::memory_order_relaxed); break;
                    case kAccentLight:      on = processor.accentLight.load (std::memory_order_relaxed); break;
                    case kSlideLight:       on = processor.slideLight.load (std::memory_order_relaxed); break;
                    case kRunLight:         on = running; break;
                    case kKeyLight:         on = lit.key[juce::jlimit (0, 12, part.index)]; break;
                    case kDownLight:        on = lit.down; break;
                    case kUpLight:          on = lit.up; break;
                    case kStepAccentLight:  on = lit.accent; break;
                    case kStepSlideLight:   on = lit.slide; break;
                    case kPitchModeLight:   on = lit.pitch; break;
                    case kNormalModeLight:  on = lit.normal; break;
                    case kTimeModeLight:    on = lit.time; break;
                    default: break;
                }
                lamp->set (on);
            }
            for (auto& stepButton : steps)
            {
                const int index = stepButton->part().index;
                stepButton->set (index == sounding ? Art::kStepSounding : Art::kStepPlain, index >= count);
            }
            if (length != nullptr)
                length->set (count);

            if (display != nullptr)
            {
                if (touchedTicks > 0 && touchedParam >= 0)
                {
                    --touchedTicks;
                    display->setLines (info (touchedParam).shown,
                                       valueText (touchedParam, processor.state().getRawParameterValue (paramId (touchedParam))->load()));
                }
                else
                    display->setLines (processor.soundName, processor.console().status());
            }
        }

        // a message of the PRESETS tab: on the strip's right end for two seconds
        if (processor.messages != seenMessages)
        {
            seenMessages = processor.messages;
            messageTicks = kMessageTicks;
            repaint (messageBounds());
        }
        else if (messageTicks > 0 && --messageTicks == 0)
            repaint (messageBounds());

        // the PRESETS tab marks the sound on the panel, however it was loaded
        if (processor.presetIndex != seenPreset)
        {
            seenPreset = processor.presetIndex;
            if (tab == kPresetTab)
                presets->repaint();
        }

        // a skin being drawn: a picture written into its folder shows at once
        if (skin != nullptr && ticks % kSkinCheckTicks == 0 && Skin::stampOf (skin->folder) != skinStamp)
            chooseSkin (skin->folder.getFileName());
    }

    // ---- the memory's menu ----

    juce::PopupMenu LyserginumEditor::memoryMenu()
    {
        auto& memory = processor.memory();
        processor.reloadPatterns();

        juce::PopupMenu menu, presetsMenu, patterns, skins, velocities;
        for (int bank = 0; bank < memory.numBanks(); ++bank)
        {
            // a bank's presets, under its categories when it files them under several
            juce::PopupMenu bankMenu;
            const auto categories = memory.categories (bank);
            auto addPlaces = [&] (juce::PopupMenu& to, int first, int count)
            {
                for (int place = first; place < first + count; ++place)
                {
                    const int index = memory.indexOf (bank, place);
                    to.addItem (kFirstPreset + index, memory.get (index).name, true, index == processor.presetIndex);
                }
            };
            if (categories.empty())
                addPlaces (bankMenu, 0, memory.bankSize (bank));
            for (const auto& category : categories)
            {
                juce::PopupMenu places;
                addPlaces (places, category.first, category.count);
                bankMenu.addSubMenu (category.title.isNotEmpty() ? category.title : memory.bankName (bank), places);
            }
            presetsMenu.addSubMenu (memory.bankName (bank), bankMenu);
        }
        menu.addSubMenu ("Presets", presetsMenu);
        menu.addItem (kSavePreset, "Save Preset As...");
        menu.addSeparator();

        int pattern = 0;
        for (const auto& stored : processor.patterns())
        {
            patterns.addItem (kFirstPattern + pattern, stored.name, true, pattern == processor.patternIndex);
            ++pattern;
        }
        menu.addSubMenu ("Patterns", patterns);
        menu.addItem (kSavePattern, "Save Pattern As...");
        menu.addSeparator();

        const auto names = Skin::available();
        skins.addItem (kBuiltInSkin, "Built-in", true, skin == nullptr);
        for (int i = 0; i < names.size(); ++i)
            skins.addItem (kFirstSkin + i, names[i], true, skin != nullptr && skin->folder.getFileName() == names[i]);
        menu.addSubMenu ("Skin", skins);
        menu.addItem (kExportSkin, "Export Skin");

        const int velocity = juce::roundToInt (processor.state().getRawParameterValue (paramId (kAccentVelocity))->load());
        for (int i = 0; i < (int) std::size (kVelocities); ++i)
            velocities.addItem (kFirstVelocity + i, juce::String (kVelocities[i]), true, kVelocities[i] == velocity);
        menu.addSubMenu ("Accent Velocity", velocities);

        // how finely the model is stepped: the same circuit either way, High costs twice the work
        juce::PopupMenu precision;
        precision.addItem (kPrecisionNormal, "Normal", true, processor.precision.load() == 0);
        precision.addItem (kPrecisionHigh, "High", true, processor.precision.load() != 0);
        menu.addSubMenu ("Precision", precision);
        return menu;
    }

    void LyserginumEditor::askName (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done)
    {
        auto* window = new juce::AlertWindow (title, {}, juce::MessageBoxIconType::NoIcon, this);
        window->addTextEditor ("name", initial);
        window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        const juce::Component::SafePointer<juce::AlertWindow> safe (window);
        window->enterModalState (true, juce::ModalCallbackFunction::create (
            [safe, done] (int result)
            {
                if (result == 1 && safe != nullptr)
                {
                    const auto name = safe->getTextEditorContents ("name").trim();
                    if (name.isNotEmpty())
                        done (name);
                }
            }), true);
    }

    void LyserginumEditor::menuChosen (int item)
    {
        const juce::Component::SafePointer<LyserginumEditor> safe (this);
        if (item >= kFirstPattern)
            processor.loadPattern (item - kFirstPattern);
        else if (item >= kFirstPreset)
            processor.loadPreset (item - kFirstPreset);
        else if (item >= kFirstVelocity)
            setParam (processor.state(), kAccentVelocity, (float) kVelocities[juce::jlimit (0, (int) std::size (kVelocities) - 1, item - kFirstVelocity)]);
        else if (item >= kFirstSkin)
        {
            const auto names = Skin::available();
            if (item - kFirstSkin < names.size())
            {
                rememberSkin (names[item - kFirstSkin]);
                chooseSkin (names[item - kFirstSkin]);
            }
        }
        else if (item == kBuiltInSkin)
        {
            rememberSkin ({});
            chooseSkin ({});
        }
        else if (item == kSavePreset)
            askName ("Save Preset", processor.soundName, [safe] (const juce::String& name)
            {
                if (safe != nullptr)
                {
                    safe->processor.savePreset (name);
                    safe->processor.say ("Saved to User");
                }
            });
        else if (item == kSavePattern)
            askName ("Save Pattern", processor.patternName, [safe] (const juce::String& name) { if (safe != nullptr) safe->processor.savePattern (name); });
        else if (item == kPrecisionNormal || item == kPrecisionHigh)
            processor.precision.store (item == kPrecisionHigh ? 1 : 0);
        else if (item == kExportSkin)
        {
            const auto folder = exportSkinTemplate();
            if (folder != juce::File())
                folder.revealToUser();
        }
    }
}
