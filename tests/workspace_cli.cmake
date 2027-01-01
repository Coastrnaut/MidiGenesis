# MG-332: workspace command line (midigenesis_ws, mg_ws_cli) and the workspace-enabled MCP host (midigenesis_ws_mcp).
# Included from tests/CMakeLists.txt inside the Qt block, after workspace_lock_holder.
mg_add_qtest(mg_qt_tests test_ws_cli workspace_qt/test_ws_cli.cpp)
target_link_libraries(test_ws_cli PRIVATE mg_ws_cli)
# MG-4054: beside a project, a journal with no complete snapshot gives one warning and only the project is imported.
add_test(NAME backlog.mg_4054.ac01_import_continues_without_journal COMMAND mg_qt_tests test_ws_cli importTornJournalBesideProject)
set_tests_properties(backlog.mg_4054.ac01_import_continues_without_journal PROPERTIES TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-1830 (CAP-0326 AC-1): midigenesis_ws import refuses a header-only MGL plan before the target is touched.
mg_add_qtest(mg_qt_tests test_ws_cli_header_only workspace_qt/test_ws_cli_header_only.cpp)
target_link_libraries(test_ws_cli_header_only PRIVATE mg_ws_cli)
target_compile_definitions(test_ws_cli_header_only PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME backlog.cap_0326.ac01_refuse_header_only_plan COMMAND mg_qt_tests test_ws_cli_header_only refuseHeaderOnlyPlan)
set_tests_properties(backlog.cap_0326.ac01_refuse_header_only_plan PROPERTIES TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-1635: a damaged library file is kept when the library is rebuilt. Written and compiled, not run.
mg_add_qtest(mg_qt_tests test_ws_cli_library workspace_qt/test_ws_cli_library.cpp)
target_link_libraries(test_ws_cli_library PRIVATE mg_ws_cli)
add_test(NAME backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy COMMAND mg_qt_tests test_ws_cli_library damagedLibraryIsReportedAndKept)
# MG-3116: one song in two places (original and restored backup), one edited: the library list shows each place's counts.
add_test(NAME backlog.mg3116.ac01 COMMAND mg_qt_tests test_ws_cli_library editedOriginalShowsEachPlacesCounts)
add_test(NAME backlog.mg3116.ac02 COMMAND mg_qt_tests test_ws_cli_library editedRestoredShowsEachPlacesCounts)
# MG-1644: back up, archive and restore a song from the command line. Written and compiled, not run.
mg_add_qtest(mg_qt_tests test_ws_cli_backup workspace_qt/test_ws_cli_backup.cpp)
target_link_libraries(test_ws_cli_backup PRIVATE mg_ws_cli)
add_test(NAME backlog.cap_0232.ac01_ws_cli_backup_restore_as_new COMMAND mg_qt_tests test_ws_cli_backup backupRestoredAsNewSong)
set_tests_properties(backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy backlog.cap_0232.ac01_ws_cli_backup_restore_as_new backlog.mg3116.ac01 backlog.mg3116.ac02
    PROPERTIES TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-4113: the studio command line's write check does not grow with the song's history; a damaged older version is
# still named by health; a damaged newest version refuses the write (song folders made in the test's temporary directory).
mg_add_qtest(mg_qt_tests test_mg4113_save_check workspace_qt/test_mg4113_save_check.cpp)
target_link_libraries(test_mg4113_save_check PRIVATE mg_ws_cli mg_workspace_qt Qt6::Sql)
add_test(NAME backlog.mg4113.ac01_check_does_not_grow COMMAND mg_qt_tests test_mg4113_save_check checkDoesNotGrow)
add_test(NAME backlog.mg4113.ac02_damaged_older_still_named COMMAND mg_qt_tests test_mg4113_save_check damagedOlderStillNamed)
add_test(NAME backlog.mg4113.ac03_damaged_newest_refused COMMAND mg_qt_tests test_mg4113_save_check damagedNewestRefused)
set_tests_properties(backlog.mg4113.ac01_check_does_not_grow backlog.mg4113.ac02_damaged_older_still_named
    backlog.mg4113.ac03_damaged_newest_refused PROPERTIES TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-3070 (additions to MG-572): the guide's restore procedure run end to end (health, keep the damaged folder, rescue
# export, restore as a new workspace, validate and history, library resolve and forget) on real folders.
mg_test_program(mg_qt_tests mg3070_rescue_procedure workspace_qt/mg3070_rescue_procedure.cpp)
target_link_libraries(mg3070_rescue_procedure PRIVATE mg_ws_cli mg_core mg_workspace_qt Qt6::Core)
mg_apply_flags(mg3070_rescue_procedure)
add_test(NAME workspace.rescue_procedure COMMAND mg_qt_tests mg3070_rescue_procedure "${PROJECT_SOURCE_DIR}/docs/architecture/README.md")
# MG-3070 SC-004: each planted fault makes the same run fail.
add_test(NAME workspace.rescue_procedure_planted COMMAND mg_qt_tests mg3070_rescue_procedure "${PROJECT_SOURCE_DIR}/docs/architecture/README.md" --plants)
set_tests_properties(workspace.rescue_procedure_planted PROPERTIES PASS_REGULAR_EXPRESSION "mg3070_rescue_procedure: planted OK" TIMEOUT 600 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-1629 (CAP-0227 AC-4): the size of the archive before it is made, on real songs (the window: gui test mg1629_archive_size).
mg_test_program(mg_qt_tests archive_estimate_check workspace_qt/archive_estimate_check.cpp)
target_link_libraries(archive_estimate_check PRIVATE mg_ws_cli mg_core mg_workspace_qt Qt6::Core Qt6::Sql)
mg_apply_flags(archive_estimate_check)
add_test(NAME backlog.cap_0227.ac04_archive_size_estimate COMMAND mg_qt_tests archive_estimate_check)
set_tests_properties(backlog.cap_0227.ac04_archive_size_estimate PROPERTIES PASS_REGULAR_EXPRESSION "archive_estimate_check: OK" TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-323 FR-005: the song store never puts a value into SQL text.
add_test(NAME workspace.sql_values_bound COMMAND ${CMAKE_COMMAND} "-DSOURCES=${PROJECT_SOURCE_DIR}/src/workspace_qt"
         -P "${PROJECT_SOURCE_DIR}/tests/workspace_qt/sql_values_bound.cmake")
set_tests_properties(workspace.rescue_procedure PROPERTIES PASS_REGULAR_EXPRESSION "mg3070_rescue_procedure: OK" TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

if(Python3_EXECUTABLE)
    # Real executables: a second session (workspace_lock_holder) holds the project; reads succeed, writes exit 7; the
    # legacy Qt-free CLI reads the export; the MCP host lists song tools and refuses proposals without the grant.
    # MG-967 (the platform plan HA): converted from ws_cli_check.py to C++ (drives the executables only; no Qt in the program).
    mg_r7_converted_test(
        NAME workspace.ws_cli_process
        PROGRAM ws_cli_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ws_cli_check.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS mg_ws_cli mg_workspace_qt
        ALLOW_INCLUDES
        ALLOW_LINKS
        OLD_HARNESS tests/scripts/ws_cli_check.py)
    add_test(NAME workspace.ws_cli_process
        COMMAND mg_core_tests ws_cli_check
                $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:mg_qt_tests> --program workspace_lock_holder $<TARGET_FILE:midigenesis>
                "${CMAKE_CURRENT_BINARY_DIR}/ws_cli_process" $<TARGET_FILE:midigenesis_ws_mcp>)
    # Not serial (2026-12-20): everything it writes is under its own ws_cli_process folder, and the lock it tests is on a
    # workspace inside that folder; its waits are generous (60 s), not timing limits.
    set_tests_properties(workspace.ws_cli_process PROPERTIES PASS_REGULAR_EXPRESSION "ws_cli_check: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-629: album layer through the real midigenesis_ws and SQLite store (set, add-track, sequence, check, export).
mg_r7_converted_test(
    NAME workspace.album_cli
    PROGRAM album_cli_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/album_cli_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_ws_cli mg_workspace_qt
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${MG_FIXTURE_DIR}/album"
    OLD_HARNESS tests/scripts/album_cli_check.py)
add_test(NAME workspace.album_cli
    COMMAND mg_core_tests album_cli_check
            $<TARGET_FILE:midigenesis_ws> "${MG_FIXTURE_DIR}/album" "${CMAKE_CURRENT_BINARY_DIR}/album_cli_process")
# Not serial (2026-12-20): it writes only under its own album_cli_process folder and has no timing limit.
set_tests_properties(workspace.album_cli PROPERTIES PASS_REGULAR_EXPRESSION "album_cli_check: OK"
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

# Research bug audit RP-178 F6-01/F6-02 (+F2-03): every midigenesis_ws command (library and album verbs included)
# has an option table; a value option without a value and an unknown or misspelled option exit 2 naming the option,
# nothing is created or exported and the workspace stays byte-identical. Program cli_option_check is declared in
# tests/cli/CMakeLists.txt (MG-969).
foreach(_case needs-value unknown)
    string(REPLACE "-" "_" _case_id "${_case}")
    add_test(NAME workspace.cli_option_${_case_id}
        COMMAND mg_core_tests cli_option_check ws ${_case}
                $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/ws_cli_option_${_case_id}")
    set_tests_properties(workspace.cli_option_${_case_id} PROPERTIES PASS_REGULAR_EXPRESSION "cli_option_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endforeach()

# MG-1718: provider audit hash chain checked by `midigenesis_ws validate` (edited, deleted, swapped, relinked and older rows).
mg_add_qtest(mg_qt_tests test_ws_cli_audit_chain workspace_qt/test_ws_cli_audit_chain.cpp)
target_link_libraries(test_ws_cli_audit_chain PRIVATE mg_ws_cli Qt6::Sql)
add_test(NAME backlog.cap_0262.ac01_audit_chain_detects_edit COMMAND mg_qt_tests test_ws_cli_audit_chain untouchedChainIsIntact editedRowIsBroken)
set_tests_properties(backlog.cap_0262.ac01_audit_chain_detects_edit PROPERTIES TIMEOUT 300 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

# MG-3028, MG-3020: a compose that is stopped part-way says what is there and what isn't. Offline.
mg_add_qtest(mg_qt_tests test_ws_cli_compose_stops workspace_qt/test_ws_cli_compose_stops.cpp)
target_link_libraries(test_ws_cli_compose_stops PRIVATE mg_ws_cli Qt6::Sql)
add_test(NAME backlog.mg_1457.compose_names_kept_drafts COMMAND mg_qt_tests test_ws_cli_compose_stops failedStageNamesItsDrafts)
add_test(NAME backlog.mg_3034.time_limit_shows_timeline COMMAND mg_qt_tests test_ws_cli_compose_stops timeLimitShowsTheTimeline)
add_test(NAME backlog.mg_3028.ac01_command_cancel COMMAND mg_qt_tests test_ws_cli_compose_stops cancelNamesWhatIsLeft cancelBeforeTheReview cancelDuringTheReview wholeSongShowsNoStop)
set(_mg3028_tests backlog.mg_1457.compose_names_kept_drafts backlog.mg_3034.time_limit_shows_timeline backlog.mg_3028.ac01_command_cancel)
# The same through the released programs: the key is sent to a hidden console of the program's own.
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)
    mg_test_program(mg_qt_tests compose_stop_path cli/compose/test_compose_stop_path.cpp)
    target_link_libraries(compose_stop_path PRIVATE Qt6::Core)
    target_compile_definitions(compose_stop_path PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>" MG_SONG="${PROJECT_SOURCE_DIR}/tests/fixtures/album/01_ignition.mgl")
    mg_apply_flags(compose_stop_path)
    add_dependencies(compose_stop_path midigenesis_ws midigenesis_ws_mcp)
    foreach(_mode key kill limit tool)
        add_test(NAME cli.compose_stop_${_mode} COMMAND mg_qt_tests compose_stop_path ${_mode})
        set_tests_properties(cli.compose_stop_${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "compose_stop_path: OK ${_mode}")
        list(APPEND _mg3028_tests cli.compose_stop_${_mode})
    endforeach()
endif()
set_tests_properties(${_mg3028_tests} PROPERTIES TIMEOUT 600 ENVIRONMENT
    "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
