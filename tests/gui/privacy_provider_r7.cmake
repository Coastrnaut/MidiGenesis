# R7-G006 (privacy and provider, local models) GUI tests. Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR
# is tests/.
# MG-2300 (extends MG-062) backlog.r8_027.ac01: the Play status names the sound source and the FluidSynth fallback cause.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests mg2300_play_fallback_reason "${CMAKE_CURRENT_SOURCE_DIR}/gui/mg2300_play_fallback_reason_test.cpp")
    target_link_libraries(mg2300_play_fallback_reason PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets)
    set_target_properties(mg2300_play_fallback_reason PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2300_play_fallback_reason)
    add_test(NAME backlog.r8_027.ac01 COMMAND mg_studio_tests mg2300_play_fallback_reason)
    set_tests_properties(backlog.r8_027.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
