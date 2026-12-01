file(GLOB MG_GUI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/*.h")
list(FILTER MG_GUI_SOURCES EXCLUDE REGEX "/main\\.cpp$")
add_library(mg_gui STATIC ${MG_GUI_SOURCES})
target_include_directories(mg_gui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(mg_gui PUBLIC mg_qtsupport mg_mcp mg_workspace_qt Qt6::Widgets Qt6::Gui Qt6::Concurrent)
set_target_properties(mg_gui PROPERTIES AUTOMOC ON)
# MG-429: optional accelerated layered-roll surface (QOpenGLWidget). Without the modules the software path is the only
# one (the render probe then reports module_unavailable).
find_package(Qt6 QUIET COMPONENTS OpenGL OpenGLWidgets)
if(TARGET Qt6::OpenGLWidgets)
    target_link_libraries(mg_gui PUBLIC Qt6::OpenGL Qt6::OpenGLWidgets)
    target_compile_definitions(mg_gui PUBLIC MG_HAVE_QT_OPENGL=1)
endif()
mg_apply_flags(mg_gui)

qt_add_executable(midigenesis_studio WIN32 main.cpp)
target_link_libraries(midigenesis_studio PRIVATE mg_gui)
mg_apply_flags(midigenesis_studio)

# Ship the model/SoundFont manifests next to the studio so the model manager can show license status.
add_custom_command(TARGET midigenesis_studio POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/models" "$<TARGET_FILE_DIR:midigenesis_studio>/models")
