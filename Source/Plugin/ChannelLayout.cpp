#include "Plugin/ChannelLayout.h"

#include <array>
#include <utility>

namespace spectrair
{
namespace
{
using T = juce::AudioChannelSet::ChannelType;

/** The speaker on the other side of the same position, or `unknown` for a channel without one. */
T mirrorOf (T type) noexcept
{
    static constexpr std::array<std::pair<T, T>, 13> pairs { {
        { T::left, T::right }, { T::leftCentre, T::rightCentre }, { T::leftSurround, T::rightSurround },
        { T::leftSurroundSide, T::rightSurroundSide }, { T::leftSurroundRear, T::rightSurroundRear }, { T::wideLeft, T::wideRight },
        { T::topFrontLeft, T::topFrontRight }, { T::topSideLeft, T::topSideRight }, { T::topRearLeft, T::topRearRight },
        { T::bottomFrontLeft, T::bottomFrontRight }, { T::bottomSideLeft, T::bottomSideRight },
        { T::bottomRearLeft, T::bottomRearRight }, { T::proximityLeft, T::proximityRight } } };
    for (const auto& [a, b] : pairs)
    {
        if (type == a) return b;
        if (type == b) return a;
    }
    return T::unknown;
}

double weightOf (T type) noexcept
{
    switch (type)
    {
        case T::leftSurround: case T::rightSurround: case T::leftSurroundSide: case T::rightSurroundSide:
        case T::wideLeft: case T::wideRight:
            return 1.41;
        default:
            return 1.0;
    }
}
} // namespace

int channelRoles (const juce::AudioChannelSet& layout, params::SurroundLink link, ChannelRole* out)
{
    const int n = juce::jmin (layout.size(), kMaxChannels);
    std::array<int, kMaxChannels> group {};
    group.fill (-1);
    int next = 0;
    for (int c = 0; c < n; ++c)
    {
        const T type = layout.getTypeOfChannel (c);
        const bool lfe = type == T::LFE || type == T::LFE2;
        out[c] = ChannelRole { 0, ! lfe, lfe ? 0.0 : weightOf (type) };
        if (lfe || group[(std::size_t) c] >= 0)
            continue;
        switch (link)
        {
            case params::SurroundLink::All:
                group[(std::size_t) c] = 0;
                next = 1;
                break;
            case params::SurroundLink::Each:
                group[(std::size_t) c] = next++;
                break;
            case params::SurroundLink::Pairs:
            {
                group[(std::size_t) c] = next;
                const bool discrete = (int) type >= (int) T::discreteChannel0;
                for (int d = c + 1; d < n; ++d)
                {
                    const T other = layout.getTypeOfChannel (d);
                    const bool mirrored = discrete ? (c % 2 == 0 && d == c + 1) : (mirrorOf (type) != T::unknown && other == mirrorOf (type));
                    if (mirrored && group[(std::size_t) d] < 0 && other != T::LFE && other != T::LFE2)
                    {
                        group[(std::size_t) d] = next;
                        break;
                    }
                }
                ++next;
                break;
            }
        }
    }
    for (int c = 0; c < n; ++c)
        out[c].group = juce::jmax (0, group[(std::size_t) c]);
    return n;
}

bool isSupportedMainLayout (const juce::AudioChannelSet& layout)
{
    if (layout.isDisabled() || layout.size() < 1 || layout.size() > kMaxChannels)
        return false;
    return layout.getAmbisonicOrder() < 0;
}
} // namespace spectrair
