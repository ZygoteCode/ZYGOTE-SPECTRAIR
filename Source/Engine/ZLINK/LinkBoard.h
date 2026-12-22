#pragma once

#include <array>
#include <atomic>

namespace spectrair
{
/** ZLINK - instances that talk. A board shared by every instance of the plug-in in one process: each instance in a
    group publishes, once per block, the spectrum of its input on a common grid (power density, dBFS per Hz, at 120
    points a twelfth of an octave apart from 20 Hz), and reads the combined spectrum of the instances of its group that
    rank above it (Lead > Support > Background). That spectrum takes the place of a sidechain for the Unmask rule:
    no routing, any number of tracks.

    Exchange: single writer per slot, any number of readers, no locks and no allocation (a sequence number per frame:
    a reader that meets a frame being written skips it). Every slot keeps its last kFrames frames with the host
    timeline position at which each block ended. A reader asks for frames that ended at or before the start of its own
    block: hosts finish block N of every track before any track starts block N + 1, so the answer does not depend on
    which track the host happens to process first - two bounces are the same. Without a play position (stopped
    transport, offline tools) the newest frame of the last 250 ms is used.

    Only instances in the same process see each other: a host that runs plug-ins in separate processes (sandboxes,
    bridges) separates them. */
class LinkBoard
{
public:
    static constexpr int kSlots = 64, kPoints = 120, kFrames = 8, kNameLength = 64;
    static constexpr double kLowestHz = 20.0, kStepOct = 1.0 / 12.0;

    /** The process-wide board. */
    static LinkBoard& shared() noexcept;

    /** A free slot (message thread, at construction), or -1 when all are taken. */
    int join() noexcept;
    void leave (int slot) noexcept;
    /** Group 0 (none) .. 8, role 0 Lead, 1 Support, 2 Background. */
    void setMembership (int slot, int group, int role) noexcept;
    /** Track name shown to the other instances (message thread). */
    void setName (int slot, const char* utf8) noexcept;

    /** Audio thread of the slot's owner: the block that ended at `position` (timeline samples; -1: unknown). */
    void publish (int slot, long long position, const float* densityDb, const float* floorDb) noexcept;

    /** Audio thread of a reader: the instances of `group` that rank above `role`, power-summed into levelDb / floorDb
        (dBFS per Hz per grid point). blockStart: timeline position where the reader's block starts (-1: unknown).
        Returns how many instances it heard (0: the outputs are untouched). */
    int combine (int self, int group, int role, long long blockStart, double sampleRate, float* levelDb, float* floorDb) const noexcept;

    /** Message thread (display, list): how many slots are in `group`, and the name and role of the i-th of them. */
    struct Member { int slot = -1, role = 0; bool fresh = false; char name[kNameLength] {}; };
    int members (int group, Member* out, int maxMembers) const noexcept;

    /** Grid frequency of point j. */
    [[nodiscard]] static double pointHz (int j) noexcept;

    /** For tests: forget every slot. */
    void clearForTests() noexcept;

private:
    struct Frame
    {
        std::atomic<unsigned> sequence { 0 };
        std::atomic<long long> position { -1 };
        std::atomic<long long> wallMs { 0 };
        std::array<std::atomic<float>, kPoints> level {}, floor {};
    };
    struct Slot
    {
        std::atomic<bool> used { false };
        std::atomic<int> group { 0 }, role { 2 }, next { 0 };
        std::atomic<unsigned> nameSequence { 0 };
        std::array<std::atomic<char>, kNameLength> name {};
        std::array<Frame, kFrames> frames;
    };
    /** Copies frame `f` of slot `s` if it is complete; false while it is being written. */
    bool readFrame (const Slot& s, int f, long long& position, long long& wallMs, float* level, float* floor) const noexcept;
    static long long nowMs() noexcept;

    std::array<Slot, kSlots> slots;
};
} // namespace spectrair
