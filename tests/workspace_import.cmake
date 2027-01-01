# MG-333/MG-334/MG-335: legacy import, the workspace library index and workspace health. Qt-free checks linking
# only mg_core; run in every preset including core-only. Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests workspace_legacy_import_core_check core_standalone/workspace_legacy_import_check.cpp)
target_link_libraries(workspace_legacy_import_core_check PRIVATE mg_core)
mg_apply_flags(workspace_legacy_import_core_check)
add_test(NAME core.workspace_legacy_import_standalone COMMAND mg_core_tests workspace_legacy_import_core_check)
set_tests_properties(core.workspace_legacy_import_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_legacy_import_check: OK")

# MG-1392: a MIDI file edited in another program becomes a new version of its song (file name, SHA-256, author "import").
mg_test_program(mg_core_tests workspace_midi_reimport_check core_standalone/workspace_midi_reimport_check.cpp)
target_link_libraries(workspace_midi_reimport_check PRIVATE mg_core)
mg_apply_flags(workspace_midi_reimport_check)
add_test(NAME ws.import.daw_reimport_provenance COMMAND mg_core_tests workspace_midi_reimport_check)
set_tests_properties(ws.import.daw_reimport_provenance PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "workspace_midi_reimport_check: OK")

# Opening MIDI files of other programs (song_open.h): MG-2234 the bass role from the register, MG-1657 the title,
# MG-1601 the limits with both numbers, MG-1604 damaged files, MG-1602 estimated sections
# and chords, MG-3525 a small file past each limit.
mg_test_program(mg_core_tests song_open_check core_standalone/song_open_check.cpp)
target_link_libraries(song_open_check PRIVATE mg_core)
mg_apply_flags(song_open_check)
add_test(NAME backlog.cap_0593.ac01_infer_bass_role_from_register COMMAND mg_core_tests song_open_check bass_role)
add_test(NAME backlog.cap_0236.ac05_import_title_from_track_or_stem COMMAND mg_core_tests song_open_check title)
add_test(NAME backlog.cap_0220.ac02_large_file_limit_named COMMAND mg_core_tests song_open_check limits)
add_test(NAME backlog.cap_0220.ac05_lenient_import_counts_losses COMMAND mg_core_tests song_open_check lenient)
add_test(NAME backlog.cap_0220.ac03_import_sections_and_chord_map COMMAND mg_core_tests song_open_check estimate)
add_test(NAME backlog.mg_3525.ac01_reader_refuses_each_limit COMMAND mg_core_tests song_open_check refusals)
add_test(NAME backlog.mg_1604.release_velocity_is_named COMMAND mg_core_tests song_open_check release)
add_test(NAME backlog.mg_4264.left_out_tracks_are_named COMMAND mg_core_tests song_open_check left_out)
add_test(NAME backlog.cap_0221.ac01_separate_format_0_midi_import_track COMMAND mg_core_tests song_open_check format0_split)  # MG-1606
add_test(NAME backlog.cap_0222.ac06_limit_messages_give_values COMMAND mg_core_tests song_open_check limit_values)  # MG-1607
set_tests_properties(backlog.cap_0593.ac01_infer_bass_role_from_register backlog.cap_0236.ac05_import_title_from_track_or_stem
                     backlog.cap_0220.ac02_large_file_limit_named backlog.cap_0220.ac05_lenient_import_counts_losses
                     backlog.cap_0220.ac03_import_sections_and_chord_map backlog.mg_3525.ac01_reader_refuses_each_limit
                     backlog.mg_1604.release_velocity_is_named backlog.mg_4264.left_out_tracks_are_named
                     backlog.cap_0221.ac01_separate_format_0_midi_import_track
                     backlog.cap_0222.ac06_limit_messages_give_values
                     PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "song_open_check: [a-z0-9_]+ OK")

# MG-4724: program reading v2 (the program in force at each part's first note, from the whole file); program_v1 and
# names_v2 output pinned from the build before the change.
mg_test_program(mg_core_tests program_v2_check core_standalone/program_v2_check.cpp)
target_link_libraries(program_v2_check PRIVATE mg_core)
mg_apply_flags(program_v2_check)
add_test(NAME midi.program_v2.v1_pinned COMMAND mg_core_tests program_v2_check v1_pinned)
add_test(NAME midi.program_v2.causes COMMAND mg_core_tests program_v2_check causes)
add_test(NAME midi.program_v2.edges COMMAND mg_core_tests program_v2_check edges)
add_test(NAME midi.program_v2.warning COMMAND mg_core_tests program_v2_check warning)
set_tests_properties(midi.program_v2.v1_pinned midi.program_v2.causes midi.program_v2.edges midi.program_v2.warning
                     PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "program_v2_check: [a-z0-9_]+ OK")
# MG-4724: --role-reading on `midigenesis analyze` and `midigenesis_ws import`.
if(TARGET midigenesis AND TARGET midigenesis_ws)
add_test(NAME cli.role_reading_flag COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
    "-DWRITER=$<TARGET_FILE:mg_core_tests>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/role_reading_flag" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/role_reading_flag.cmake")
set_tests_properties(cli.role_reading_flag PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "role_reading_flag: OK")
endif()

# MG-3550: a MIDI file near the event limit becomes a song without hanging; changes set at once equal changes one by one.
mg_test_program(mg_core_tests import_scale_check core_standalone/import_scale_check.cpp)
target_link_libraries(import_scale_check PRIVATE mg_core)
mg_apply_flags(import_scale_check)
add_test(NAME backlog.mg_3550.ac01_near_event_limit COMMAND mg_core_tests import_scale_check limit)
add_test(NAME backlog.mg_3550.ac02_same_as_one_by_one COMMAND mg_core_tests import_scale_check same)
set_tests_properties(backlog.mg_3550.ac01_near_event_limit backlog.mg_3550.ac02_same_as_one_by_one
                     PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "import_scale_check: [a-z]+ OK")

# MG-334: workspace library index (rebuild by identity, recents, moved/copied/replaced resolution, interrupted sessions).
mg_test_program(mg_core_tests workspace_library_core_check core_standalone/workspace_library_check.cpp)
target_link_libraries(workspace_library_core_check PRIVATE mg_core)
mg_apply_flags(workspace_library_core_check)
add_test(NAME core.workspace_library_standalone COMMAND mg_core_tests workspace_library_core_check)
set_tests_properties(core.workspace_library_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_library_check: OK")

# MG-335: workspace health report and the write guard (corrupt, unknown integrity, low space, sticky save failure).
mg_test_program(mg_core_tests workspace_health_core_check core_standalone/workspace_health_check.cpp)
target_link_libraries(workspace_health_core_check PRIVATE mg_core)
mg_apply_flags(workspace_health_core_check)
add_test(NAME core.workspace_health_standalone COMMAND mg_core_tests workspace_health_core_check)
set_tests_properties(core.workspace_health_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_health_check: OK")
# MG-2234: the other commands name the track that became the bass, in the error output. Written and compiled, not run.
add_test(NAME cli.open_notes COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWRITER=$<TARGET_FILE:mg_core_tests>"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/open_notes" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/open_notes.cmake")
set_tests_properties(cli.open_notes PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "open_notes: OK")

# MG-1484: re-analysis keeps the old and the new analyser results side by side and regenerates nothing.
mg_test_program(mg_core_tests analysis_shelf_check core_standalone/analysis_shelf_check.cpp)
target_link_libraries(analysis_shelf_check PRIVATE mg_core)
mg_apply_flags(analysis_shelf_check)
add_test(NAME ws.analysis.reanalyse_keeps_both COMMAND mg_core_tests analysis_shelf_check)
set_tests_properties(ws.analysis.reanalyse_keeps_both PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "analysis_shelf_check: OK")

# MG-2214: the library keeps and shows the facts of each location of an identity found in several places; older library
# files load and re-save byte-identically.
mg_test_program(mg_core_tests workspace_library_locations_check core_standalone/workspace_library_locations_check.cpp)
target_link_libraries(workspace_library_locations_check PRIVATE mg_core)
mg_apply_flags(workspace_library_locations_check)
add_test(NAME backlog.cap_0573.ac01_library_facts_per_location COMMAND mg_core_tests workspace_library_locations_check)
set_tests_properties(backlog.cap_0573.ac01_library_facts_per_location PROPERTIES PASS_REGULAR_EXPRESSION "workspace_library_locations_check: OK")

# MG-2808: the studio's storage status sentence (free space against the write guard's margin, last saved version).
mg_test_program(mg_core_tests workspace_storage_status_check core_standalone/workspace_storage_status_check.cpp)
target_link_libraries(workspace_storage_status_check PRIVATE mg_core)
mg_apply_flags(workspace_storage_status_check)
add_test(NAME core.workspace_storage_status COMMAND mg_core_tests workspace_storage_status_check)
set_tests_properties(core.workspace_storage_status PROPERTIES PASS_REGULAR_EXPRESSION "workspace_storage_status_check: OK")
