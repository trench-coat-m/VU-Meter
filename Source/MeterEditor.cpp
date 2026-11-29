// SPDX-License-Identifier: AGPL-3.0-only
#include "MeterEditor.h"
#include <cmath>

namespace
{
constexpr int channelWidth = 342;
constexpr int dialHeight = 166;
constexpr float scaleRadius = 250.0f;
constexpr float maxDeflection = 1.412537545f; // 10^(3/20) at the +3 VU stop.
const juce::Colour ink(0xff2b302c), red(0xffa43a26);

float dialAngle(float deflection)
{
    const auto fraction = juce::jlimit(0.0f, maxDeflection, deflection) / maxDeflection;
    return juce::degreesToRadians(juce::jmap(fraction, -29.0f, 29.0f));
}

juce::Rectangle<int> dialBounds(int channel)
{
    return { 12 + channel * channelWidth, 12, channelWidth - 8, dialHeight };
}

juce::Point<float> pivotFor(juce::Rectangle<int> bounds)
{
    // Position the crown relative to the window; the hidden pivot is one radius below it.
    const auto crown = bounds.toFloat().getCentre().translated(0.0f, -22.0f);
    return crown.translated(0.0f, scaleRadius);
}

void drawDialFace(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    const auto face = bounds.toFloat();
    const auto pivot = pivotFor(bounds);
    g.setColour(juce::Colour(0xff101416));
    g.fillRoundedRectangle(face, 6.0f);
    const auto window = face.reduced(3.0f);
    const auto lightSource = face.getBottomLeft().translated(face.getWidth() * 0.5f, 35.0f);
    juce::ColourGradient light(juce::Colour(0xffe6d5ae), lightSource,
                               juce::Colour(0xffb8ac94), face.getTopLeft(), true);
    light.addColour(0.62, juce::Colour(0xffd2c5a9));
    g.setGradientFill(light);
    g.fillRoundedRectangle(window, 3.0f);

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

    const auto drawLabel = [&](const juce::String& text, juce::Point<float> centre, float size)
    {
        g.setFont(juce::FontOptions(size, juce::Font::bold));
        g.drawText(text, juce::Rectangle<float>(38.0f, 20.0f).withCentre(centre),
                   juce::Justification::centred);
    };

    const auto drawTick = [&](float angle, float length)
    {
        const auto inner = pivot.getPointOnCircumference(scaleRadius, angle);
        const auto outer = pivot.getPointOnCircumference(scaleRadius + length, angle);
        g.drawLine({ inner, outer }, 1.8f);
    };

    g.setColour(ink);
    drawTick(dialAngle(0.0f), 9.0f); // Left stop at zero deflection.
    for (int vu : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
    {
        const auto angle = dialAngle(juce::Decibels::decibelsToGain(static_cast<float>(vu)));
        g.setColour(vu > 0 ? red : ink);
        drawTick(angle, 9.0f);
        const auto centre = pivot.getPointOnCircumference(scaleRadius + 21.0f, angle);
        drawLabel(juce::String(std::abs(vu)), centre, vu == 0 ? 18.0f : 15.0f);
    }
    const auto signGap = juce::degreesToRadians(4.0f);
    g.setColour(ink);
    for (int vu : { -6, -4 })
        drawTick(dialAngle(juce::Decibels::decibelsToGain(static_cast<float>(vu))), 5.0f);
    drawLabel(juce::String::fromUTF8("\xe2\x88\x92"),
              pivot.getPointOnCircumference(scaleRadius, dialAngle(0.0f) - signGap), 19.0f);
    g.setColour(red);
    drawLabel("+", pivot.getPointOnCircumference(scaleRadius, dialAngle(maxDeflection) + signGap), 19.0f);

    g.setColour(ink);
    constexpr float dotDiameter = 3.5f;
    for (int percent = 0; percent <= 100; percent += 10)
    {
        const auto angle = dialAngle(static_cast<float>(percent) / 100.0f);
        const auto dot = pivot.getPointOnCircumference(scaleRadius - 5.0f, angle);
        g.fillEllipse(juce::Rectangle<float>(dotDiameter, dotDiameter).withCentre(dot));
        if (percent > 0 && percent % 20 == 0)
            drawLabel(juce::String(percent), pivot.getPointOnCircumference(scaleRadius - 17.0f, angle), 12.5f);
    }

    drawLabel("VU", face.getCentre().translated(0.0f, 37.0f), 22.0f);
}

void drawNeedle(juce::Graphics& g, juce::Rectangle<int> bounds, float level)
{
    if (level < 0.0f)
        return;

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(bounds.reduced(3));
    const auto pivot = pivotFor(bounds);
    const auto tip = pivot.getPointOnCircumference(scaleRadius + 5.0f, dialAngle(level));
    g.setColour(ink);
    g.drawLine({ pivot, tip }, 1.7f);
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

void MeterEditor::ClipButton::paintButton(juce::Graphics& g, bool, bool down)
{
    const auto lens = juce::Rectangle<float>(12.0f, 12.0f).withCentre(getLocalBounds().toFloat().getCentre());
    g.setColour(ink);
    g.fillEllipse(lens.expanded(1.5f));
    g.setColour(getToggleState() ? juce::Colour(0xffef392a) : juce::Colour(0xff594943));
    g.fillEllipse(lens);
    g.setColour(juce::Colours::white.withAlpha(down ? 0.12f : 0.3f));
    g.fillEllipse(lens.getX() + 2.5f, lens.getY() + 2.0f, 3.5f, 2.5f);
}

MeterEditor::MeterEditor(juce::AudioProcessor& processor, const MeterReadings& source,
                         std::array<ClipLatch, 2>& clipStates)
    : AudioProcessorEditor(processor), readings(source), clips(clipStates)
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
    for (size_t i = 0; i < clipButtons.size(); ++i)
    {
        auto& button = clipButtons[i];
        button.setButtonText(i == 0 ? "Clear left clip" : "Clear right clip");
        button.setTooltip(button.getButtonText());
        button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        button.onClick = [this, i]
        {
            clips[i].clear();
            clipButtons[i].setToggleState(false, juce::dontSendNotification);
        };
        addAndMakeVisible(button);
    }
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
        clipButtons[i].setEnabled(level >= 0.0f);
        clipButtons[i].setToggleState(level >= 0.0f && clips[i].isLit(), juce::dontSendNotification);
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
        clipButtons[i].setBounds(dial.getRight() - 32, dial.getY() + 5, 26, 26);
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
