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

class NumericInputFilter final : public juce::TextEditor::InputFilter
{
public:
    juce::String filterNewText(juce::TextEditor& editor, const juce::String& input) override
    {
        const auto selection = editor.getHighlightedRegion();
        const auto candidate = editor.getText().replaceSection(selection.getStart(), selection.getLength(), input);
        const auto magnitude = candidate.startsWithChar('-') ? candidate.substring(1) : candidate;
        const bool valid = magnitude.containsOnly("0123456789.")
                        && magnitude.indexOfChar('.') == magnitude.lastIndexOfChar('.');
        return valid ? input : editor.getHighlightedText();
    }
};

int integerFromText(const juce::String& text, int current, juce::Range<int> range)
{
    if (!text.containsAnyOf("0123456789"))
        return current;
    if (text.startsWithChar('-'))
        return range.getStart();

    int integer = 0;
    for (auto digit : text)
    {
        if (digit == '.')
            break;
        integer = juce::jmin(range.getEnd(), integer * 10 + static_cast<int>(digit - '0'));
    }
    return range.clipValue(integer);
}

float dialAngle(float deflection)
{
    const auto fraction = juce::jlimit(0.0f, maxDeflection, deflection) / maxDeflection;
    return juce::degreesToRadians(juce::jmap(fraction, -29.0f, 29.0f));
}

juce::Rectangle<int> dialBounds(int channel)
{
    return { 12 + channel * channelWidth, 48, channelWidth - 8, dialHeight };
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

}

MeterEditor::StepButton::StepButton(const juce::String& parameterName, int delta)
    : juce::Button((delta > 0 ? "Increase " : "Decrease ") + parameterName.toLowerCase()), step(delta)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void MeterEditor::StepButton::paintButton(juce::Graphics& g, bool, bool down)
{
    constexpr float halfSide = 6.0f;
    const float halfHeight = halfSide * std::sqrt(3.0f) * 0.5f;
    const auto centre = getLocalBounds().toFloat().getCentre();
    const float base = centre.y + step * halfHeight;
    juce::Path triangle;
    triangle.addTriangle(centre.x, centre.y - step * halfHeight,
                         centre.x - halfSide, base, centre.x + halfSide, base);
    const auto colour = juce::Colour(0xffced4d1);
    g.setColour(colour.withAlpha(isEnabled() ? (down ? 0.7f : 1.0f) : 0.3f));
    g.fillPath(triangle);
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
                         std::array<ClipLatch, 2>& clipStates, juce::AudioParameterInt& calibration,
                         juce::AudioParameterInt& delay, std::atomic<int>& width)
    : AudioProcessorEditor(processor), readings(source), clips(clipStates), headroom(calibration),
      storedWidth(width), headroomControl(calibration, {}), delayControl(delay, "ms"), grip(this, getConstrainer())
{
    const int initialWidth = storedWidth.load();
    addAndMakeVisible(controls);
    controls.setSize(baseWidth, baseHeight);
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
        controls.addAndMakeVisible(button);
    }
    controls.addAndMakeVisible(headroomControl);
    controls.addAndMakeVisible(delayControl);
    addAndMakeVisible(grip);
    getConstrainer()->setFixedAspectRatio(double(baseWidth) / baseHeight);
    setResizable(true, false);
    // Let the aspect constraint round the height from the limiting width.
    setResizeLimits(minWidth, minWidth * baseHeight / baseWidth,
                    maxWidth, juce::roundToInt(double(maxWidth) * baseHeight / baseWidth));
    setSize(initialWidth, juce::roundToInt(double(initialWidth) * baseHeight / baseWidth));
    timerCallback();
    startTimerHz(30);
}

MeterEditor::IntegerControl::IntegerControl(juce::AudioParameterInt& param, const juce::String& unit)
    : parameter(param), suffix(unit), increase(param.getName(32), 1), decrease(param.getName(32), -1)
{
    field.setTitle(param.getName(32) + " in " + param.getLabel());
    field.setEditable(false, true, false);
    field.setJustificationType(juce::Justification::centred);
    field.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    field.setColour(juce::Label::backgroundColourId, juce::Colour(0xff101416));
    field.setColour(juce::Label::textColourId, juce::Colour(0xfff3dfad));
    field.onEditorShow = [this]
    {
        auto* editor = field.getCurrentTextEditor();
        editor->setJustification(juce::Justification::centred);
        editor->setInputFilter(new NumericInputFilter(), true);
    };
    field.onTextChange = [this] { commit(integerFromText(field.getText(), parameter.get(), parameter.getRange())); };
    addAndMakeVisible(field);
    for (auto* button : { &increase, &decrease })
    {
        button->onClick = [this, button] { commit(parameter.get() + button->step); };
        addAndMakeVisible(button);
    }
    refresh();
}

