// SPDX-License-Identifier: AGPL-3.0-only
#include "VuDetector.h"
#include "ClipLatch.h"
#include <array>
#include <iostream>
#include <vector>

namespace
{
bool checkClipLatch()
{
    const auto threshold = static_cast<float>(std::pow(10.0, -0.009 / 20.0));
    const float below = std::nextafter(threshold, 0.0f);
    const float above = std::nextafter(threshold, 1.0f);
    const std::array<float, 8> silence {};
    ClipLatch clip;
    for (float sign : { -1.0f, 1.0f })
    {
        for (float amplitude : { below, threshold, above })
        {
            auto samples = silence;
            samples[3] = sign * amplitude;
            clip.process(samples.data(), static_cast<int>(samples.size()));
            clip.process(silence.data(), static_cast<int>(silence.size()));
            if (clip.isLit() != (amplitude >= threshold))
                return false;
            clip.clear();
            if (clip.isLit())
                return false;
        }
    }
    return true;
}

std::vector<float> makeTone(int sampleRate, double frequency, double peakDbfs)
{
    constexpr double twoPi = 6.283185307179586;
    const double peak = std::pow(10.0, peakDbfs / 20.0);
    std::vector<float> samples(sampleRate); // One second, starting at a zero crossing.
    for (int i = 0; i < sampleRate; ++i)
        samples[i] = static_cast<float>(peak * std::sin(twoPi * frequency * i / sampleRate));
    return samples;
}

bool checkCalibration(int sampleRate, double frequency, double peakDbfs)
{
    const auto tone = makeTone(sampleRate, frequency, peakDbfs);
    VuDetector detector;
    detector.prepare(sampleRate);
    const float level = detector.process(tone.data(), sampleRate);
    const double measuredDbfs = 20.0 * std::log10(level);
    if (!(std::abs(measuredDbfs - peakDbfs) < 0.05))
    {
        std::cerr << "Calibration: " << frequency << " Hz, " << peakDbfs << " dBFS, "
                  << sampleRate << " Hz sample rate gave " << measuredDbfs << " dBFS\n";
        return false;
    }
    detector.prepare(sampleRate);
    float splitLevel = 0.0f;
    for (int i = 0; i < sampleRate; i += 127)
        splitLevel = detector.process(tone.data() + i, std::min(127, sampleRate - i));

    const std::vector<float> silence(sampleRate, 0.0f);
    if (splitLevel != level || detector.process(silence.data(), sampleRate) >= 0.0001f)
    {
        std::cerr << "Block continuity or silence decay failed at " << sampleRate << " Hz\n";
        return false;
    }
    return true;
}

bool checkStepResponse(int sampleRate)
{
    const auto tone = makeTone(sampleRate, 1000.0, -18.0);
    VuDetector detector;
    detector.prepare(sampleRate);
    const float steady = detector.process(tone.data(), sampleRate);
    detector.prepare(sampleRate);
    int first99 = 0;
    float maximum = 0.0f;
    for (int i = 0; i < sampleRate; ++i)
    {
        const auto level = detector.process(&tone[i], 1);
        if (first99 == 0 && level >= 0.99f * steady)
            first99 = i + 1;
        maximum = std::max(maximum, level);
    }
    const double riseMs = 1000.0 * first99 / sampleRate;
    const double overshoot = 100.0 * (maximum / steady - 1.0);
    std::cout << sampleRate << " Hz: 99% at " << riseMs << " ms, overshoot "
              << overshoot << "%\n";
    return std::abs(riseMs - 300.0) < 3.0 && overshoot >= 1.0 && overshoot <= 1.5;
}
}

int main()
{
    if (!checkClipLatch())
    {
        std::cerr << "Clip threshold, hold, or clear failed\n";
        return 1;
    }
    for (int sampleRate : { 44100, 48000, 96000 })
    {
        if (!checkStepResponse(sampleRate))
            return 1;
        for (double frequency : { 440.0, 1000.0 })
            for (double level : { -24.0, -18.0, -12.0 })
                if (!checkCalibration(sampleRate, frequency, level))
                    return 1;
    }
}
