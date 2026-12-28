# MG-5234: the guard over every start of the studio program (build.studio_own_profile). The unit (test_studio_profile) and
# the proof with a stand-in person (test_studio_own_profile) are registered by their file names.
add_test(NAME build.studio_own_profile COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_own_profile" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/studio_own_profile_test.cmake")
set_tests_properties(build.studio_own_profile PROPERTIES TIMEOUT 120)
