# Per-area test list: fluidsynth (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-294 instrument preview / runtime-loaded FluidSynth backend. The core check runs in every preset (mock table).
mg_test_program(mg_core_tests fluidsynth_core_check core_standalone/fluidsynth_check.cpp)
target_link_libraries(fluidsynth_core_check PRIVATE mg_core)
mg_apply_flags(fluidsynth_core_check)
add_test(NAME core.fluidsynth_standalone COMMAND mg_core_tests fluidsynth_core_check)
set_tests_properties(core.fluidsynth_standalone PROPERTIES PASS_REGULAR_EXPRESSION "fluidsynth_check: OK")
# MG-3522: the SoundFont record beside sound files made with a SoundFont (mock table, Qt-free).
mg_test_program(mg_core_tests soundfont_record_check core_standalone/soundfont_record_check.cpp)
target_link_libraries(soundfont_record_check PRIVATE mg_core)
mg_apply_flags(soundfont_record_check)
add_test(NAME core.soundfont_record COMMAND mg_core_tests soundfont_record_check)
set_tests_properties(core.soundfont_record PROPERTIES PASS_REGULAR_EXPRESSION "soundfont_record_check: OK")
# MG-1992: tracks on one MIDI channel each sound with their own program (mock table and built-in sounds, Qt-free).
mg_test_program(mg_core_tests shared_channel_programs_check core_standalone/shared_channel_programs_check.cpp)
target_link_libraries(shared_channel_programs_check PRIVATE mg_core)
mg_apply_flags(shared_channel_programs_check)
add_test(NAME audio.shared_channel_programs COMMAND mg_core_tests shared_channel_programs_check)
set_tests_properties(audio.shared_channel_programs PROPERTIES PASS_REGULAR_EXPRESSION "shared_channel_programs_check: OK")
if(MIDIGENESIS_BUILD_QT)
    # Original substitute libraries exporting the FluidSynth entry points (not FluidSynth; never real evidence).
    add_library(fake_fluidsynth SHARED tools/fake_fluidsynth.cpp)
    add_library(fake_fluidsynth_incomplete SHARED tools/fake_fluidsynth.cpp)
    target_compile_definitions(fake_fluidsynth_incomplete PRIVATE MG_FAKE_INCOMPLETE)
    add_library(fake_fluidsynth_old SHARED tools/fake_fluidsynth.cpp)
    target_compile_definitions(fake_fluidsynth_old PRIVATE MG_FAKE_OLD)
    add_library(fake_fluidsynth_no_pressure SHARED tools/fake_fluidsynth.cpp)  # MG-4125: without the two pressure calls
    target_compile_definitions(fake_fluidsynth_no_pressure PRIVATE MG_FAKE_NO_PRESSURE)
    foreach(_fake fake_fluidsynth fake_fluidsynth_incomplete fake_fluidsynth_old fake_fluidsynth_no_pressure)
        mg_apply_flags(${_fake})
        # Chore F6-7: GCC emits STB_GNU_UNIQUE symbols (std::piecewise_construct from std::map), and glibc never unloads
        # a library that has one, so libraryReleasedWhenUnreferenced would fail on GCC builds only. The substitute is
        # a test tool; without unique symbols it unloads as the real FluidSynth does (Clang emits none).
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${_fake} PRIVATE -fno-gnu-unique)
        endif()
        set_target_properties(${_fake} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fake_fluidsynth/$<CONFIG>/${_fake}")
    endforeach()
    set(_mg_fake_defs MG_FAKE_FLUIDSYNTH="$<TARGET_FILE:fake_fluidsynth>"
        MG_FAKE_FLUIDSYNTH_INCOMPLETE="$<TARGET_FILE:fake_fluidsynth_incomplete>" MG_FAKE_FLUIDSYNTH_OLD="$<TARGET_FILE:fake_fluidsynth_old>"
        MG_FAKE_FLUIDSYNTH_NO_PRESSURE="$<TARGET_FILE:fake_fluidsynth_no_pressure>")
    foreach(_t test_fluidsynth_loader test_instrument_preview test_soundfont_check_at_use)
        if(TARGET ${_t})
            target_compile_definitions(${_t} PRIVATE ${_mg_fake_defs})
            add_dependencies(${_t} fake_fluidsynth fake_fluidsynth_incomplete fake_fluidsynth_old fake_fluidsynth_no_pressure)
        endif()
    endforeach()
    # test_fluidsynth_loader times library loads (no blocking system dialog) and failed under parallel load, passing on
    # the rerun (chore 2026-12-05): run it alone; its load bound is 30 s (a blocking dialog never returns).
    if(TEST test_fluidsynth_loader)
        set_tests_properties(test_fluidsynth_loader PROPERTIES RUN_SERIAL TRUE TIMEOUT 600)
        # MG-1347: the record's test name for the slot where a same-size, same-timestamp swap revokes the approval.
        add_test(NAME backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch
                 COMMAND mg_qt_tests test_fluidsynth_loader revokeApprovalOnContentChange)
        set_tests_properties(backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch PROPERTIES RUN_SERIAL TRUE TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        # MG-1429: a SoundFont under a non-ASCII folder loads and plays; the load diagnostic names an encoding cause.
        add_test(NAME qt.fluidsynth.non_ascii_soundfont_path COMMAND mg_qt_tests test_fluidsynth_loader nonAsciiSoundFontPath)
        set_tests_properties(qt.fluidsynth.non_ascii_soundfont_path PROPERTIES RUN_SERIAL TRUE TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        # MG-4125: channel and key pressure are heard through the Studio's loader (substitute library, planted skip PF-1).
        add_test(NAME qt.fluidsynth.pressure_is_heard COMMAND mg_qt_tests test_fluidsynth_loader pressureIsHeard)
        set_tests_properties(qt.fluidsynth.pressure_is_heard PROPERTIES RUN_SERIAL TRUE TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()

    # MG-4052: a SoundFont replaced, deleted or put back after its approval is checked at every use, the person's way in
    # the studio (offscreen, the substitute library, synthetic SoundFonts).
    if(TARGET test_soundfont_check_at_use)
        if(TEST test_soundfont_check_at_use)
            set_tests_properties(test_soundfont_check_at_use PROPERTIES TIMEOUT 900)
        endif()
        foreach(_sf "ac01;replacedFileNotPlayed" "ac02;exportNamesOnlyRenderedSoundFont" "ac03_planted;keptResultPlanted"
                    "ac04_missing;deletedFileMissingAndSettledCost")
            list(GET _sf 0 _sf_name)
            list(GET _sf 1 _sf_slot)
            add_test(NAME backlog.mg_4052.${_sf_name} COMMAND mg_studio_tests test_soundfont_check_at_use ${_sf_slot})
            set_tests_properties(backlog.mg_4052.${_sf_name} PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 600
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        endforeach()
    endif()

    # Evidence tool (developer tool, not shipped): selftest with the substitute library in the default suite.
    mg_test_program(mg_qt_tests fluidsynth_tool tools/fluidsynth_tool.cpp)
    target_link_libraries(fluidsynth_tool PRIVATE mg_qtsupport)
    mg_apply_flags(fluidsynth_tool)
    add_dependencies(fluidsynth_tool fake_fluidsynth)
    set(_mg_qt_env "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME fluidsynth.tool_selftest COMMAND mg_qt_tests fluidsynth_tool selftest --library $<TARGET_FILE:fake_fluidsynth>)
    set_tests_properties(fluidsynth.tool_selftest PROPERTIES PASS_REGULAR_EXPRESSION "fluidsynth_tool: selftest OK" ENVIRONMENT "${_mg_qt_env}")

    # Opt-in real validation (label real-fluidsynth): registered only when a user-installed FluidSynth library and an
    # approved SoundFont are configured. The default configuration never runs it and never needs FluidSynth.
    set(MIDIGENESIS_FLUIDSYNTH_LIBRARY "" CACHE FILEPATH "MG-294 opt-in: absolute path of a user-installed libfluidsynth DLL")
    set(MIDIGENESIS_SOUNDFONT "" CACHE FILEPATH "MG-294 opt-in: absolute path of an approved SoundFont")
    set(MIDIGENESIS_SOUNDFONT_MANIFEST "" CACHE FILEPATH "MG-294 opt-in: approval manifest that lists the SoundFont")
    if(MIDIGENESIS_FLUIDSYNTH_LIBRARY AND MIDIGENESIS_SOUNDFONT AND MIDIGENESIS_SOUNDFONT_MANIFEST)
        add_test(NAME real_fluidsynth.render COMMAND mg_qt_tests fluidsynth_tool render --library "${MIDIGENESIS_FLUIDSYNTH_LIBRARY}"
                 --soundfont "${MIDIGENESIS_SOUNDFONT}" --manifest "${MIDIGENESIS_SOUNDFONT_MANIFEST}"
                 --out "${CMAKE_BINARY_DIR}/real-fluidsynth/$<CONFIG>" --pieces 2)
        set_tests_properties(real_fluidsynth.render PROPERTIES LABELS real-fluidsynth TIMEOUT 900
            PASS_REGULAR_EXPRESSION "fluidsynth_tool: OK pieces=2 nonsilent=2" ENVIRONMENT "${_mg_qt_env}")
    endif()
endif()
