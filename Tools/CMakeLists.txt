# spectrair_render: offline renderer driven by the Python research harness (Research/Python).
add_executable(spectrair_render
    RenderTool/Main.cpp
    RenderTool/WavFile.cpp
)
target_link_libraries(spectrair_render PRIVATE spectrair_dsp)
zygote_apply_compiler_options(spectrair_render)
set_target_properties(spectrair_render PROPERTIES FOLDER "SPECTRAIR")

# spectrair_ui_snapshot: renders the editor off-screen to a PNG (UI review without a host).
if (ZYGOTE_HAVE_PLUGIN)
    add_executable(spectrair_ui_snapshot UISnapshot/Main.cpp)
    target_link_libraries(spectrair_ui_snapshot PRIVATE spectrair_plugin_shared)
    set_target_properties(spectrair_ui_snapshot PROPERTIES FOLDER "SPECTRAIR")
endif()

# spectrair_perf: CPU cost of the engine per quality mode.
add_executable(spectrair_perf PerfTool/Main.cpp)
target_link_libraries(spectrair_perf PRIVATE spectrair_dsp)
zygote_apply_compiler_options(spectrair_perf)
set_target_properties(spectrair_perf PROPERTIES FOLDER "SPECTRAIR")
