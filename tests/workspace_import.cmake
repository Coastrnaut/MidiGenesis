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
