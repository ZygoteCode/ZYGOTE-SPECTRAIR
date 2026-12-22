#pragma once

#include <array>
#include <atomic>

namespace spectrair
{
/** ZLINK - instances that talk. A board shared by every instance of the plug-in in one process: each instance in a
    group publishes the spectrum of its input on a common grid (power density, dBFS per Hz, at 60 points a sixth of an
    octave apart from 20 Hz), and reads the combined spectrum of the instances of its group that rank above it
    (Lead > Support > Background). That spectrum takes the place of a sidechain for the Unmask rule: no routing, any
    number of tracks.

    Timing. While the host plays, frames are tied to the timeline: frame t covers the host positions [t Q, (t+1) Q),
    Q = 20 ms, and a reader at position P uses frame floor(P / Q) - kReadDelay of every member (about 80 ms back). Hosts
    do not process tracks in a fixed order (REAPER renders ahead, Cubase's ASIO-Guard prefetches some tracks), so a
    reader may run ahead of a writer or behind it: as long as the writer is no more than the read delay behind and no
    more than about a second ahead, the reader gets the same frame whatever the order, and a bounce repeats. A writer
    further behind is not heard for that block (the result then depends on timing). Without a play position (stopped
    transport, offline tools) the newest frame of the last 250 ms is used.

    Exchange: single writer per slot, any number of readers, no locks and no allocation (a sequence number per frame: a
    reader that meets a frame being written skips it). Only instances in the same process see each other: a host that
    runs plug-ins in separate processes (sandboxes, bridges) separates them. */
class LinkBoard
{
public:
    static constexpr int kSlots = 48, kPoints = 60, kFrames = 64, kNameLength = 64, kReadDelay = 4;
    static constexpr double kLowestHz = 20.0, kStepOct = 1.0 / 6.0, kFrameSeconds = 0.02;

    /** The process-wide board. */
    static LinkBoard& shared() noexcept;

    /** A free slot, or -1 when all are taken. Lock-free (any thread). */
    int join() noexcept;
    void leave (int slot) noexcept;
    /** Group 0 (none) .. 8, role 0 Lead, 1 Support, 2 Background. */
    void setMembership (int slot, int group, int role) noexcept;
    /** Track name shown to the other instances (message thread). */
    void setName (int slot, const char* utf8) noexcept;

    /** Audio thread of the slot's owner, after a block that covered the host positions [blockStart, blockEnd)
        (blockStart -1: no play position): the spectrum now. */
    void publish (int slot, long long blockStart, long long blockEnd, double sampleRate, const float* densityDb, const float* floorDb) noexcept;

    /** Audio thread of a reader: the instances of `group` that rank above `role`, power-summed into levelDb / floorDb
        (dBFS per Hz per grid point). blockStart: host position where the reader's block starts (-1: unknown).
        Returns how many instances it heard (0: the outputs are untouched). */
    int combine (int self, int group, int role, long long blockStart, double sampleRate, float* levelDb, float* floorDb) const noexcept;

    /** Message thread (display, list): the members of `group`. */
    struct Member { int slot = -1, role = 0; bool fresh = false; char name[kNameLength] {}; };
    int members (int group, Member* out, int maxMembers) const noexcept;

    /** Grid frequency of point j. */
    [[nodiscard]] static double pointHz (int j) noexcept;
    /** Length of a frame in samples at a rate. */
    [[nodiscard]] static long long frameSamples (double sampleRate) noexcept;

    /** For tests: forget every slot. */
    void clearForTests() noexcept;

private:
    struct Frame
    {
        std::atomic<unsigned> sequence { 0 };
        std::atomic<long long> index { -1 };   // timeline frame index (-1: none); the live frame keeps its wall time
        std::atomic<long long> wallMs { 0 };
        std::array<std::atomic<float>, kPoints> level {}, floor {};
    };
    struct Slot
    {
        std::atomic<bool> used { false };
        std::atomic<int> group { 0 }, role { 2 };
        std::atomic<unsigned> nameSequence { 0 };
        std::array<std::atomic<char>, kNameLength> name {};
        std::array<Frame, kFrames> frames;      // by timeline index modulo kFrames
        Frame live;                             // the newest one, for a stopped transport
    };
    static void write (Frame& f, long long index, long long wallMs, const float* level, const float* floor) noexcept;
    /** Copies a frame if it is complete; false while it is being written. */
    static bool read (const Frame& f, long long& index, long long& wallMs, float* level, float* floor) noexcept;
    static long long nowMs() noexcept;

    std::array<Slot, kSlots> slots;
};
} // namespace spectrair
