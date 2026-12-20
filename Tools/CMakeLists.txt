# spectrair_render: offline renderer driven by the Python research harness (Research/Python).
add_executable(spectrair_render
    RenderTool/Main.cpp
    RenderTool/WavFile.cpp
)
target_link_libraries(spectrair_render PRIVATE spectrair_dsp)
zygote_apply_compiler_options(spectrair_render)
set_target_properties(spectrair_render PROPERTIES FOLDER "SPECTRAIR")
