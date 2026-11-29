// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

// One channel. Returns the equivalent sine peak in linear full-scale units.
class VuDetector
{
public:
    static constexpr int maxDelayMs = 1000;

    void prepare(double sampleRate)
    {
        // Second-order low-pass: 99% step response at 300 ms, 1.25% overshoot.
        constexpr double naturalFrequencyRadPerSec = 13.51191256;
        constexpr double dampingRatio = 0.8127169864;
        const double g = std::tan(naturalFrequencyRadPerSec / (2.0 * sampleRate));
        a1 = 1.0 / (1.0 + g * (g + 2.0 * dampingRatio));
        a2 = g * a1;
        a3 = g * a2;
        bandState = lowState = deflection = 0.0;
        samplesPerMs = sampleRate / 1000.0;
        history.assign(static_cast<size_t>(std::lround(samplesPerMs * maxDelayMs)) + 1, 0.0f);
        nextWrite = 0;
    }

    float process(const float* samples, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const double rectified = std::isfinite(samples[i]) ? std::abs(samples[i]) : 0.0;
            // Trapezoidal integration of the two filter states.
            const double delta = rectified - lowState;
            const double band = a1 * bandState + a2 * delta;
            deflection = lowState + a2 * bandState + a3 * delta;
            bandState = 2.0 * band - bandState;
            lowState = 2.0 * deflection - lowState;
            // Save needle positions, not audio. Keep filling even when DELAY is zero.
            constexpr double meanToPeak = 1.5707963267948966; // pi/2 for a rectified sine
            history[nextWrite] = static_cast<float>(std::max(0.0, deflection) * meanToPeak);
            if (++nextWrite == history.size())
                nextWrite = 0;
        }

        return levelAtDelay(0);
    }

    float levelAtDelay(int milliseconds) const noexcept
    {
        const auto offset = static_cast<size_t>(std::lround(samplesPerMs * std::clamp(milliseconds, 0, maxDelayMs))) + 1;
        const auto end = nextWrite < offset ? nextWrite + history.size() : nextWrite;
        return history[end - offset];
    }

private:
    double a1 = 0.0, a2 = 0.0, a3 = 0.0;
    double bandState = 0.0, lowState = 0.0, deflection = 0.0;
    double samplesPerMs = 0.0;
    std::vector<float> history;
    size_t nextWrite = 0;
};
