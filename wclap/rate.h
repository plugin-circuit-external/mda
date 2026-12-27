#pragma once

#include <wclap_juce/protocol.h>

/** Module to page: a double, the sample rate. Some plugins show times and frequencies that depend on it. */
constexpr auto kSampleRate = (juce::uint8) juce::webclap::protocol::firstPluginType;
