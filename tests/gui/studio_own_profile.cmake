# MG-5234: the guard over every start of the studio program (build.studio_own_profile). The unit (test_studio_profile) and
# the proof with a stand-in person (test_studio_own_profile) are registered by their file names.
add_test(NAME build.studio_own_profile COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_own_profile" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/studio_own_profile_test.cmake")
set_tests_properties(build.studio_own_profile PROPERTIES TIMEOUT 120)
if(TARGET midigenesis_studio AND TARGET midigenesis_ws)
    add_test(NAME studio.startup_own_profile COMMAND ${CMAKE_COMMAND} "-DSTUDIO=$<TARGET_FILE:midigenesis_studio>"
        "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_startup_own_profile"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/qt/studio_startup_own_profile.cmake")
    # RESOURCE_LOCK qt-offscreen keeps it apart from the other starts of the real program (MG-5205).
    set_tests_properties(studio.startup_own_profile PROPERTIES TIMEOUT 240 RESOURCE_LOCK qt-offscreen ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
