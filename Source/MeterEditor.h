// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

using MeterReadings = std::array<std::atomic<float>, 2>;

class MeterEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    MeterEditor(juce::AudioProcessor& processor, const MeterReadings& readings);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    const MeterReadings& readings;
    std::array<juce::Label, 2> values;
    std::array<float, 2> displayedLevels {};
    juce::Image background;
};
