#pragma once

#include <array>
#include <atomic>
#include <cmath>

namespace spectrair
{
/** Spectrum display frame published by the audio thread for the GUI (log-spaced points, 20 Hz - 20 kHz). */
struct DisplayFrame
{
    static constexpr int kPoints = 384, kMarkers = 6;
    std::array<float, kPoints> inputDb {}, outputDb {}, reductionDb {}, enhanceDb {};
    /** The strongest resonances being cut now: exact frequency and cut (dB), strongest first. */
    struct Marker { float hz = 0.0f, cutDb = 0.0f; };
    std::array<Marker, kMarkers> markers {};
    int numMarkers = 0;
    float lowHz = 80.0f, highHz = 18000.0f;
    bool valid = false;

    static float frequencyOf (int i) noexcept { return 20.0f * std::pow (1000.0f, (float) i / (float) (kPoints - 1)); }
};

/** Single-producer / single-consumer triple buffer: the writer never blocks and the reader always
    gets the most recent complete frame. */
template <typename T>
class TripleBuffer
{
public:
    T& writeBuffer() noexcept { return slots[(std::size_t) back]; }
    void publish() noexcept
    {
        back = middle.exchange (back | kDirty, std::memory_order_acq_rel) & kIndexMask;
    }
    /** Returns true and the newest frame if one was published since the last read. */
    bool read (T& out) noexcept
    {
        if ((middle.load (std::memory_order_acquire) & kDirty) == 0)
            return false;
        front = middle.exchange (front, std::memory_order_acq_rel) & kIndexMask;
        out = slots[(std::size_t) front];
        return true;
    }

private:
    static constexpr int kDirty = 4, kIndexMask = 3;
    std::array<T, 3> slots {};
    int back = 0, front = 1;
    std::atomic<int> middle { 2 };
};
} // namespace spectrair
