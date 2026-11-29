// LyserginumTest --window [seconds]: the load as it is in a host with the window open.
// The plugin's window is put on the screen with the skin chosen in the settings, a thread plays a line in real time
// (sixteenths at 140 from keys: accents by velocity, slides by overlap; blocks of 256), and ten presets are played
// in turn, each for the given time (15 s unless told). For each: what the sound took of one core, what the window's
// thread took, and what the window drew (whole-window paints, parts painted, still pictures made, skins read).
// Then the step sequencer is run for the same time, so that the row of steps moves.
#include "plugin/plugin_processor.h"
#include "ui/plugin_editor.h"

#include <chrono>
#include <cstdio>
#include <thread>

extern "C" __declspec (dllimport) int __stdcall GetThreadTimes (void*, unsigned long long*, unsigned long long*, unsigned long long*, unsigned long long*);
extern "C" __declspec (dllimport) void* __stdcall GetCurrentThread();

using namespace lyserginum;

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 256;

    // seconds of processor time this thread has used
    double threadSeconds()
    {
        unsigned long long created = 0, ended = 0, kernel = 0, user = 0;
        GetThreadTimes (GetCurrentThread(), &created, &ended, &kernel, &user);
        return (double) (kernel + user) * 1e-7;
    }

    class LinePlayer : public juce::Thread
    {
    public:
        explicit LinePlayer (LyserginumProcessor& p) : juce::Thread ("player"), processor (p) {}

        std::atomic<double> used { 0.0 };           // seconds spent inside processBlock so far
        std::atomic<double> worst { 0.0 };          // the longest single block since it was last cleared
        std::atomic<bool> keys { true };            // play the line from keys (off: only the step sequencer sounds)
        std::atomic<bool> awake { false };          // spin until the next block instead of sleeping

        void run() override
        {
            juce::AudioBuffer<float> buffer (2, kBlock);
            const int stepLength = (int) (kRate * 60.0 / 140.0 / 4.0), gateLength = stepLength * 7 / 12;
            long position = 0;
            int lastNote = -1;
            const auto start = std::chrono::steady_clock::now();
            while (! threadShouldExit())
            {
                juce::MidiBuffer midi;
                for (int i = 0; i < kBlock; ++i)
                {
                    const long at = position + i;
                    const int step = (int) (at / stepLength), inStep = (int) (at % stepLength);
                    const int note = 36 + (step * 5) % 13;
                    if (! keys.load())
                    {
                        if (lastNote >= 0)
                        {
                            midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), i);
                            lastNote = -1;
                        }
                        continue;
                    }
                    if (inStep == 0)
                    {
                        midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (step % 3 == 0 ? 120 : 80)), i);
                        if (lastNote >= 0 && lastNote != note)
                            midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), i);
                        lastNote = note;
                    }
                    else if (inStep == gateLength && step % 4 != 1 && lastNote >= 0)
                    {
                        midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), i);
                        lastNote = -1;
                    }
                }
                // timed as a host times it: how long the block took, against how long the block lasts
                const auto before = std::chrono::steady_clock::now();
                processor.processBlock (buffer, midi);
                const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - before).count();
                position += kBlock;
                used.store (used.load() + took);
                if (took > worst.load())
                    worst.store (took);
                // real time: wait until this block's moment has come
                const auto due = start + std::chrono::duration<double> ((double) position / kRate);
                if (awake.load())
                    while (std::chrono::steady_clock::now() < due && ! threadShouldExit()) {}    // no sleep: the core stays at speed
                else
                    std::this_thread::sleep_until (due);
            }
        }

    private:
        LyserginumProcessor& processor;
    };
}

int windowLoad (double seconds, bool awake)
{
    LyserginumProcessor processor;
    processor.setPlayConfigDetails (0, 2, kRate, kBlock);
    processor.prepareToPlay (kRate, kBlock);

    std::unique_ptr<juce::AudioProcessorEditor> window (processor.createEditor());
    auto* editor = dynamic_cast<ui::LyserginumEditor*> (window.get());
    if (editor == nullptr)
        return 1;
    editor->addToDesktop (juce::ComponentPeer::windowHasTitleBar);
    editor->setVisible (true);
    editor->toFront (false);
    std::printf ("the window %d x %d, the skin: %s\n", editor->getWidth(), editor->getHeight(),
                 editor->art().skin() != nullptr ? editor->art().skin()->name.toRawUTF8() : "built-in");

    LinePlayer player (processor);
    player.awake.store (awake);
    if (awake)
        std::printf ("the sound's thread stays awake between blocks\n");
    player.startThread();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (1000);        // the first pictures drawn

    auto measure = [&] (const juce::String& what)
    {
        const double audioBefore = player.used.load(), windowBefore = threadSeconds();
        const int paints = ui::LyserginumEditor::windowPaints.load(), parts = ui::LyserginumEditor::partPaints.load(),
                  stills = ui::LyserginumEditor::backdropsMade.load(), skins = ui::LyserginumEditor::skinsRead.load();
        player.worst.store (0.0);
        const auto start = std::chrono::steady_clock::now();
        juce::MessageManager::getInstance()->runDispatchLoopUntil ((int) (seconds * 1000.0));
        const double wall = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
        std::printf ("%-18s sound %5.2f %% (worst block %5.1f %%), window %5.2f %% of one core; drawn: %d whole windows, %d parts, %d still pictures, %d skins read\n",
                     what.toRawUTF8(), 100.0 * (player.used.load() - audioBefore) / wall, 100.0 * player.worst.load() / (kBlock / kRate),
                     100.0 * (threadSeconds() - windowBefore) / wall,
                     ui::LyserginumEditor::windowPaints.load() - paints, ui::LyserginumEditor::partPaints.load() - parts,
                     ui::LyserginumEditor::backdropsMade.load() - stills, ui::LyserginumEditor::skinsRead.load() - skins);
        std::fflush (stdout);
    };

    const int count = processor.memory().presetCount();
    for (int i = 0; i < 10; ++i)
    {
        const int index = (i * 26 + 3) % juce::jmax (1, count);
        processor.loadPreset (index);
        measure (processor.presetName);
    }

    // the step sequencer running on its own clock: the row of steps and the key lamps move
    player.keys.store (false);
    setParam (processor.state(), kSync, 1.0f);
    setParam (processor.state(), kRun, 1.0f);
    measure ("step sequencer");
    setParam (processor.state(), kRun, 0.0f);
    measure ("nothing playing");

    player.stopThread (2000);
    window.reset();
    return 0;
}
