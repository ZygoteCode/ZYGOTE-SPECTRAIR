#pragma once

#include "Engine/SongProfile.h"
#include "Engine/ZRM/LongTermSpectrum.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace spectrair::session
{
/** The song profile and a reference spectrum as bytes, for the session (the plug-in stores them in its state).
    A header ("ZSPS" or "ZSPR", format 1), then blocks: a four-letter tag, a count and that many little-endian float32
    values. Unknown tags are skipped and missing ones keep their defaults, so older and newer versions read each other. */
std::vector<std::uint8_t> write (const SongProfile& profile);
std::vector<std::uint8_t> write (const LongTermSpectrum& spectrum);
bool read (const std::uint8_t* data, std::size_t size, SongProfile& profile);
bool read (const std::uint8_t* data, std::size_t size, LongTermSpectrum& spectrum);
} // namespace spectrair::session
