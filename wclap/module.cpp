/*
    One of the MDA plugins as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. MDA_HEADLESS leaves out the
    editor, which is ui.wasm (editor.cpp). Beside parameters and states the page only gets the sample rate.
*/

#include <JuceHeader.h>

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include "rate.h"

#include "PluginProcessor.h"

#include <cmath>

namespace
{
struct Page final : wclap_juce::PageExtension
{
    void opened() override { sent = 0.0; }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        if (const auto rate = processor.getSampleRate(); rate > 0.0 && rate != sent)
        {
            send (kSampleRate, &rate, sizeof (rate));
            sent = rate;
        }
    }

    double sent = 0.0;
};

/** The original's processor between two guards: one bad sample must not come out as a burst, or stay in a filter. On both sides, what isn't
    a finite number becomes 0 and the rest stays within 100 (+40 dBFS), below that nothing changes. When it happens to the output, the
    plugin's state is cleared. plugin.cpp creates this one, see CMakeLists.txt. */
struct GuardedPlugin final : MDA_PROCESSOR
{
    using Base = MDA_PROCESSOR;
    using Base::processBlock;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        guard (buffer, getTotalNumInputChannels());
        Base::processBlock (buffer, midi);

        if (guard (buffer, getTotalNumOutputChannels()))
            Base::reset();
    }

private:
    static bool guard (juce::AudioBuffer<float>& buffer, int numChannels)
    {
        auto found = false;

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* samples = buffer.getWritePointer (channel);

            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                if (std::abs (samples[i]) <= 100.0f)
                    continue;

                samples[i] = std::isfinite (samples[i]) ? std::copysign (100.0f, samples[i]) : 0.0f;
                found = true;
            }
        }

        return found;
    }
};
} // namespace

juce::AudioProcessor* createGuardedPlugin() { return new GuardedPlugin(); }

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { MDA_FEATURES, CLAP_PLUGIN_FEATURE_STEREO, nullptr };

    // The original has no CLAP build. The id follows the ones of its two pianos
    static const auto id = juce::String ("blog.audiodev.mda" MDA_FOLDER).toLowerCase().toStdString();

    static const PluginInfo info {
        id.c_str(),
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/hollance/mda-plugins-juce/tree/master/" MDA_FOLDER,
        JucePlugin_VersionString,
        MDA_DESCRIPTION,
        features,
        "/ui/index.html",
        MDA_WIDTH,
        MDA_HEIGHT
    };

    return info;
}
