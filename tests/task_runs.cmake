# Task runs of the studio and the command line: repairs, stage progress, resume routing, the coordinator's limits.

# MG-2188: after a local repair the global checks run again on the whole song (read from the run log of `studio auto`).
if(TARGET midigenesis_ws)
    add_test(NAME backlog.cap_0550.ac01_re_check_whole_song_after_local_repa
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/whole_song_recheck"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/orchestration/recheck/whole_song_recheck.cmake")
    set_tests_properties(backlog.cap_0550.ac01_re_check_whole_song_after_local_repa PROPERTIES
        PASS_REGULAR_EXPRESSION "whole_song_recheck: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
