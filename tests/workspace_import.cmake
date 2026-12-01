# MG-333: legacy import (v1 .mgproj, MIDI, MGL, MG-122 recovery journal) into a new workspace. Qt-free check linking
# only mg_core; runs in every preset including core-only. Included from tests/CMakeLists.txt.
add_executable(workspace_legacy_import_core_check core_standalone/workspace_legacy_import_check.cpp)
target_link_libraries(workspace_legacy_import_core_check PRIVATE mg_core)
mg_apply_flags(workspace_legacy_import_core_check)
add_test(NAME core.workspace_legacy_import_standalone COMMAND workspace_legacy_import_core_check)
set_tests_properties(core.workspace_legacy_import_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_legacy_import_check: OK")
