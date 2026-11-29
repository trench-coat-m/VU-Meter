// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "ClipLatch.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

struct MeterReadings
{
    std::array<std::atomic<float>, 2> current {{ 0.0f, 0.0f }};
    std::array<std::atomic<float>, 2> needle {{ 0.0f, 0.0f }};
};

class MeterEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    MeterEditor(juce::AudioProcessor& processor, const MeterReadings& readings,
                std::array<ClipLatch, 2>& clips, juce::AudioParameterInt& headroom,
                juce::AudioParameterInt& delay);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class ClipButton final : public juce::Button
    {
    public:
        ClipButton() : juce::Button("Clear clip") {}
        void paintButton(juce::Graphics&, bool highlighted, bool down) override;
    };

    class StepButton final : public juce::Button
    {
    public:
        StepButton(const juce::String& parameterName, int step);
        void paintButton(juce::Graphics&, bool highlighted, bool down) override;
        const int step;
    };

    class IntegerControl final : public juce::Component
    {
    public:
        IntegerControl(juce::AudioParameterInt&, const juce::String& suffix);
        void paint(juce::Graphics&) override;
        void resized() override;
        void refresh();

    private:
        void commit(int value);
        juce::AudioParameterInt& parameter;
        const juce::String suffix;
        juce::Label field;
        StepButton increase, decrease;
    };

    void timerCallback() override;

    const MeterReadings& readings;
    std::array<ClipLatch, 2>& clips;
    juce::AudioParameterInt& headroom;
    IntegerControl headroomControl, delayControl;
    std::array<juce::Label, 2> values;
    std::array<ClipButton, 2> clipButtons;
    std::array<float, 2> displayedLevels {};
    juce::Image background;
};
