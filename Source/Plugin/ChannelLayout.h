#pragma once

#include "Engine/Channels.h"
#include "Parameters/ParameterLayout.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace spectrair
{
/** The roles of the channels of a main bus layout (up to 16 channels) for a Surround Link mode, written to out[0..n):
      - the LFE (and LFE2) is not processed: it keeps its latency and the output stage only;
      - All Channels: one group; Mirrored Pairs: left and right speakers of the same position share a group, every
        other channel has its own (discrete channels pair up in order); Each Channel: one group each;
      - loudness weights of ITU-R BS.1770: 1.41 for ear-level channels 60 to 120 degrees off-centre (surrounds, side
        surrounds, wides), 1 otherwise.
    Returns the number of channels described. Not for the audio thread (AudioChannelSet may allocate). */
int channelRoles (const juce::AudioChannelSet& layout, params::SurroundLink link, ChannelRole* out);

/** True for the main bus layouts the plug-in accepts: 1 to 16 channels, not ambisonic. */
bool isSupportedMainLayout (const juce::AudioChannelSet& layout);
} // namespace spectrair
