// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

// One channel. The output is linear deflection, with 1.0 corresponding to 0 VU.
class VuDetector
{
public:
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
        }

        // Mean of a full-wave rectified sine is peak * 2/pi.
        constexpr double referencePeak = 0.12589254117941673; // 10^(-18/20)
        constexpr double meanToPeak = 1.5707963267948966;     // pi/2
        return static_cast<float>(std::max(0.0, deflection) * (meanToPeak / referencePeak));
    }

private:
    double a1 = 0.0, a2 = 0.0, a3 = 0.0;
    double bandState = 0.0, lowState = 0.0, deflection = 0.0;
};
