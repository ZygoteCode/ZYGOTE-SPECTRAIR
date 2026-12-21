#pragma once

// Section timing for spectrair_perf --profile, compiled in only with ZYGOTE_PROFILE=ON (SPECTRAIR_PROFILE).
// Sections may nest; each reports its own total, the nested ones included. Not thread-safe: tools only.
#if SPECTRAIR_PROFILE

 #include <cstdint>
 #include <vector>
 #if defined(_MSC_VER)
  #include <intrin.h>
 #else
  #include <x86intrin.h>
 #endif

namespace spectrair::profile
{
struct Section { const char* name; std::uint64_t cycles = 0; };
inline std::vector<Section>& sections() { static std::vector<Section> s; return s; }
inline int add (const char* name) { sections().push_back ({ name }); return (int) sections().size() - 1; }
struct Scope
{
    explicit Scope (int i) noexcept : id (i), start (__rdtsc()) {}
    ~Scope() { sections()[(std::size_t) id].cycles += __rdtsc() - start; }
    int id;
    std::uint64_t start;
};
} // namespace spectrair::profile

 #define SPECTRAIR_CONCAT2(a, b) a##b
 #define SPECTRAIR_CONCAT(a, b) SPECTRAIR_CONCAT2 (a, b)
 #define SPECTRAIR_SCOPE(name) \
    static const int SPECTRAIR_CONCAT (sectionId, __LINE__) = ::spectrair::profile::add (name); \
    const ::spectrair::profile::Scope SPECTRAIR_CONCAT (sectionScope, __LINE__) (SPECTRAIR_CONCAT (sectionId, __LINE__))
#else
 #define SPECTRAIR_SCOPE(name) ((void) 0)
#endif