void MeterEditor::IntegerControl::commit(int value)
{
    value = parameter.getRange().clipValue(value);
    if (value != parameter.get())
    {
        parameter.beginChangeGesture();
        parameter = value;
        parameter.endChangeGesture();
    }
    refresh();
}

void MeterEditor::IntegerControl::refresh()
{
    const int value = parameter.get();
    if (!field.isBeingEdited())
        field.setText(juce::String(value), juce::dontSendNotification);
    increase.setEnabled(value < parameter.getRange().getEnd());
    decrease.setEnabled(value > parameter.getRange().getStart());
}

void MeterEditor::IntegerControl::resized()
{
    auto row = getLocalBounds();
    decrease.setBounds(row.removeFromRight(24));
    increase.setBounds(row.removeFromRight(24));
    row.removeFromRight(suffix.isEmpty() ? 4 : 28);
    field.setBounds(row.removeFromRight(suffix.isEmpty() ? 40 : 58));
}

void MeterEditor::IntegerControl::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xffced4d1));
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText(parameter.getName(32).toUpperCase(), 0, 0, field.getX(), getHeight(), juce::Justification::centredLeft);
    g.setFont(15.0f);
    g.drawText(suffix, field.getRight() + 3, 0, 24, getHeight(), juce::Justification::centredLeft);
}

void MeterEditor::timerCallback()
{
    const int width = storedWidth.load();
    if (width != getWidth())
        setSize(width, juce::roundToInt(double(width) * baseHeight / baseWidth));
    headroomControl.refresh();
    delayControl.refresh();
    const float scale = juce::Decibels::decibelsToGain(static_cast<float>(headroom.get()));
    for (size_t i = 0; i < displayedLevels.size(); ++i)
    {
        const auto needle = readings[i].load(std::memory_order_relaxed) * scale;
        if (needle != displayedLevels[i])
            repaint(getLocalArea(&controls, dialBounds(static_cast<int>(i))).expanded(1));
        displayedLevels[i] = needle;
        clipButtons[i].setAlpha(needle < 0.0f ? 0.45f : 1.0f);
        clipButtons[i].setEnabled(needle >= 0.0f);
        clipButtons[i].setToggleState(needle >= 0.0f && clips[i].isLit(), juce::dontSendNotification);
    }
}

void MeterEditor::paint(juce::Graphics& g)
{
    g.drawImageAt(background, 0, 0);
    g.addTransform(juce::AffineTransform::scale(displayScale));
    for (size_t i = 0; i < displayedLevels.size(); ++i)
    {
        const auto bounds = dialBounds(static_cast<int>(i));
        if (displayedLevels[i] < 0.0f)
        {
            g.setColour(juce::Colours::black.withAlpha(0.48f));
            g.fillRoundedRectangle(bounds.toFloat(), 6.0f);
        }
        else
            drawNeedle(g, bounds, displayedLevels[i]);
    }
}

void MeterEditor::resized()
{
    storedWidth.store(getWidth());
    displayScale = std::min(float(getWidth()) / baseWidth, float(getHeight()) / baseHeight);
    const auto transform = juce::AffineTransform::scale(displayScale);
    controls.setTransform(transform);
    const int gripSize = juce::roundToInt(18 * displayScale);
    grip.setBounds(getWidth() - gripSize, getHeight() - gripSize, gripSize, gripSize);
    background = juce::Image(juce::Image::RGB, getWidth(), getHeight(), false);
    juce::Graphics g(background);
    g.fillAll(juce::Colour(0xff1b2023));
    g.addTransform(transform);
    headroomControl.setBounds(14, 12, 179, 24);
    delayControl.setBounds(213, 12, 189, 24);
    for (size_t i = 0; i < displayedLevels.size(); ++i)
    {
        const auto dial = dialBounds(static_cast<int>(i));
        drawDialFace(g, dial);
        clipButtons[i].setBounds(dial.getRight() - 32, dial.getY() + 5, 26, 26);
    }
}

void MeterEditor::ResizeGrip::paint(juce::Graphics& g)
{
    const float size = float(getWidth());
    g.setColour(juce::Colour(0xff83898a));
    for (float length : { 0.32f, 0.56f, 0.8f })
        g.drawLine(size * (1.0f - length), size * 0.9f, size * 0.9f, size * (1.0f - length), size / 16.0f);
}
