#include "Engine/SessionData.h"

#include <cstring>
#include <functional>

namespace spectrair::session
{
namespace
{
using Tag = std::array<char, 4>;

class Writer
{
public:
    explicit Writer (const char* magic) { bytes.insert (bytes.end(), magic, magic + 4); u32 (1); }
    template <typename Container>
    void block (Tag tag, const Container& values)
    {
        bytes.insert (bytes.end(), tag.begin(), tag.end());
        u32 ((std::uint32_t) values.size());
        for (auto v : values)
        {
            const float f = (float) v;
            std::uint32_t bits;
            std::memcpy (&bits, &f, 4);
            u32 (bits);
        }
    }
    std::vector<std::uint8_t> bytes;

private:
    void u32 (std::uint32_t v) { for (int i = 0; i < 4; ++i) bytes.push_back ((std::uint8_t) (v >> (8 * i))); }
};

/** Calls f(tag, values, count) for every block; false when the bytes are not of this kind. */
bool readBlocks (const std::uint8_t* data, std::size_t size, const char* magic, const std::function<void (const Tag&, const float*, std::size_t)>& f)
{
    if (data == nullptr || size < 8 || std::memcmp (data, magic, 4) != 0)
        return false;
    auto u32 = [&] (std::size_t at) { std::uint32_t v = 0; for (int i = 0; i < 4; ++i) v |= (std::uint32_t) data[at + (std::size_t) i] << (8 * i); return v; };
    std::vector<float> values;
    for (std::size_t at = 8; at + 8 <= size;)
    {
        Tag tag;
        std::memcpy (tag.data(), data + at, 4);
        const std::size_t count = u32 (at + 4);
        at += 8;
        if (count > (size - at) / 4)
            return false; // cut short
        values.resize (count);
        for (std::size_t i = 0; i < count; ++i)
        {
            const std::uint32_t bits = u32 (at + 4 * i);
            std::memcpy (&values[i], &bits, 4);
        }
        f (tag, values.data(), count);
        at += 4 * count;
    }
    return true;
}

template <typename Array>
void take (Array& to, const float* values, std::size_t count)
{
    for (std::size_t i = 0; i < std::min (count, to.size()); ++i)
        to[i] = (typename Array::value_type) values[i];
}

void writeSpectrum (Writer& w, const LongTermSpectrum& s)
{
    w.block ({ 'L', 'T', 'A', 'S' }, s.db);
    w.block ({ 'L', 'T', 'P', 'S' }, s.pauseDb);
    w.block ({ 'L', 'T', 'S', 'C' }, std::array<double, 2> { s.seconds, s.pauseSeconds });
}

bool readSpectrum (const Tag& tag, const float* v, std::size_t n, LongTermSpectrum& s)
{
    if (tag == Tag { 'L', 'T', 'A', 'S' }) { take (s.db, v, n); return true; }
    if (tag == Tag { 'L', 'T', 'P', 'S' }) { take (s.pauseDb, v, n); return true; }
    if (tag == Tag { 'L', 'T', 'S', 'C' } && n >= 2) { s.seconds = v[0]; s.pauseSeconds = v[1]; return true; }
    return false;
}
} // namespace

std::vector<std::uint8_t> write (const SongProfile& p)
{
    Writer w ("ZSPS");
    for (int part = 0; part < SongProfile::kParts; ++part)
    {
        const auto& e = p.parts[(std::size_t) part];
        const SongProfile::Curve* curves[] = { &e.narrow, &e.wide, &e.narrowAny, &e.wideAny, &e.noteNarrow, &e.noteWide, &e.voice };
        for (int c = 0; c < 7; ++c)
            w.block ({ 'E', (char) ('0' + part), (char) ('0' + c), ' ' }, *curves[c]);
    }
    w.block ({ 'F', 'L', 'O', 'R' }, p.floor);
    w.block ({ 'V', 'A', 'L', 'S' }, std::array<double, 6> { p.seconds, p.hfLevelDb, p.voice, p.cutoffHz, (double) p.stereoMode, p.keyed ? 1.0 : 0.0 });
    writeSpectrum (w, p.spectrum);
    return w.bytes;
}

std::vector<std::uint8_t> write (const LongTermSpectrum& s)
{
    Writer w ("ZSPR");
    writeSpectrum (w, s);
    return w.bytes;
}

bool read (const std::uint8_t* data, std::size_t size, SongProfile& p)
{
    SongProfile out;
    const bool ok = readBlocks (data, size, "ZSPS", [&] (const Tag& tag, const float* v, std::size_t n) {
        if (tag[0] == 'E' && tag[3] == ' ')
        {
            const int part = tag[1] - '0', c = tag[2] - '0';
            if (part < 0 || part >= SongProfile::kParts || c < 0 || c >= 7)
                return;
            auto& e = out.parts[(std::size_t) part];
            SongProfile::Curve* curves[] = { &e.narrow, &e.wide, &e.narrowAny, &e.wideAny, &e.noteNarrow, &e.noteWide, &e.voice };
            take (*curves[c], v, n);
        }
        else if (tag == Tag { 'F', 'L', 'O', 'R' })
            take (out.floor, v, n);
        else if (tag == Tag { 'V', 'A', 'L', 'S' } && n >= 6)
        {
            out.seconds = v[0]; out.hfLevelDb = v[1]; out.voice = v[2]; out.cutoffHz = v[3];
            out.stereoMode = (int) v[4]; out.keyed = v[5] > 0.5f;
        }
        else
            readSpectrum (tag, v, n, out.spectrum);
    });
    if (ok)
        p = out;
    return ok;
}

bool read (const std::uint8_t* data, std::size_t size, LongTermSpectrum& s)
{
    LongTermSpectrum out;
    const bool ok = readBlocks (data, size, "ZSPR", [&] (const Tag& tag, const float* v, std::size_t n) { readSpectrum (tag, v, n, out); });
    if (ok)
        s = out;
    return ok;
}
} // namespace spectrair::session
