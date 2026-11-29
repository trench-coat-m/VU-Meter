// SPDX-License-Identifier: AGPL-3.0-only
#include <juce_audio_processors/juce_audio_processors.h>
#include "MeterEditor.h"
#include "VuDetector.h"

namespace
{
constexpr int defaultHeadroom = 18;
}

class VUMeterProcessor final : public juce::AudioProcessor
{
public:
    VUMeterProcessor()
        : AudioProcessor(BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    {
        addParameter(headroom = new juce::AudioParameterInt(
            juce::ParameterID { "headroom", 1 }, "Headroom", 4, 26, defaultHeadroom,
            juce::AudioParameterIntAttributes().withLabel("dB")));
    }

    bool isBusesLayoutSupported(const BusesLayout& layout) const override
    {
        const auto input = layout.getMainInputChannelSet();
        return input == layout.getMainOutputChannelSet()
            && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay(double sampleRate, int) override
    {
        for (auto& detector : detectors)
            detector.prepare(sampleRate);
        readings[0].store(0.0f, std::memory_order_relaxed);
        readings[1].store(getTotalNumInputChannels() == 1 ? -1.0f : 0.0f,
                          std::memory_order_relaxed);
        if (getTotalNumInputChannels() == 1)
            clips[1].clear();
    }
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        for (int ch = 0; ch < getTotalNumInputChannels(); ++ch)
        {
            const auto* samples = buffer.getReadPointer(ch);
            clips[ch].process(samples, buffer.getNumSamples());
            const auto level = detectors[ch].process(samples, buffer.getNumSamples());
            readings[ch].store(level, std::memory_order_relaxed);
        }
    }

    const juce::String getName() const override { return JucePlugin_Name; }
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return new MeterEditor(*this, readings, clips, *headroom); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& data) override
    {
        juce::XmlElement state("VUMeter");
        state.setAttribute("headroom", headroom->get());
        copyXmlToBinary(state, data);
    }
    void setStateInformation(const void* data, int size) override
    {
        if (size == 0) // Versions with fixed calibration saved no state.
            *headroom = defaultHeadroom;
        else if (auto state = getXmlFromBinary(data, size); state && state->hasTagName("VUMeter"))
            *headroom = state->getIntAttribute("headroom", defaultHeadroom);
    }

private:
    juce::AudioParameterInt* headroom = nullptr; // Owned by AudioProcessor.
    std::array<VuDetector, 2> detectors;
    std::array<ClipLatch, 2> clips;
    MeterReadings readings {{ 0.0f, 0.0f }};
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VUMeterProcessor();
}
