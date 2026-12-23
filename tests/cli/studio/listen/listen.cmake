# MG-1140 (the refactor plan): `studio listen packet|unblind` through the real executables (label `listen`; judged by exit code).
# Included from tests/CMakeLists.txt after the fluidsynth area, so the substitute FluidSynth target is known.
set(MG_LISTEN_CLI "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/listen")
mg_test_program(mg_core_tests listening_songs_make "${CMAKE_CURRENT_SOURCE_DIR}/analysis/listening/make_listen_songs.cpp")
target_link_libraries(listening_songs_make PRIVATE mg_core)
mg_apply_flags(listening_songs_make)
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    set(_mg_listen_fake "")
    set(_mg_listen_fake_np "")
    if(TARGET fake_fluidsynth)
        set(_mg_listen_fake "$<TARGET_FILE:fake_fluidsynth>")
    endif()
    if(TARGET fake_fluidsynth_no_pressure)
        set(_mg_listen_fake_np "$<TARGET_FILE:fake_fluidsynth_no_pressure>")
    endif()
    foreach(_part inputs packet unblind check)
        add_test(NAME listen.cli_${_part}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                    "-DMAKE=$<TARGET_FILE:mg_core_tests>" "-DEVID=$<TARGET_FILE:mg_evidence>" "-DFAKE=${_mg_listen_fake}" "-DFAKE_NO_PRESSURE=${_mg_listen_fake_np}" "-DPART=${_part}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/listen_cli_${_part}" -P "${MG_LISTEN_CLI}/listen_cli.cmake")
        set_tests_properties(listen.cli_${_part} PROPERTIES TIMEOUT 900 LABELS listen
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# T038: G7 fade-in measurement through the oscillator and the substitute FluidSynth library (per-check numbers logged).
mg_test_program(mg_core_tests listening_g7_render_check "${CMAKE_CURRENT_SOURCE_DIR}/analysis/listening/test_g7_render_paths.cpp")
target_link_libraries(listening_g7_render_check PRIVATE mg_core)
mg_apply_flags(listening_g7_render_check)
if(TARGET fake_fluidsynth)
    add_test(NAME listen.g7_render_paths COMMAND mg_core_tests listening_g7_render_check "$<TARGET_FILE:fake_fluidsynth>")
    set_tests_properties(listen.g7_render_paths PROPERTIES TIMEOUT 300 LABELS listen)
endif()
