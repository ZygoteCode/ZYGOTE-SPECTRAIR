#include "Engine/ZLINK/LinkBoard.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace spectrair
{
LinkBoard& LinkBoard::shared() noexcept
{
    static LinkBoard board; // static storage: no allocation, initialised once (thread-safe)
    return board;
}

double LinkBoard::pointHz (int j) noexcept
{
    return kLowestHz * std::exp2 (j * kStepOct);
}

long long LinkBoard::nowMs() noexcept
{
    return std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::steady_clock::now().time_since_epoch()).count();
}

int LinkBoard::join() noexcept
{
    for (int i = 0; i < kSlots; ++i)
    {
        bool expected = false;
        if (slots[(std::size_t) i].used.compare_exchange_strong (expected, true, std::memory_order_acq_rel))
        {
            Slot& s = slots[(std::size_t) i];
            s.group.store (0, std::memory_order_relaxed);
            s.role.store (2, std::memory_order_relaxed);
            for (auto& f : s.frames)
            {
                f.position.store (-1, std::memory_order_relaxed);
                f.wallMs.store (0, std::memory_order_relaxed);
            }
            setName (i, "");
            return i;
        }
    }
    return -1;
}

void LinkBoard::leave (int slot) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    Slot& s = slots[(std::size_t) slot];
    s.group.store (0, std::memory_order_release);
    s.used.store (false, std::memory_order_release);
}

void LinkBoard::setMembership (int slot, int group, int role) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    slots[(std::size_t) slot].group.store (std::max (0, group), std::memory_order_release);
    slots[(std::size_t) slot].role.store (std::clamp (role, 0, 2), std::memory_order_release);
}

void LinkBoard::setName (int slot, const char* utf8) noexcept
{
    if (slot < 0 || slot >= kSlots || utf8 == nullptr)
        return;
    Slot& s = slots[(std::size_t) slot];
    s.nameSequence.fetch_add (1, std::memory_order_acq_rel);
    bool ended = false;
    for (int i = 0; i < kNameLength; ++i)
    {
        const char c = (! ended && i < kNameLength - 1) ? utf8[i] : '\0';
        ended = ended || c == '\0';
        s.name[(std::size_t) i].store (c, std::memory_order_relaxed);
    }
    s.nameSequence.fetch_add (1, std::memory_order_release);
}

void LinkBoard::publish (int slot, long long position, const float* densityDb, const float* floorDb) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    Slot& s = slots[(std::size_t) slot];
    const int at = s.next.load (std::memory_order_relaxed);
    Frame& f = s.frames[(std::size_t) at];
    f.sequence.fetch_add (1, std::memory_order_acq_rel); // odd: being written
    std::atomic_thread_fence (std::memory_order_release);
    f.position.store (position, std::memory_order_relaxed);
    f.wallMs.store (nowMs(), std::memory_order_relaxed);
    for (int j = 0; j < kPoints; ++j)
    {
        f.level[(std::size_t) j].store (densityDb[j], std::memory_order_relaxed);
        f.floor[(std::size_t) j].store (floorDb[j], std::memory_order_relaxed);
    }
    f.sequence.fetch_add (1, std::memory_order_release); // even: complete
    s.next.store ((at + 1) % kFrames, std::memory_order_release);
}

bool LinkBoard::readFrame (const Slot& s, int index, long long& position, long long& wallMs, float* level, float* floor) const noexcept
{
    const Frame& f = s.frames[(std::size_t) index];
    const unsigned before = f.sequence.load (std::memory_order_acquire);
    if ((before & 1u) != 0u)
        return false;
    position = f.position.load (std::memory_order_relaxed);
    wallMs = f.wallMs.load (std::memory_order_relaxed);
    if (level != nullptr)
        for (int j = 0; j < kPoints; ++j)
        {
            level[j] = f.level[(std::size_t) j].load (std::memory_order_relaxed);
            floor[j] = f.floor[(std::size_t) j].load (std::memory_order_relaxed);
        }
    std::atomic_thread_fence (std::memory_order_acquire);
    return f.sequence.load (std::memory_order_relaxed) == before;
}

