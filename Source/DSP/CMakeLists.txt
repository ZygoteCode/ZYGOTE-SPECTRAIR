# spectrair_dsp: every piece of signal processing lives here, independent of JUCE and of any GUI.
# The plugin, the offline renderer and the tests all link this one library.

add_library(spectrair_dsp STATIC
    Core/DspInfo.cpp
    Core/Fft.cpp
    Simd/Kernels.cpp
    Simd/KernelsAvx2.cpp
    Analysis/StftProcessor.cpp
    ../Engine/ZAPE/SpectralAnalyzer.cpp
    ../Engine/ZAPE/LongTermEvidence.cpp
    ../Engine/ZRM/SpectrumAverage.cpp
    ../Engine/ZRM/ToneMatch.cpp
    ../Engine/ZLS/SettingsSearch.cpp
    ../Engine/ZLS/SoundEvidence.cpp
    ../Engine/ZLINK/LinkBoard.cpp
    ../Engine/ZLD/LearnedDetector.cpp
    ../Engine/SessionData.cpp
    ../Engine/ZAPE/FormantTracker.cpp
    ../Engine/ZAPE/MaskingModel.cpp
    ../Engine/ZHRE/HarmonicExciter.cpp
    ../Engine/ZHRE/BandRestorer.cpp
    ../Engine/ZHRE/LostBand.cpp
    ../Engine/ZRCS/DynamicBank.cpp
    ../Engine/SpectrairEngine.cpp
)

target_include_directories(spectrair_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_compile_features(spectrair_dsp PUBLIC cxx_std_20)
zygote_apply_compiler_options(spectrair_dsp)
# One file is compiled for AVX2 + FMA; it runs only after a CPU check (Simd/Kernels.cpp). Everything else keeps
# the x86-64 baseline. Without fast-math the results stay reproducible.
if (MSVC)
    set_source_files_properties(Simd/KernelsAvx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
elseif (CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64|i[3-6]86")
    set_source_files_properties(Simd/KernelsAvx2.cpp PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
endif()
if (ZYGOTE_PROFILE)
    target_compile_definitions(spectrair_dsp PUBLIC SPECTRAIR_PROFILE=1)
endif()
set_target_properties(spectrair_dsp PROPERTIES FOLDER "SPECTRAIR")
