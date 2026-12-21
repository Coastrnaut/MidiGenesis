# MG-3840 (MG-2199 part 3): window user flows W7-43, W7-47, W7-54, W7-67 (gui.window_user_flows) and W7-118 / S-19
# (gui.studio_missing_runtime, Windows only: listed in tests/windows_only.cmake). Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is tests/.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests test_window_user_flows "${CMAKE_CURRENT_SOURCE_DIR}/gui/test_window_user_flows.cpp")
    target_link_libraries(test_window_user_flows PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets)
    set_target_properties(test_window_user_flows PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_window_user_flows)
    add_test(NAME gui.window_user_flows COMMAND mg_studio_tests test_window_user_flows)
    set_tests_properties(gui.window_user_flows PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_studio)
    mg_test_program(mg_qt_tests test_studio_missing_runtime "${CMAKE_CURRENT_SOURCE_DIR}/gui/test_studio_missing_runtime.cpp")
    target_link_libraries(test_studio_missing_runtime PRIVATE Qt6::Test Qt6::Core)
    target_compile_definitions(test_studio_missing_runtime PRIVATE MG_STUDIO_EXE="$<TARGET_FILE:midigenesis_studio>"
        MG_QT_BIN_DIR="${MG_QT_BIN_DIR}" MG_TROUBLESHOOTING_GUIDE="${PROJECT_SOURCE_DIR}/docs/guides/troubleshooting.md")
    set_target_properties(test_studio_missing_runtime PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_studio_missing_runtime)
    add_dependencies(test_studio_missing_runtime midigenesis_studio)
    add_test(NAME gui.studio_missing_runtime COMMAND mg_qt_tests test_studio_missing_runtime)
    # RESOURCE_LOCK qt-offscreen: the complete-program case starts the real studio program, which reads the person's
    # settings store as studio.startup does, so it never runs beside another real-program start.
    set_tests_properties(gui.studio_missing_runtime PROPERTIES TIMEOUT 180 RESOURCE_LOCK qt-offscreen ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
