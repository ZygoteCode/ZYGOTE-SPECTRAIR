include(Catch)

# ------------------------------------------------------------------------------
#  DSP tests: unit + regression tests of the JUCE-independent library
# ------------------------------------------------------------------------------
add_executable(spectrair_tests
    Support/AllocationCounter.cpp
    Unit/SmokeTests.cpp
    Unit/FftTests.cpp
    Unit/StftTests.cpp
    Unit/ScaleTests.cpp
    Unit/EngineTests.cpp
    Unit/ControlTests.cpp
    Unit/SimdTests.cpp
    Unit/ZeroLatencyTests.cpp
    Unit/SongProfileTests.cpp
    Unit/ToneMatchTests.cpp
    Unit/LearnAndSessionTests.cpp
    Unit/SurroundTests.cpp
    Unit/LinkTests.cpp
    Unit/TonalFocusTests.cpp
    Unit/V05Tests.cpp
    Unit/LostBandTests.cpp
)
target_include_directories(spectrair_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(spectrair_tests PRIVATE spectrair_dsp Catch2::Catch2WithMain)
zygote_apply_compiler_options(spectrair_tests)
set_target_properties(spectrair_tests PROPERTIES FOLDER "SPECTRAIR/Tests")
catch_discover_tests(spectrair_tests DISCOVERY_MODE PRE_TEST)

# ------------------------------------------------------------------------------
#  Plugin integration tests (JUCE side) and real VST3 hosting of the built bundle
# ------------------------------------------------------------------------------
if (ZYGOTE_HAVE_PLUGIN)
    add_executable(spectrair_plugin_tests Integration/PluginTests.cpp)
    target_include_directories(spectrair_plugin_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(spectrair_plugin_tests PRIVATE spectrair_plugin_shared Catch2::Catch2WithMain)
    set_target_properties(spectrair_plugin_tests PROPERTIES FOLDER "SPECTRAIR/Tests")
    catch_discover_tests(spectrair_plugin_tests DISCOVERY_MODE PRE_TEST)

    add_executable(spectrair_vst3_host_tests Integration/Vst3HostTests.cpp)
    target_compile_definitions(spectrair_vst3_host_tests PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=0
        SPECTRAIR_VST3_PATH="${CMAKE_BINARY_DIR}/Source/Plugin/ZygoteSpectrair_artefacts/$<CONFIG>/VST3/ZYGOTE SPECTRAIR.vst3")
    target_link_libraries(spectrair_vst3_host_tests PRIVATE
        juce::juce_audio_processors juce::juce_recommended_config_flags Catch2::Catch2WithMain)
    add_dependencies(spectrair_vst3_host_tests ZygoteSpectrair_VST3)
    set_target_properties(spectrair_vst3_host_tests PROPERTIES FOLDER "SPECTRAIR/Tests")
    catch_discover_tests(spectrair_vst3_host_tests DISCOVERY_MODE PRE_TEST)
endif()
