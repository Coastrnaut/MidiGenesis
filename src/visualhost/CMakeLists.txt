# MG-296 optional visualiser host: loads a user-installed libprojectM at runtime (no link-time dependency) and
# renders a MidiGenesis visual feed offscreen. Qt Gui is used only here, for the OpenGL context.
add_executable(midigenesis_visualhost main.cpp)
target_link_libraries(midigenesis_visualhost PRIVATE mg_qtsupport Qt6::Gui)
mg_apply_flags(midigenesis_visualhost)
