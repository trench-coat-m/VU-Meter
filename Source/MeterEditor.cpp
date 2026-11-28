// SPDX-License-Identifier: AGPL-3.0-only
#include "MeterEditor.h"
#include <cmath>

namespace
{
juce::String formatReading(float deflection)
{
    if (deflection < 0.0f) // Inactive channel in a mono layout.
        return juce::String::fromUTF8("\xe2\x80\x94");
    if (deflection < 0.0001f) // Display floor: -80 VU.
        return juce::String::fromUTF8("\xe2\x88\x92\xe2\x88\x9e");

    const auto tenths = juce::roundToInt(200.0 * std::log10(deflection));
    return (tenths > 0 ? "+" : "") + juce::String(tenths / 10.0, 1);
}
}

MeterEditor::MeterEditor(juce::AudioProcessor& processor, const MeterReadings& source)
    : AudioProcessorEditor(processor), readings(source)
{
    for (auto& value : values)
    {
        value.setFont(juce::FontOptions(44.0f));
        value.setJustificationType(juce::Justification::centred);
        value.setColour(juce::Label::textColourId, juce::Colour(0xfff3dfad));
        addAndMakeVisible(value);
    }
    values[0].setTitle("Left VU");
    values[1].setTitle("Right VU");
    setSize(340, 146);
    timerCallback();
    startTimerHz(30);
}

void MeterEditor::timerCallback()
{
    for (size_t i = 0; i < values.size(); ++i)
        values[i].setText(formatReading(readings[i].load(std::memory_order_relaxed)),
                          juce::dontSendNotification);
}

void MeterEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1b2023));
    const auto width = getWidth();
    g.setColour(juce::Colour(0xffd1d6d5));
    g.setFont(18.0f);
    g.drawText("L", 0, 12, width / 2, 24, juce::Justification::centred);
    g.drawText("R", width / 2, 12, width / 2, 24, juce::Justification::centred);
    g.setColour(juce::Colour(0xff42494b));
    g.drawVerticalLine(width / 2, 16.0f, 91.0f);
    g.drawHorizontalLine(103, 14.0f, static_cast<float>(width - 14));
    g.setColour(juce::Colour(0xffced4d1));
    g.setFont(15.0f);
    g.drawText("0 VU = -18 dBFS (sine peak)", 0, 110, width, 28, juce::Justification::centred);
}

void MeterEditor::resized()
{
    auto row = getLocalBounds().withY(36).withHeight(60);
    values[0].setBounds(row.removeFromLeft(getWidth() / 2));
    values[1].setBounds(row);
}
