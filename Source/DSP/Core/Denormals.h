#pragma once

#if defined(_M_X64) || defined(__x86_64__) || defined(_M_IX86) || defined(__i386__)
 #include <xmmintrin.h>
 #define SPECTRAIR_HAS_SSE 1
#endif

namespace spectrair
{
/** Sets flush-to-zero and denormals-are-zero for the lifetime of the object (audio thread entry
    points), restoring the previous state afterwards. No effect on non-x86 targets. */
class ScopedFlushDenormals
{
public:
    ScopedFlushDenormals() noexcept
    {
#if SPECTRAIR_HAS_SSE
        previous = _mm_getcsr();
        _mm_setcsr (previous | 0x8040u); // FTZ (bit 15) | DAZ (bit 6)
#endif
    }
    ~ScopedFlushDenormals() noexcept
    {
#if SPECTRAIR_HAS_SSE
        _mm_setcsr (previous);
#endif
    }
    ScopedFlushDenormals (const ScopedFlushDenormals&) = delete;
    ScopedFlushDenormals& operator= (const ScopedFlushDenormals&) = delete;

private:
    unsigned int previous = 0;
};
} // namespace spectrair
