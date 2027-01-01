# Studio 2.0 transactional saving (MG-342..MG-346). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and
# run in every preset including core-only; studio tests that need Qt live in tests/gui (globbed there).

# MG-342: manual edit autosave - debounce, bursts, maximum delay, transient previews (zero writes), truthful save badge,
# sticky storage failure with explicit retry, refusals that discard the pending copy, flush before undo.
mg_test_program(mg_core_tests workspace_autosave_core_check core_standalone/workspace_autosave_check.cpp)
target_link_libraries(workspace_autosave_core_check PRIVATE mg_core)
mg_apply_flags(workspace_autosave_core_check)
add_test(NAME core.workspace_autosave_standalone COMMAND mg_core_tests workspace_autosave_core_check)
set_tests_properties(core.workspace_autosave_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_autosave_check: OK")

# MG-4265: edits made while a background save runs survive a refusal and "nothing to save"; a save that arrived is confirmed.
mg_test_program(mg_core_tests mg4265_newer_edits_core_check core_standalone/mg4265_newer_edits_check.cpp)
target_link_libraries(mg4265_newer_edits_core_check PRIVATE mg_core)
mg_apply_flags(mg4265_newer_edits_core_check)
add_test(NAME core.mg4265_newer_edits COMMAND mg_core_tests mg4265_newer_edits_core_check)
set_tests_properties(core.mg4265_newer_edits PROPERTIES PASS_REGULAR_EXPRESSION "mg4265_newer_edits_check: OK")

# MG-343: periodic checkpoint - clean never writes, dirty drafts written once per interval (simulated clock), stage /
# close / manual at once, sticky failures that keep data dirty and pause paid work, reserved AI-outcome keys refused,
# no versions from checkpoints while the MG-342 autosave stays event-driven.
mg_test_program(mg_core_tests workspace_checkpoint_core_check core_standalone/workspace_checkpoint_check.cpp)
target_link_libraries(workspace_checkpoint_core_check PRIVATE mg_core)
mg_apply_flags(workspace_checkpoint_core_check)
add_test(NAME core.workspace_checkpoint_standalone COMMAND mg_core_tests workspace_checkpoint_core_check)
set_tests_properties(core.workspace_checkpoint_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_checkpoint_check: OK")

# MG-344: journal maintenance - policy table and bounds, maintainer on its own thread with a scripted store (requests
# return at once, one queued request, busy/partial folds deferred, save status untouched), and on real SQLite files
# (passive and reset folds keep every version, a held reader defers without blocking an edit, read-only not maintained).
mg_test_program(mg_core_tests workspace_journal_maintenance_core_check core_standalone/workspace_journal_maintenance_check.cpp)
target_link_libraries(workspace_journal_maintenance_core_check PRIVATE mg_core)
mg_apply_flags(workspace_journal_maintenance_core_check)
add_test(NAME core.workspace_journal_maintenance_standalone COMMAND mg_core_tests workspace_journal_maintenance_core_check)
set_tests_properties(core.workspace_journal_maintenance_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_journal_maintenance_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_journal workspace_qt/test_workspace_journal.cpp)
    target_link_libraries(test_workspace_journal PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_journal PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-345: graceful shutdown - step order, pending edit and drafts kept with a close checkpoint, close during generation
# (restart rule: interrupted / uncertain, queued and received results untouched, nothing sent), injected failures never
# record a normal close nor delete anything, refused edits reported, read-only writes nothing.
mg_test_program(mg_core_tests workspace_shutdown_core_check core_standalone/workspace_shutdown_check.cpp)
target_link_libraries(workspace_shutdown_core_check PRIVATE mg_core)
mg_apply_flags(workspace_shutdown_core_check)
add_test(NAME core.workspace_shutdown_standalone COMMAND mg_core_tests workspace_shutdown_core_check)
set_tests_properties(core.workspace_shutdown_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_shutdown_check: OK")

# MG-5402: the writes of a close share one waiting time while another program holds the song (a clock set by the test).
mg_test_program(mg_core_tests mg5402_close_wait_core_check core_standalone/mg5402_close_wait_check.cpp)
target_link_libraries(mg5402_close_wait_core_check PRIVATE mg_core)
mg_apply_flags(mg5402_close_wait_core_check)
add_test(NAME core.mg5402_close_wait COMMAND mg_core_tests mg5402_close_wait_core_check)
set_tests_properties(core.mg5402_close_wait PROPERTIES PASS_REGULAR_EXPRESSION "mg5402_close_wait_check: OK")

# MG-4370: the file that keeps edits the song refused or could not store, and which close is then recorded as normal.
mg_test_program(mg_core_tests mg4370_kept_edits_core_check core_standalone/mg4370_kept_edits_check.cpp)
target_link_libraries(mg4370_kept_edits_core_check PRIVATE mg_core)
mg_apply_flags(mg4370_kept_edits_core_check)
add_test(NAME core.mg4370_kept_edits COMMAND mg_core_tests mg4370_kept_edits_core_check)
set_tests_properties(core.mg4370_kept_edits PROPERTIES PASS_REGULAR_EXPRESSION "mg4370_kept_edits_check: OK")

# Integration (MG-340/341 x MG-357/359): the request journal moves orchestration tasks only through lifecycle
# transitions, so sessions stay loadable through dispatch, receipt, failure, graceful close and crash recovery.
mg_test_program(mg_core_tests workspace_journal_lifecycle_core_check core_standalone/workspace_journal_lifecycle_check.cpp)
target_link_libraries(workspace_journal_lifecycle_core_check PRIVATE mg_core)
mg_apply_flags(workspace_journal_lifecycle_core_check)
add_test(NAME core.workspace_journal_lifecycle_standalone COMMAND mg_core_tests workspace_journal_lifecycle_core_check)
set_tests_properties(core.workspace_journal_lifecycle_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_journal_lifecycle_check: OK")

# MG-346: startup recovery - clean / interrupted / dirty from durable markers, read-only scan, next task, recover marks
# uncertain and interrupted while keeping score, drafts and proposals, pending decisions listed, nothing sent.
mg_test_program(mg_core_tests workspace_recovery_core_check core_standalone/workspace_recovery_check.cpp)
target_link_libraries(workspace_recovery_core_check PRIVATE mg_core)
mg_apply_flags(workspace_recovery_core_check)
add_test(NAME core.workspace_recovery_standalone COMMAND mg_core_tests workspace_recovery_core_check)
set_tests_properties(core.workspace_recovery_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_recovery_check: OK")

# MG-3054: the recovery report - which version the song resumes from, read again from the store and compared, and what is kept
# beside it; an older head, another content and damage after the scan never read as a match.
mg_test_program(mg_core_tests recovery_report_check core_standalone/recovery_report_check.cpp)
target_link_libraries(recovery_report_check PRIVATE mg_core)
mg_apply_flags(recovery_report_check)
foreach(_mg3054 IN ITEMS "recovered_equals_last_committed;recovered" "clean_reopen_report;clean" "planted_mismatch_rejected;planted")
    list(GET _mg3054 0 _name)
    list(GET _mg3054 1 _mode)
    add_test(NAME backlog.mg_3054.ac01_${_name} COMMAND mg_core_tests recovery_report_check ${_mode})
    set_tests_properties(backlog.mg_3054.ac01_${_name} PROPERTIES PASS_REGULAR_EXPRESSION "recovery_report_check: OK ${_mode}" TIMEOUT 300)
endforeach()

# MG-351: process termination at every statement boundary of a save (helper terminates itself from the statement
# hook), repeated kills between saves, and simulated write failures at every statement; acknowledged saves are never
# lost. Process-level evidence only: no hardware power cut is performed or claimed.
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests workspace_powerloss_child tools/workspace_powerloss_child.cpp)
    target_link_libraries(workspace_powerloss_child PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_powerloss_child)
    mg_add_qtest(mg_qt_tests test_workspace_powerloss workspace_qt/test_workspace_powerloss.cpp)
    target_link_libraries(test_workspace_powerloss PRIVATE mg_workspace_qt)
    target_compile_definitions(test_workspace_powerloss PRIVATE MG_POWERLOSS_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_POWERLOSS_CHILD_PROGRAM="workspace_powerloss_child")
    # MG-4181: not RUN_SERIAL; own temporary folder, own helper processes (killed by handle, never by name), no time judged.
    set_tests_properties(test_workspace_powerloss PROPERTIES TIMEOUT 900)
endif()

# MG-350: disk failure handling - classification, failed commits never saved (memory store), recovery copies; real
# SQLite faults: disk full (engine page limit), locked (second connection), read-only file; simulated I/O error.
mg_test_program(mg_core_tests workspace_disk_fault_core_check core_standalone/workspace_disk_fault_check.cpp)
target_link_libraries(workspace_disk_fault_core_check PRIVATE mg_core)
mg_apply_flags(workspace_disk_fault_core_check)
add_test(NAME core.workspace_disk_fault_standalone COMMAND mg_core_tests workspace_disk_fault_core_check)
set_tests_properties(core.workspace_disk_fault_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_disk_fault_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_disk_faults workspace_qt/test_workspace_disk_faults.cpp)
    target_link_libraries(test_workspace_disk_faults PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_disk_faults PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-349: restore verification - schema, folder, hash, integrity, summary and every version decoded before anything
# is opened writable; restore into a new folder only (staging + rename), original and backup unchanged; damaged
# backups refused with nothing left behind.
mg_test_program(mg_core_tests workspace_restore_core_check core_standalone/workspace_restore_check.cpp)
target_link_libraries(workspace_restore_core_check PRIVATE mg_core)
mg_apply_flags(workspace_restore_core_check)
add_test(NAME core.workspace_restore_standalone COMMAND mg_core_tests workspace_restore_core_check)
set_tests_properties(core.workspace_restore_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_restore_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_restore workspace_qt/test_workspace_restore.cpp)
    target_link_libraries(test_workspace_restore PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_restore PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-348: backup scheduling - policy bounds, rotation with an independent no-version-lost oracle (unique history kept,
# named / manual / unreadable never removed), simulated 10-day schedule, sticky failure, over-quota visible.
mg_test_program(mg_core_tests workspace_backup_schedule_core_check core_standalone/workspace_backup_schedule_check.cpp)
target_link_libraries(workspace_backup_schedule_core_check PRIVATE mg_core)
mg_apply_flags(workspace_backup_schedule_core_check)
add_test(NAME core.workspace_backup_schedule_standalone COMMAND mg_core_tests workspace_backup_schedule_core_check)
set_tests_properties(core.workspace_backup_schedule_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_backup_schedule_check: OK")
# MG-2180: tiered backup thinning - retention tiers against an independent oracle, unique version holders never removed.
mg_test_program(mg_core_tests workspace_backup_thinning_check core_standalone/workspace_backup_thinning_check.cpp)
target_link_libraries(workspace_backup_thinning_check PRIVATE mg_core)
mg_apply_flags(workspace_backup_thinning_check)
add_test(NAME backlog.cap_0542c.ac01_thin_backup_retention_tiers COMMAND mg_core_tests workspace_backup_thinning_check)
set_tests_properties(backlog.cap_0542c.ac01_thin_backup_retention_tiers PROPERTIES
                     PASS_REGULAR_EXPRESSION "workspace_backup_thinning_check: OK" TIMEOUT 300)

# MG-347: backup creation - manifest codec, snapshot summary, staged publish with verification, no overwrite, failures
# publish nothing (Qt-free, scripted snapshot); real SQLite: VACUUM INTO snapshot while the write-ahead journal holds
# committed versions, manifest equals the one recomputed from the copy, restored copy equals every live version,
# transcripts scrubbed by default, corrupt copy and tampered manifest rejected.
mg_test_program(mg_core_tests workspace_backup_core_check core_standalone/workspace_backup_check.cpp)
target_link_libraries(workspace_backup_core_check PRIVATE mg_core)
mg_apply_flags(workspace_backup_core_check)
add_test(NAME core.workspace_backup_standalone COMMAND mg_core_tests workspace_backup_core_check)
set_tests_properties(core.workspace_backup_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_backup_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_backup workspace_qt/test_workspace_backup.cpp)
    target_link_libraries(test_workspace_backup PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_backup PROPERTIES RUN_SERIAL TRUE)
    mg_add_qtest(mg_qt_tests test_held_folder workspace_qt/test_held_folder.cpp)  # MG-5245
    target_link_libraries(test_held_folder PRIVATE mg_workspace_qt)
endif()

# MG-352: migration safety - schema classification, mg.migration-backup/1 manifest and folder verification (Qt-free);
# on real SQLite files a verified pre-migration safety copy in the old layout, failures injected at every migration
# statement and a child killed inside the migration leave the original readable, newer schemas refused unchanged.
mg_test_program(mg_core_tests workspace_migration_safety_core_check core_standalone/workspace_migration_safety_check.cpp)
target_link_libraries(workspace_migration_safety_core_check PRIVATE mg_core)
mg_apply_flags(workspace_migration_safety_core_check)
add_test(NAME core.workspace_migration_safety_standalone COMMAND mg_core_tests workspace_migration_safety_core_check)
set_tests_properties(core.workspace_migration_safety_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_migration_safety_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests workspace_migration_child tools/workspace_migration_child.cpp)
    target_link_libraries(workspace_migration_child PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_migration_child)
    mg_add_qtest(mg_qt_tests test_workspace_migration workspace_qt/test_workspace_migration.cpp)
    target_link_libraries(test_workspace_migration PRIVATE mg_workspace_qt Qt6::Sql)
    target_compile_definitions(test_workspace_migration PRIVATE MG_MIGRATION_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_MIGRATION_CHILD_PROGRAM="workspace_migration_child")
    # MG-4181: not RUN_SERIAL; own temporary folder, own helper processes (killed by handle, never by name), no time judged.
endif()

# MG-353: portable archive - container (CRC-32, round trip, format/overlap/limit refusals), mg.archive/1 manifest and
# refusals before any file is written (Qt-free); real SQLite: one verified .mgarchive with the snapshot in the rollback
# journal, every version, no transcripts, keys or paths; assets with licences; studio File > Export Portable Archive.
mg_test_program(mg_core_tests workspace_archive_core_check core_standalone/workspace_archive_check.cpp)
target_link_libraries(workspace_archive_core_check PRIVATE mg_core)
mg_apply_flags(workspace_archive_core_check)
add_test(NAME core.workspace_archive_standalone COMMAND mg_core_tests workspace_archive_core_check)
set_tests_properties(core.workspace_archive_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_archive_check: OK")
# MG-1616 (first slice of AC-2): the container's ZIP64 form - planted (threshold lowered, damaged records refused) and a
# real archive over 4 GiB (full scope; prints "skipped" under 8 GiB free).
mg_test_program(mg_core_tests archive_zip64_check core_standalone/archive_zip64_check.cpp)
target_link_libraries(archive_zip64_check PRIVATE mg_core)
mg_apply_flags(archive_zip64_check)
add_test(NAME core.archive_container_zip64 COMMAND mg_core_tests archive_zip64_check planted)
set_tests_properties(core.archive_container_zip64 PROPERTIES PASS_REGULAR_EXPRESSION "archive_zip64_check: OK \\(planted\\)")
add_test(NAME core.archive_container_zip64_large COMMAND mg_core_tests archive_zip64_check large)
# Runs beside other tests: its own folder and no timing claim. The lock keeps it apart from test_workspace_archive_large
# (each writes several GiB into the temporary folder); COST starts it early.
set_tests_properties(core.archive_container_zip64_large PROPERTIES TIMEOUT 1200 RESOURCE_LOCK archive_large_files COST 60
    PASS_REGULAR_EXPRESSION "archive_zip64_check: OK \\(large\\)")
# MG-3851 (MG-1616 part 4): the in-house DEFLATE writer and reader - hand-written RFC 1951 vectors (stored, fixed,
# dynamic, mixed) and writer round trips; planted damaged streams and compressed container entries.
mg_test_program(mg_core_tests archive_deflate_check core_standalone/archive_deflate_check.cpp)
target_link_libraries(archive_deflate_check PRIVATE mg_core)
mg_apply_flags(archive_deflate_check)
add_test(NAME core.archive_deflate_vectors COMMAND mg_core_tests archive_deflate_check vectors)
set_tests_properties(core.archive_deflate_vectors PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "archive_deflate_check: OK \\(vectors\\)")
add_test(NAME core.archive_deflate_planted COMMAND mg_core_tests archive_deflate_check planted)
set_tests_properties(core.archive_deflate_planted PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "archive_deflate_check: OK \\(planted\\)")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_archive workspace_qt/test_workspace_archive.cpp)
    target_link_libraries(test_workspace_archive PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_archive PROPERTIES RUN_SERIAL TRUE)
    # MG-3851: a compact archive (in-house DEFLATE) of a 200-version history is smaller than its snapshot and imports
    # with identical version hashes; a damaged one is refused.
    mg_add_qtest(mg_qt_tests test_workspace_archive_compact workspace_qt/test_workspace_archive_compact.cpp)
    target_link_libraries(test_workspace_archive_compact PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_archive_compact PROPERTIES TIMEOUT 600)
endif()

# MG-354: archive import - entry-name rules and at least 20 crafted hostile archives (traversal, absolute and drive paths,
# device names, links and special files, folder entries, duplicates, encryption, compression, bombs, limits, manifest
# and header problems) refused before anything is written (Qt-free); real SQLite: export then import into a new folder
# equals the source, sources unchanged, existing target, tampered and newer-schema archives refused with nothing created.
mg_test_program(mg_core_tests workspace_archive_import_core_check core_standalone/workspace_archive_import_check.cpp)
target_link_libraries(workspace_archive_import_core_check PRIVATE mg_core)
mg_apply_flags(workspace_archive_import_core_check)
add_test(NAME core.workspace_archive_import_standalone COMMAND mg_core_tests workspace_archive_import_core_check)
set_tests_properties(core.workspace_archive_import_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_archive_import_check: OK")
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_archive_import workspace_qt/test_workspace_archive_import.cpp)
    target_link_libraries(test_workspace_archive_import PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_archive_import PROPERTIES RUN_SERIAL TRUE)
    # MG-1832: the cross-machine round trip and the refused manifest without a schema version.
    add_test(NAME workspace.archive_cross_machine_roundtrip
             COMMAND mg_qt_tests test_workspace_archive_import crossMachineRoundtrip missingSchemaVersionRefused)
    get_test_property(test_workspace_archive_import ENVIRONMENT _mg1832_env)
    set_tests_properties(workspace.archive_cross_machine_roundtrip PROPERTIES ENVIRONMENT "${_mg1832_env}" RUN_SERIAL TRUE TIMEOUT 300)
    # MG-1639: a moved archive opens offline with every linked asset; missing and changed assets are named.
    mg_add_qtest(mg_qt_tests test_moved_archive_assets workspace_qt/test_moved_archive_assets.cpp)
    target_link_libraries(test_moved_archive_assets PRIVATE mg_workspace_qt)
    set_tests_properties(test_moved_archive_assets PROPERTIES RUN_SERIAL TRUE)
    add_test(NAME backlog.cap_0229.ac04_moved_archive_opens_offline COMMAND mg_qt_tests test_moved_archive_assets)
    set_tests_properties(backlog.cap_0229.ac04_moved_archive_opens_offline PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3850: a real song workspace past 4 GiB exports and imports with the default limits (full scope; skips
    # with the free and needed space when under 14 GiB is free; removes every file it made).
    mg_add_qtest(mg_qt_tests test_workspace_archive_large workspace_qt/test_workspace_archive_large.cpp)
    target_link_libraries(test_workspace_archive_large PRIVATE mg_workspace_qt)
    # QtTest stops a test function after 300 s by default (an abort, 0xc0000409); the 4.5 GiB round trip may take longer,
    # so its watchdog matches the CTest timeout.
    # Runs beside other tests: its own folder and no timing claim; same lock as core.archive_container_zip64_large.
    set_tests_properties(test_workspace_archive_large PROPERTIES RESOURCE_LOCK archive_large_files COST 200 TIMEOUT 3600
        ENVIRONMENT_MODIFICATION "QTEST_FUNCTION_TIMEOUT=set:3540000")
    # MG-390: portable history - export/import keeps every revision, alternative, name and removed sequence; an altered
    # manifest history is refused; older manifests verify; no transcript or key text travels.
    mg_add_qtest(mg_qt_tests test_history_portability workspace_qt/test_history_portability.cpp)
    target_link_libraries(test_history_portability PRIVATE mg_workspace_qt)
    set_tests_properties(test_history_portability PROPERTIES RUN_SERIAL TRUE)
    # MG-2181 AC-5: no acknowledgement before the flush; copies of the files on disk after each acknowledgement reopen
    # with that commit; a refused COMMIT is never acknowledged.
    mg_add_qtest(mg_qt_tests test_no_ack_before_flush workspace_qt/test_no_ack_before_flush.cpp)
    target_link_libraries(test_no_ack_before_flush PRIVATE mg_workspace_qt)
    add_test(NAME backlog.cap_0543.ac05_no_ack_before_flush COMMAND mg_qt_tests test_no_ack_before_flush)
    set_tests_properties(backlog.cap_0543.ac05_no_ack_before_flush PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # MG-1834: an older song (format 1, migrated on open) keeps every version's notes and MIDI bytes, a newer format is
    # refused unchanged, a classic project imports with the same MIDI; a portable archive opens under another root with
    # every canonical hash and MIDI equal, and an altered archive is refused with nothing created.
    mg_add_qtest(mg_qt_tests test_older_song_open workspace_qt/test_older_song_open.cpp)
    target_link_libraries(test_older_song_open PRIVATE mg_workspace_qt)
    set_tests_properties(test_older_song_open PROPERTIES RUN_SERIAL TRUE)
    add_test(NAME backlog.cap_0329.ac01_open_older_project_later_build COMMAND mg_qt_tests test_older_song_open olderFormatOpensUnchanged)
    add_test(NAME backlog.cap_0329.ac02_open_portable_archive_second_machine COMMAND mg_qt_tests test_older_song_open archiveOpensOnSecondRoot)
    set_tests_properties(backlog.cap_0329.ac01_open_older_project_later_build backlog.cap_0329.ac02_open_portable_archive_second_machine
                         PROPERTIES RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # MG-391: history integration gate on real files - every versions-phase operation with a reopen after each step, a
    # stale approval across a restart, a lock bypass after a restart and an archive roundtrip.
    mg_add_qtest(mg_qt_tests test_history_integration workspace_qt/test_history_integration.cpp)
    target_link_libraries(test_history_integration PRIVATE mg_workspace_qt)
    set_tests_properties(test_history_integration PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()

# MG-355: portable transcript option - default archives carry no transcript bytes; "keep protected" keeps ciphertext only;
# imported songs open without any key; another key is refused (test-only keyed cipher stands in for DPAPI).
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_workspace_portable_transcripts workspace_qt/test_workspace_portable_transcripts.cpp)
    target_link_libraries(test_workspace_portable_transcripts PRIVATE mg_workspace_qt)
    set_tests_properties(test_workspace_portable_transcripts PROPERTIES RUN_SERIAL TRUE)
    # MG-1308: import a protected archive as a new song: music plays without a secret; three wrong-passphrase opens are
    # refused and change nothing; no plain text anywhere; the right key still opens it; skipped-transcript import plant.
    mg_add_backlog_qtest(backlog.cap_0022.ac01_import_archive_locked_transcript import_locked_transcript_check workspace_qt/import_locked_transcript_check.cpp)
    target_link_libraries(import_locked_transcript_check PRIVATE mg_workspace_qt)
    set_tests_properties(backlog.cap_0022.ac01_import_archive_locked_transcript PROPERTIES RUN_SERIAL TRUE)
endif()

# MG-356: persistence end-to-end - a child process runs a song's life to each of 8 stages (brief, intent, dispatched,
# receipt, candidate, approved, undone, edited), reports the acknowledged fingerprint and is killed; the reopened song
# and its exported-then-imported copy must have the identical fingerprint and no request may be sent on reopen.
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests workspace_e2e_child tools/workspace_e2e_child.cpp)
    target_link_libraries(workspace_e2e_child PRIVATE mg_workspace_qt)
    target_include_directories(workspace_e2e_child PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
    mg_apply_flags(workspace_e2e_child)
    mg_add_qtest(mg_qt_tests test_workspace_persistence_e2e workspace_qt/test_workspace_persistence_e2e.cpp)
    target_link_libraries(test_workspace_persistence_e2e PRIVATE mg_workspace_qt)
    target_include_directories(test_workspace_persistence_e2e PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_workspace_persistence_e2e PRIVATE MG_E2E_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_E2E_CHILD_PROGRAM="workspace_e2e_child")
    # MG-4181: not RUN_SERIAL; own temporary folder, own helper processes (killed by handle, never by name), no time judged.

    # MG-2462: a normal close and a killed process leave the same song (head, notes, undo, queues), stage by stage, and the
    # notes are read back from the file by a reader of its own (SQLite and JSON only). Same child, same rules as above.
    mg_add_qtest(mg_qt_tests test_workspace_persistence_equivalence workspace_qt/test_workspace_persistence_equivalence.cpp)
    target_link_libraries(test_workspace_persistence_equivalence PRIVATE mg_workspace_qt)
    target_include_directories(test_workspace_persistence_equivalence PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_workspace_persistence_equivalence PRIVATE MG_E2E_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_E2E_CHILD_PROGRAM="workspace_e2e_child")
    set_tests_properties(test_workspace_persistence_equivalence PROPERTIES TIMEOUT 600)
    get_test_property(test_workspace_persistence_equivalence ENVIRONMENT _mg2462_env)
    add_test(NAME backlog.r8_189.ac02 COMMAND mg_qt_tests test_workspace_persistence_equivalence closedAndKilledAreEqual comparisonNoticesDifferences)
    add_test(NAME backlog.r8_189.ac03 COMMAND mg_qt_tests test_workspace_persistence_equivalence notesReadBackFromTheFile readerNoticesOneChangedNote)
    set_tests_properties(backlog.r8_189.ac02 backlog.r8_189.ac03 PROPERTIES ENVIRONMENT "${_mg2462_env}" TIMEOUT 600)
endif()

# MG-1632 (CAP-0228 AC-3): Escape keeps the recovery journal, and discarding it asks for confirmation
# (tests/gui/test_recovery_journal_kept.cpp, offscreen; the real dialogs are answered from a timer).
if(TARGET test_recovery_journal_kept)
    set_tests_properties(test_recovery_journal_kept PROPERTIES TIMEOUT 300)
    get_test_property(test_recovery_journal_kept ENVIRONMENT _mg1632_env)
    add_test(NAME backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed COMMAND mg_studio_tests test_recovery_journal_kept)
    set_tests_properties(backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed PROPERTIES
        ENVIRONMENT "${_mg1632_env}" TIMEOUT 300)
endif()
# MG-2278 (R8-005): every decline of recovery keeps the journal or the song workspace byte for byte, and only a confirmed
# Discard removes the journal (tests/gui/test_recovery_decline_keeps.cpp, offscreen).
if(TARGET test_recovery_decline_keeps)
    set_tests_properties(test_recovery_decline_keeps PROPERTIES TIMEOUT 300)
    get_test_property(test_recovery_decline_keeps ENVIRONMENT _mg2278_env)
    add_test(NAME backlog.r8_005.ac01 COMMAND mg_studio_tests test_recovery_decline_keeps)
    set_tests_properties(backlog.r8_005.ac01 PROPERTIES ENVIRONMENT "${_mg2278_env}" TIMEOUT 300)
endif()
# MG-3913: a failed classic autosave is shown once per failure streak (tests/gui/test_autosave_failure_notice.cpp, offscreen).
if(TARGET test_autosave_failure_notice)
    set_tests_properties(test_autosave_failure_notice PROPERTIES TIMEOUT 300)
endif()

# MG-1642 AC-2 (backlog.cap_0230.ac02_restored_copy_labelled): a restored copy is labelled "Restored copy of backup <id>,
# made <time>" and the original "Original"; their histories compare by version id; unrelated songs are refused. Real
# SQLite backup and restore; read only.
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_restored_copy_label workspace_qt/test_restored_copy_label.cpp)
    target_link_libraries(test_restored_copy_label PRIVATE mg_workspace_qt Qt6::Sql)
    set_tests_properties(test_restored_copy_label PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    add_test(NAME backlog.cap_0230.ac02_restored_copy_labelled COMMAND mg_qt_tests test_restored_copy_label)
    set_tests_properties(backlog.cap_0230.ac02_restored_copy_labelled PROPERTIES RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# end MG-1642 AC-2

# MG-1643 AC-1 (backlog.cap_0231.ac01_recovery_listing): recovery lists the original's last verified version, a restored
# copy beside it (backup id, openable or its error) and the versions the copy lacks; other songs are not listed and
# nothing is written. Real SQLite backup and restore.
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_recovery_listing workspace_qt/test_recovery_listing.cpp)
    target_link_libraries(test_recovery_listing PRIVATE mg_workspace_qt Qt6::Sql)
    set_tests_properties(test_recovery_listing PROPERTIES RUN_SERIAL TRUE TIMEOUT 600)
    add_test(NAME backlog.cap_0231.ac01_recovery_listing COMMAND mg_qt_tests test_recovery_listing)
    set_tests_properties(backlog.cap_0231.ac01_recovery_listing PROPERTIES RUN_SERIAL TRUE TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# end MG-1643 AC-1

# MG-2454 (extends MG-343; backlog.r8_181.ac01..ac03): the recovery scan reports the draft's checkpoint time apart from the
# saved score's time with the age (ac01), each draft item with the checkpoint it came from (ac02), and the person's resume
# writes a checkpoint carrying the drafts forward (ac03). Each mode also rejects its planted MG-343-as-passed case.
mg_test_program(mg_core_tests checkpoint_residual_check core_standalone/checkpoint_residual_check.cpp)
target_link_libraries(checkpoint_residual_check PRIVATE mg_core)
mg_apply_flags(checkpoint_residual_check)
foreach(_mg2454 ac01 ac02 ac03)
    add_test(NAME backlog.r8_181.${_mg2454} COMMAND mg_core_tests checkpoint_residual_check ${_mg2454})
    set_tests_properties(backlog.r8_181.${_mg2454} PROPERTIES PASS_REGULAR_EXPRESSION "checkpoint_residual_check: OK" TIMEOUT 300)
endforeach()
# end MG-2454
