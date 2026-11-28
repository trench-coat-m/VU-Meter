// SPDX-License-Identifier: AGPL-3.0-only
#include "MeterEditor.h"
#include <cmath>

namespace
{
constexpr int channelWidth = 342;
constexpr int dialHeight = 166;
constexpr float scaleRadius = 116.0f;
constexpr float maxDeflection = 1.412537545f; // 10^(3/20) at the +3 VU stop.
const juce::Colour ink(0xff2b302c), red(0xffa43a26);

float dialAngle(float deflection)
{
    const auto fraction = juce::jlimit(0.0f, maxDeflection, deflection) / maxDeflection;
    return juce::degreesToRadians(juce::jmap(fraction, -62.0f, 62.0f));
}

juce::Rectangle<int> dialBounds(int channel)
{
    return { 12 + channel * channelWidth, 12, channelWidth - 8, dialHeight };
}

juce::Point<float> pivotFor(juce::Rectangle<int> bounds)
{
    return { static_cast<float>(bounds.getCentreX()), static_cast<float>(bounds.getBottom() - 12) };
}

void drawDialFace(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    const auto face = bounds.toFloat();
    const auto pivot = pivotFor(bounds);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffeee4ce), face.getTopLeft(),
                                           juce::Colour(0xffd6c6a6), face.getBottomLeft(), false));
    g.fillRoundedRectangle(face, 5.0f);

    const auto drawArc = [&](float from, float to, juce::Colour colour, float thickness)
    {
        juce::Path arc;
        arc.addCentredArc(pivot.x, pivot.y, scaleRadius, scaleRadius, 0.0f,
                          dialAngle(from), dialAngle(to), true);
        g.setColour(colour);
        g.strokePath(arc, juce::PathStrokeType(thickness));
    };
    drawArc(0.0f, 1.0f, ink, 1.4f);
    drawArc(1.0f, maxDeflection, red, 3.0f);

    constexpr std::array majorTicks { -20, -10, -7, -5, -3, 0, 1, 2, 3 };
    for (int vu = -20; vu <= 3; ++vu)
    {
        const bool major = std::find(majorTicks.begin(), majorTicks.end(), vu) != majorTicks.end();
        if (!major && vu < -10 && vu % 2 != 0)
            continue;

        const auto angle = dialAngle(juce::Decibels::decibelsToGain(static_cast<float>(vu)));
        const auto inner = pivot.getPointOnCircumference(scaleRadius, angle);
        const auto outer = pivot.getPointOnCircumference(scaleRadius + (major ? 9.0f : 5.0f), angle);
        g.setColour(vu > 0 ? red : ink);
        g.drawLine({ inner, outer }, major ? 1.8f : 1.0f);
        if (major)
        {
            const auto centre = pivot.getPointOnCircumference(scaleRadius + 21.0f, angle);
            g.setFont(juce::FontOptions(vu == 0 ? 18.0f : 15.0f, juce::Font::bold));
            g.drawText((vu > 0 ? "+" : "") + juce::String(vu),
                       juce::Rectangle<float>(38.0f, 19.0f).withCentre(centre),
                       juce::Justification::centred);
        }
    }
    g.setColour(ink);
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("VU", bounds.reduced(15, 10), juce::Justification::bottomLeft);
}

void drawNeedle(juce::Graphics& g, juce::Rectangle<int> bounds, float level)
{
    const auto pivot = pivotFor(bounds);
    if (level >= 0.0f)
    {
        const auto angle = dialAngle(level);
        const auto tip = pivot.getPointOnCircumference(scaleRadius + 5.0f, angle);
        g.setColour(ink);
        g.drawLine({ pivot, tip }, 2.0f);
    }
    g.setColour(ink);
    g.fillEllipse(juce::Rectangle<float>(12.0f, 12.0f).withCentre(pivot));
}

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
        value.setFont(juce::FontOptions(32.0f));
        value.setJustificationType(juce::Justification::centred);
        value.setColour(juce::Label::textColourId, juce::Colour(0xfff3dfad));
        addAndMakeVisible(value);
    }
    values[0].setTitle("Left VU");
    values[1].setTitle("Right VU");
    setSize(2 * channelWidth + 16, 264);
    timerCallback();
    startTimerHz(30);
}

void MeterEditor::timerCallback()
{
    for (size_t i = 0; i < values.size(); ++i)
    {
        const auto level = readings[i].load(std::memory_order_relaxed);
        if (level != displayedLevels[i])
            repaint(dialBounds(static_cast<int>(i)));
        displayedLevels[i] = level;
        values[i].setText(formatReading(level), juce::dontSendNotification);
    }
}

void MeterEditor::paint(juce::Graphics& g)
{
    g.drawImageAt(background, 0, 0);
    for (size_t i = 0; i < displayedLevels.size(); ++i)
        drawNeedle(g, dialBounds(static_cast<int>(i)), displayedLevels[i]);
}

void MeterEditor::resized()
{
    // The face and scale are static. Only the needles and readouts move at 30 Hz.
    background = juce::Image(juce::Image::RGB, getWidth(), getHeight(), false);
    juce::Graphics g(background);
    g.fillAll(juce::Colour(0xff1b2023));
    for (size_t i = 0; i < values.size(); ++i)
    {
        const auto dial = dialBounds(static_cast<int>(i));
        drawDialFace(g, dial);
        const auto row = dial.withY(dial.getBottom() + 2).withHeight(43);
        values[i].setBounds(row.withTrimmedLeft(60).withTrimmedRight(60));
        g.setColour(juce::Colour(0xffd1d6d5));
        g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
        g.drawText(i == 0 ? "L" : "R", row.reduced(15, 0), juce::Justification::centredLeft);
    }
    g.setColour(juce::Colour(0xff42494b));
    g.drawHorizontalLine(226, 12.0f, static_cast<float>(getWidth() - 12));
    g.setColour(juce::Colour(0xffced4d1));
    g.setFont(15.0f);
    g.drawText("0 VU = -18 dBFS (sine peak)", 0, 231, getWidth(), 27, juce::Justification::centred);
}
