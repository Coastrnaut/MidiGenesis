# MG-333/MG-334: legacy import and the workspace library index. Qt-free checks linking only mg_core; run in every
# preset including core-only. Included from tests/CMakeLists.txt.
add_executable(workspace_legacy_import_core_check core_standalone/workspace_legacy_import_check.cpp)
target_link_libraries(workspace_legacy_import_core_check PRIVATE mg_core)
mg_apply_flags(workspace_legacy_import_core_check)
add_test(NAME core.workspace_legacy_import_standalone COMMAND workspace_legacy_import_core_check)
set_tests_properties(core.workspace_legacy_import_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_legacy_import_check: OK")

# MG-334: workspace library index (rebuild by identity, recents, moved/copied/replaced resolution, interrupted sessions).
add_executable(workspace_library_core_check core_standalone/workspace_library_check.cpp)
target_link_libraries(workspace_library_core_check PRIVATE mg_core)
mg_apply_flags(workspace_library_core_check)
add_test(NAME core.workspace_library_standalone COMMAND workspace_library_core_check)
set_tests_properties(core.workspace_library_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_library_check: OK")
