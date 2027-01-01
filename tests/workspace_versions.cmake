# Studio 2.0 persistent versions and alternatives (MG-377..MG-381). Included from tests/CMakeLists.txt. Qt-free checks link
# only mg_core and run in every preset including core-only; the SQLite variant is the Qt test test_workspace_versions.

# MG-377: revision graph - immutable nodes, parent links and branch heads; acyclicity, sequence and branch-chain
# findings on damaged record sets, content-hash validation, storage refusal of history rewriting, atomic head updates,
# ancestor and nearest-common-ancestor queries against a hand-computed oracle.
mg_test_program(mg_core_tests workspace_revision_graph_core_check core_standalone/workspace_revision_graph_check.cpp)
target_link_libraries(workspace_revision_graph_core_check PRIVATE mg_core)
mg_apply_flags(workspace_revision_graph_core_check)
add_test(NAME core.workspace_revision_graph_standalone COMMAND mg_core_tests workspace_revision_graph_core_check)
set_tests_properties(core.workspace_revision_graph_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_revision_graph_check: OK")

# MG-2473 (extends MG-377): merge base between real rivals (ac01), an auditioned take comp as an ordinary rebuildable
# version (ac02), and a session's plan and restart agreeing with the history (ac03). Qt-free, in-memory, no provider.
mg_test_program(mg_core_tests revision_graph_residuals_check core_standalone/revision_graph_residuals_check.cpp)
target_link_libraries(revision_graph_residuals_check PRIVATE mg_core)
mg_apply_flags(revision_graph_residuals_check)
add_test(NAME backlog.mg2473.ac01 COMMAND mg_core_tests revision_graph_residuals_check ac01)
set_tests_properties(backlog.mg2473.ac01 PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "revision_graph_residuals_check: OK")
add_test(NAME backlog.mg2473.ac02 COMMAND mg_core_tests revision_graph_residuals_check ac02)
set_tests_properties(backlog.mg2473.ac02 PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "revision_graph_residuals_check: OK")
add_test(NAME backlog.mg2473.ac03 COMMAND mg_core_tests revision_graph_residuals_check ac03)
set_tests_properties(backlog.mg2473.ac03 PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "revision_graph_residuals_check: OK")

# MG-378: revision metadata - author type, role, operation, base/result hashes, merge parents, restored target, scope,
# rationale and optional provider labels for every version; oracle table over all operation kinds, provider label
# validation, no transcript/key/e-mail text stored, conflicting records and derived metadata for earlier versions.
mg_test_program(mg_core_tests workspace_revision_metadata_core_check core_standalone/workspace_revision_metadata_check.cpp)
target_link_libraries(workspace_revision_metadata_core_check PRIVATE mg_core)
mg_apply_flags(workspace_revision_metadata_core_check)
add_test(NAME core.workspace_revision_metadata_standalone COMMAND mg_core_tests workspace_revision_metadata_core_check)
set_tests_properties(core.workspace_revision_metadata_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_revision_metadata_check: OK")

# MG-379: persistent undo - durable undo/redo stacks recorded with every version; scripted sequence against an
# independent reference simulation, restart by reopening the store, exact content of every undo/redo result, refusals.
mg_test_program(mg_core_tests workspace_persistent_undo_core_check core_standalone/workspace_persistent_undo_check.cpp)
target_link_libraries(workspace_persistent_undo_core_check PRIVATE mg_core)
mg_apply_flags(workspace_persistent_undo_core_check)
add_test(NAME core.workspace_persistent_undo_standalone COMMAND mg_core_tests workspace_persistent_undo_core_check)
set_tests_properties(core.workspace_persistent_undo_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_persistent_undo_check: OK")

# MG-2474: after a restart Undo goes back one gesture at a time, also through gestures stored together, and gives the song
# that is played and exported at the target version, across the person, an assistant and a second window.
mg_test_program(mg_core_tests undo_boundaries_check core_standalone/undo_boundaries_check.cpp)
target_link_libraries(undo_boundaries_check PRIVATE mg_core)
mg_apply_flags(undo_boundaries_check)
add_test(NAME backlog.r8_201.ac01 COMMAND mg_core_tests undo_boundaries_check ac01)
add_test(NAME backlog.r8_201.ac02 COMMAND mg_core_tests undo_boundaries_check ac02)
set_tests_properties(backlog.r8_201.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "undo_boundaries_check: OK \\(ac01\\)" TIMEOUT 300)
set_tests_properties(backlog.r8_201.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "undo_boundaries_check: OK \\(ac02\\)" TIMEOUT 300)

# MG-380: named versions - bookmarks on any retained version that persist and resolve to the recorded content; no
# silent move of an active name; remove-then-name kept in history; name rules; person only; damage reported.
mg_test_program(mg_core_tests workspace_named_versions_core_check core_standalone/workspace_named_versions_check.cpp)
target_link_libraries(workspace_named_versions_core_check PRIVATE mg_core)
mg_apply_flags(workspace_named_versions_core_check)
add_test(NAME core.workspace_named_versions_standalone COMMAND mg_core_tests workspace_named_versions_core_check)
set_tests_properties(core.workspace_named_versions_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_named_versions_check: OK")

# MG-381: branch creation - alternatives from a version id, a named version or a branch head; every existing head,
# history, undo state, name and stored content item unchanged; shared content; damaged or forged sources refused.
mg_test_program(mg_core_tests workspace_branch_creation_core_check core_standalone/workspace_branch_creation_check.cpp)
target_link_libraries(workspace_branch_creation_core_check PRIVATE mg_core)
mg_apply_flags(workspace_branch_creation_core_check)
add_test(NAME core.workspace_branch_creation_standalone COMMAND mg_core_tests workspace_branch_creation_core_check)
set_tests_properties(core.workspace_branch_creation_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_branch_creation_check: OK")
