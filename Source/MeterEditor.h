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
    static constexpr int baseWidth = 700, baseHeight = 224, minWidth = 380, defaultWidth = baseWidth, maxWidth = 1050;

    MeterEditor(juce::AudioProcessor& processor, const MeterReadings& readings,
                std::array<ClipLatch, 2>& clips, juce::AudioParameterInt& headroom,
                juce::AudioParameterInt& delay, std::atomic<int>& storedWidth);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class ResizeGrip final : public juce::ResizableCornerComponent
    {
    public:
        using ResizableCornerComponent::ResizableCornerComponent;
        void paint(juce::Graphics&) override;
    };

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
    std::atomic<int>& storedWidth;
    juce::Component controls;
    IntegerControl headroomControl, delayControl;
    ResizeGrip grip;
    float displayScale = 1.0f;
    std::array<ClipButton, 2> clipButtons;
    std::array<float, 2> displayedLevels {};
    juce::Image background;
};
