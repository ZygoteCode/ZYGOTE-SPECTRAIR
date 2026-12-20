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
)
target_include_directories(spectrair_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(spectrair_tests PRIVATE spectrair_dsp Catch2::Catch2WithMain)
zygote_apply_compiler_options(spectrair_tests)
set_target_properties(spectrair_tests PROPERTIES FOLDER "SPECTRAIR/Tests")
catch_discover_tests(spectrair_tests DISCOVERY_MODE PRE_TEST)
