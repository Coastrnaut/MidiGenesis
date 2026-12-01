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

# MG-344: journal maintenance - policy table and bounds, maintainer on its own thread with a scripted store (requests
# return at once, one queued request, busy/partial folds deferred, save status untouched), and on real SQLite files
# (passive and reset folds keep every version, a held reader defers without blocking an edit, read-only not maintained).
add_executable(workspace_journal_maintenance_core_check core_standalone/workspace_journal_maintenance_check.cpp)
target_link_libraries(workspace_journal_maintenance_core_check PRIVATE mg_core)
mg_apply_flags(workspace_journal_maintenance_core_check)
add_test(NAME core.workspace_journal_maintenance_standalone COMMAND workspace_journal_maintenance_core_check)
set_tests_properties(core.workspace_journal_maintenance_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_journal_maintenance_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(test_workspace_journal workspace_qt/test_workspace_journal.cpp)
    target_link_libraries(test_workspace_journal PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_journal PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-345: graceful shutdown - step order, pending edit and drafts kept with a close checkpoint, close during generation
# (restart rule: interrupted / uncertain, queued and received results untouched, nothing sent), injected failures never
# record a normal close nor delete anything, refused edits reported, read-only writes nothing.
add_executable(workspace_shutdown_core_check core_standalone/workspace_shutdown_check.cpp)
target_link_libraries(workspace_shutdown_core_check PRIVATE mg_core)
mg_apply_flags(workspace_shutdown_core_check)
add_test(NAME core.workspace_shutdown_standalone COMMAND workspace_shutdown_core_check)
set_tests_properties(core.workspace_shutdown_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_shutdown_check: OK")
if(TARGET test_studio_shutdown)
    set_tests_properties(test_studio_shutdown PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-346: startup recovery - clean / interrupted / dirty from durable markers, read-only scan, next task, recover marks
# uncertain and interrupted while keeping score, drafts and proposals, pending decisions listed, nothing sent.
add_executable(workspace_recovery_core_check core_standalone/workspace_recovery_check.cpp)
target_link_libraries(workspace_recovery_core_check PRIVATE mg_core)
mg_apply_flags(workspace_recovery_core_check)
add_test(NAME core.workspace_recovery_standalone COMMAND workspace_recovery_core_check)
set_tests_properties(core.workspace_recovery_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_recovery_check: OK")
if(TARGET test_studio_recovery)
    set_tests_properties(test_studio_recovery PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-352: migration safety - schema classification, mg.migration-backup/1 manifest and folder verification (Qt-free);
# on real SQLite files a verified pre-migration safety copy in the old layout, failures injected at every migration
# statement and a child killed inside the migration leave the original readable, newer schemas refused unchanged.
add_executable(workspace_migration_safety_core_check core_standalone/workspace_migration_safety_check.cpp)
target_link_libraries(workspace_migration_safety_core_check PRIVATE mg_core)
mg_apply_flags(workspace_migration_safety_core_check)
add_test(NAME core.workspace_migration_safety_standalone COMMAND workspace_migration_safety_core_check)
set_tests_properties(core.workspace_migration_safety_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_migration_safety_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    add_executable(workspace_migration_child tools/workspace_migration_child.cpp)
    target_link_libraries(workspace_migration_child PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_migration_child)
    mg_add_qtest(test_workspace_migration workspace_qt/test_workspace_migration.cpp)
    target_link_libraries(test_workspace_migration PRIVATE mg_workspace_qt Qt6::Sql)
    target_compile_definitions(test_workspace_migration PRIVATE MG_MIGRATION_CHILD="$<TARGET_FILE:workspace_migration_child>")
    add_dependencies(test_workspace_migration workspace_migration_child)
    set_tests_properties(test_workspace_migration PROPERTIES RUN_SERIAL TRUE)
endif()
