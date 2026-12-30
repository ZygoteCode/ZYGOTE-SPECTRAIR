# ------------------------------------------------------------------------------
#  Shared plugin code (processor, editor, parameters, presets, UI): an INTERFACE library, so that
#  the plugin target and the integration tests compile exactly the same code.
# ------------------------------------------------------------------------------
add_library(spectrair_plugin_shared INTERFACE)

file(GLOB_RECURSE SPECTRAIR_FACTORY_PRESET_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/Presets/Factory/*.json")
if (SPECTRAIR_FACTORY_PRESET_FILES)
    juce_add_binary_data(spectrair_factory_presets
        HEADER_NAME SpectrairFactoryPresets.h
        NAMESPACE SpectrairFactoryPresets
        SOURCES ${SPECTRAIR_FACTORY_PRESET_FILES})
    set_target_properties(spectrair_factory_presets PROPERTIES FOLDER "SPECTRAIR")
    target_link_libraries(spectrair_plugin_shared INTERFACE spectrair_factory_presets)
endif()

set(SRC "${PROJECT_SOURCE_DIR}/Source")
target_sources(spectrair_plugin_shared INTERFACE
    "${SRC}/Plugin/PluginProcessor.cpp"
    "${SRC}/Plugin/PluginEditor.cpp"
    "${SRC}/Plugin/ChannelLayout.cpp"
    "${SRC}/Parameters/ParameterLayout.cpp"
    "${SRC}/Presets/PresetManager.cpp"
    "${SRC}/UI/PresetBar.cpp"
    "${SRC}/UI/PresetBrowser.cpp"
    "${SRC}/UI/ZygoteLookAndFeel.cpp"
    "${SRC}/UI/Controls.cpp"
    "${SRC}/UI/SpectrumDisplay.cpp"
    "${SRC}/UI/LearnView.cpp"
)
target_include_directories(spectrair_plugin_shared INTERFACE "${SRC}")
target_compile_definitions(spectrair_plugin_shared INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_USE_MP3AUDIOFORMAT=1
    ZYGOTE_VERSION_STRING="${PROJECT_VERSION}"
)
target_link_libraries(spectrair_plugin_shared INTERFACE
    spectrair_dsp
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# ------------------------------------------------------------------------------
#  Plugin target
# ------------------------------------------------------------------------------
juce_add_plugin(ZygoteSpectrair
    COMPANY_NAME                "ZygoteCode"
    COMPANY_WEBSITE             "https://github.com/ZygoteCode/ZYGOTE-SPECTRAIR"
    BUNDLE_ID                   "com.zygotecode.zygotespectrair"
    PLUGIN_MANUFACTURER_CODE    Zygt
    PLUGIN_CODE                 ZgSa
    PRODUCT_NAME                "ZYGOTE SPECTRAIR"
    PLUGIN_NAME                 "ZYGOTE SPECTRAIR"
    DESCRIPTION                 "Intelligent spectral processor: resonance control, perceptual enhancement, harmonic air"
    VERSION                     "${PROJECT_VERSION}"
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Fx EQ
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     ${ZYGOTE_COPY_PLUGIN}
    VST3_AUTO_MANIFEST          TRUE
)
target_link_libraries(ZygoteSpectrair PRIVATE spectrair_plugin_shared)
set_target_properties(ZygoteSpectrair PROPERTIES FOLDER "SPECTRAIR")
