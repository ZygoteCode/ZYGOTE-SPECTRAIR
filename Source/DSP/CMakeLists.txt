# spectrair_dsp: every piece of signal processing lives here, independent of JUCE and of any GUI.
# The plugin, the offline renderer and the tests all link this one library.

add_library(spectrair_dsp STATIC
    Core/DspInfo.cpp
    Core/Fft.cpp
    Analysis/StftProcessor.cpp
    ../Engine/ZAPE/SpectralAnalyzer.cpp
    ../Engine/ZAPE/FormantTracker.cpp
    ../Engine/ZAPE/MaskingModel.cpp
    ../Engine/ZHRE/HarmonicExciter.cpp
    ../Engine/ZHRE/BandRestorer.cpp
    ../Engine/SpectrairEngine.cpp
)

target_include_directories(spectrair_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_compile_features(spectrair_dsp PUBLIC cxx_std_20)
zygote_apply_compiler_options(spectrair_dsp)
set_target_properties(spectrair_dsp PROPERTIES FOLDER "SPECTRAIR")
