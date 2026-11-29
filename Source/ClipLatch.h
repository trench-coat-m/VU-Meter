// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <atomic>
#include <cmath>

// One channel, shared by the processor and its editor.
class ClipLatch
{
public:
    void process(const float* samples, int count) noexcept
    {
        constexpr float threshold = 0.9989643733399743f; // 10^(-0.009/20), rounded to sample precision.
        for (int i = 0; i < count; ++i)
            if (std::abs(samples[i]) >= threshold)
            {
                latched.store(true, std::memory_order_relaxed);
                return;
            }
    }

    bool isLit() const noexcept { return latched.load(std::memory_order_relaxed); }
    void clear() noexcept { latched.store(false, std::memory_order_relaxed); }

private:
    std::atomic<bool> latched { false };
};