int LinkBoard::combine (int self, int group, int role, long long blockStart, double sampleRate, float* levelDb, float* floorDb) const noexcept
{
    if (group <= 0)
        return 0;
    std::array<double, kPoints> level {}, floor {};
    std::array<float, kPoints> l {}, fl {};
    int heard = 0;
    const long long now = nowMs();
    const long long maxAge = (long long) (0.25 * sampleRate);
    for (int i = 0; i < kSlots; ++i)
    {
        const Slot& s = slots[(std::size_t) i];
        if (i == self || ! s.used.load (std::memory_order_acquire) || s.group.load (std::memory_order_acquire) != group
            || s.role.load (std::memory_order_acquire) >= role)
            continue;
        // The frame to use: with a play position, the newest one that ended at or before the start of this block (and
        // not long before it); without one, the newest of the last 250 ms.
        int best = -1;
        long long bestPosition = -1, bestWall = -1;
        for (int f = 0; f < kFrames; ++f)
        {
            long long position = -1, wall = 0;
            if (! readFrame (s, f, position, wall, nullptr, nullptr))
                continue;
            if (blockStart >= 0)
            {
                if (position < 0 || position > blockStart || blockStart - position > maxAge || position <= bestPosition)
                    continue;
                best = f;
                bestPosition = position;
            }
            else if (now - wall <= 250 && wall > bestWall)
            {
                best = f;
                bestWall = wall;
            }
        }
        long long position = -1, wall = 0;
        if (best < 0 || ! readFrame (s, best, position, wall, l.data(), fl.data()))
            continue;
        for (int j = 0; j < kPoints; ++j)
        {
            level[(std::size_t) j] += std::pow (10.0, 0.1 * l[(std::size_t) j]);
            floor[(std::size_t) j] += std::pow (10.0, 0.1 * fl[(std::size_t) j]);
        }
        ++heard;
    }
    if (heard > 0)
        for (int j = 0; j < kPoints; ++j)
        {
            levelDb[j] = (float) (10.0 * std::log10 (level[(std::size_t) j] + 1.0e-30));
            floorDb[j] = (float) (10.0 * std::log10 (floor[(std::size_t) j] + 1.0e-30));
        }
    return heard;
}

int LinkBoard::members (int group, Member* out, int maxMembers) const noexcept
{
    int n = 0;
    const long long now = nowMs();
    for (int i = 0; i < kSlots && n < maxMembers; ++i)
    {
        const Slot& s = slots[(std::size_t) i];
        if (group <= 0 || ! s.used.load (std::memory_order_acquire) || s.group.load (std::memory_order_acquire) != group)
            continue;
        Member& m = out[n++];
        m.slot = i;
        m.role = s.role.load (std::memory_order_acquire);
        long long newest = 0;
        for (int f = 0; f < kFrames; ++f)
        {
            long long position = -1, wall = 0;
            if (readFrame (s, f, position, wall, nullptr, nullptr))
                newest = std::max (newest, wall);
        }
        m.fresh = now - newest <= 1000;
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const unsigned before = s.nameSequence.load (std::memory_order_acquire);
            for (int c = 0; c < kNameLength; ++c)
                m.name[c] = s.name[(std::size_t) c].load (std::memory_order_relaxed);
            std::atomic_thread_fence (std::memory_order_acquire);
            if ((before & 1u) == 0u && s.nameSequence.load (std::memory_order_relaxed) == before)
                break;
        }
        m.name[kNameLength - 1] = '\0';
    }
    return n;
}

void LinkBoard::clearForTests() noexcept
{
    for (int i = 0; i < kSlots; ++i)
        leave (i);
}
} // namespace spectrair
