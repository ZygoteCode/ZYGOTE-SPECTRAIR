#pragma once

namespace spectrair
{
/** Channels the engine processes at most: 9.1.6 (a Dolby Atmos bed) and any smaller discrete layout. */
inline constexpr int kMaxChannels = 16;

/** What the engine does with one channel of a layout with more than two channels.
    group: channels of one group share one analysis and one cut (a pair of mirrored speakers, or every channel);
    processed: false for the LFE, which only gets the latency and the output stage;
    loudnessWeight: its weight in the loudness meters and the gain match (ITU-R BS.1770: 1.41 for the surrounds). */
struct ChannelRole
{
    int group = 0;
    bool processed = true;
    double loudnessWeight = 1.0;
};
} // namespace spectrair
