# Round 3 transactional saving (MG-342..MG-346). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and
# run in every preset including core-only; studio tests that need Qt live in tests/gui (globbed there).

# MG-342: manual edit autosave - debounce, bursts, maximum delay, transient previews (zero writes), truthful save badge,
# sticky storage failure with explicit retry, refusals that discard the pending copy, flush before undo.
add_executable(workspace_autosave_core_check core_standalone/workspace_autosave_check.cpp)
target_link_libraries(workspace_autosave_core_check PRIVATE mg_core)
mg_apply_flags(workspace_autosave_core_check)
add_test(NAME core.workspace_autosave_standalone COMMAND workspace_autosave_core_check)
set_tests_properties(core.workspace_autosave_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_autosave_check: OK")

# MG-343: periodic checkpoint - clean never writes, dirty drafts written once per interval (simulated clock), stage /
# close / manual at once, sticky failures that keep data dirty and pause paid work, reserved AI-outcome keys refused,
# no versions from checkpoints while the MG-342 autosave stays event-driven.
add_executable(workspace_checkpoint_core_check core_standalone/workspace_checkpoint_check.cpp)
target_link_libraries(workspace_checkpoint_core_check PRIVATE mg_core)
mg_apply_flags(workspace_checkpoint_core_check)
add_test(NAME core.workspace_checkpoint_standalone COMMAND workspace_checkpoint_core_check)
set_tests_properties(core.workspace_checkpoint_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_checkpoint_check: OK")
