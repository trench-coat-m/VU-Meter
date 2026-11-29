// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "ClipLatch.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

using MeterReadings = std::array<std::atomic<float>, 2>;

class MeterEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    MeterEditor(juce::AudioProcessor& processor, const MeterReadings& readings,
                std::array<ClipLatch, 2>& clips, juce::AudioParameterInt& headroom);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class ClipButton final : public juce::Button
    {
    public:
        ClipButton() : juce::Button("Clear clip") {}
        void paintButton(juce::Graphics&, bool highlighted, bool down) override;
    };

    class HeadroomButton final : public juce::Button
    {
    public:
        explicit HeadroomButton(int step);
        void paintButton(juce::Graphics&, bool highlighted, bool down) override;
        const int step;
    };

    void setHeadroom(int value);
    void timerCallback() override;

    const MeterReadings& readings;
    std::array<ClipLatch, 2>& clips;
    juce::AudioParameterInt& headroom;
    juce::Label headroomValue, referenceLabel;
    HeadroomButton increase { 1 }, decrease { -1 };
    std::array<juce::Label, 2> values;
    std::array<ClipButton, 2> clipButtons;
    std::array<float, 2> displayedLevels {};
    juce::Image background;
};
