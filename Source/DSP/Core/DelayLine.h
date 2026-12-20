#pragma once

#include <algorithm>
#include <vector>

namespace spectrair
{
/** Fixed integer delay per channel (latency compensation of dry and parallel paths).
    prepare() allocates; process() never allocates. */
class DelayLine
{
public:
    void prepare (int maxChannels, int maxDelay)
    {
        size = 1;
        while (size < maxDelay + 1)
            size <<= 1;
        buffers.assign ((std::size_t) maxChannels, std::vector<float> ((std::size_t) size, 0.0f));
        mask = size - 1;
        write = 0;
    }
    void setDelay (int samples) noexcept { delay = std::clamp (samples, 0, size - 1); }
    [[nodiscard]] int getDelay() const noexcept { return delay; }
    void reset() noexcept
    {
        for (auto& b : buffers)
            std::fill (b.begin(), b.end(), 0.0f);
        write = 0;
    }
    /** Pushes x into channel c and returns the sample delayed by getDelay(); call advance() once per sample frame. */
    [[nodiscard]] float process (int c, float x) noexcept
    {
        auto& b = buffers[(std::size_t) c];
        b[(std::size_t) write] = x;
        return b[(std::size_t) ((write - delay) & mask)];
    }
    void advance() noexcept { write = (write + 1) & mask; }

private:
    std::vector<std::vector<float>> buffers;
    int size = 1, mask = 0, write = 0, delay = 0;
};
} // namespace spectrair
