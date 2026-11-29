// Lyserginum: where the host asks for the plugin. Kept out of the test program, which makes the processor itself.
#include "plugin_processor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new lyserginum::LyserginumProcessor();
}
