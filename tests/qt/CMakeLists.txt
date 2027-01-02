# Per-area test list: qt (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

if(MIDIGENESIS_BUILD_QT)
    function(mg_add_qtest runner name)
        mg_test_program(${runner} ${name} ${ARGN})
        target_link_libraries(${name} PRIVATE mg_core Qt6::Test Qt6::Core)
        target_compile_definitions(${name} PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
        set_target_properties(${name} PROPERTIES AUTOMOC ON)
        mg_apply_flags(${name})
        add_test(NAME ${name} COMMAND ${runner} ${name} ${MG_QTEST_CASES})  # no case named: all of them
        set_tests_properties(${name} PROPERTIES ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endfunction()

    file(GLOB _unit_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/unit/test_*.cpp")
    foreach(src IN LISTS _unit_tests)
        get_filename_component(n ${src} NAME_WE)
        mg_add_qtest(mg_qt_tests ${n} ${src})
        if(n MATCHES "^test_mcp_")
            target_link_libraries(${n} PRIVATE mg_mcp)
            target_compile_definitions(${n} PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
        endif()
    endforeach()

    mg_test_program(mg_core_tests mock_worker tools/mock_worker.cpp)
    mg_apply_flags(mock_worker)
    # MG-1205: fake claude executable for the Claude Code CLI backend tests (Qt-free; replays fixtures, never a model).
    mg_test_program(mg_core_tests fake_claude_cli tools/fake_claude_cli.cpp)
    target_link_libraries(fake_claude_cli PRIVATE mg_core)
    mg_apply_flags(fake_claude_cli)
    # The adversarial worker attacks the Win32 job-object sandbox (MG-096) and is Win32 code throughout.
    if(WIN32)
        mg_test_program(mg_core_tests adversarial_worker tools/adversarial_worker.cpp)
        mg_apply_flags(adversarial_worker)
    endif()

    file(GLOB _qt_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/qt/test_*.cpp")
    foreach(src IN LISTS _qt_tests)
        get_filename_component(n ${src} NAME_WE)
        mg_add_qtest(mg_qt_tests ${n} ${src})
        target_link_libraries(${n} PRIVATE mg_qtsupport Qt6::Network Qt6::Sql Qt6::Multimedia)
        target_compile_definitions(${n} PRIVATE MG_MOCK_WORKER="$<TARGET_FILE:mg_core_tests>" MG_MOCK_WORKER_PROGRAM="mock_worker" MG_ADVERSARIAL_WORKER="$<TARGET_FILE:mg_core_tests>" MG_ADVERSARIAL_WORKER_PROGRAM="adversarial_worker" MG_SAMPLE_EXTENSION="$<TARGET_FILE:sample_extension>")
        # MG-1205..1209: Claude Code CLI backend tests start the fake claude (mg_core_tests fake_claude_cli).
        if(n MATCHES "^test_claude_cli")
            target_compile_definitions(${n} PRIVATE MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_FAKE_CLAUDE_PROGRAM="fake_claude_cli"
                MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
        endif()
        if(n STREQUAL "test_credentials")  # MG-989: reads the source of the Linux keyring transport
            target_compile_definitions(${n} PRIVATE MG_SOURCE_ROOT="${PROJECT_SOURCE_DIR}")
        endif()
    endforeach()
    # MG-1365 FR-001 as reworded (lead ruling for research R161): the passed proxy rule; this computer and an approved LAN
    # server go direct, never through a proxy; an approved remote host keeps this computer's proxy settings (MG-1196, MG-4072).
    add_test(NAME backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas COMMAND mg_qt_tests test_local_compatible
             lanServerNeverUsesAProxy loopbackPostNeverUsesAProxy proxyVariablesAreIgnoredForThisComputer)
    set_tests_properties(backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1367 (CAP-0081 AC-3): every key check leaves one entry, never the key (tests/qt/test_mg1367_key_check_audit.cpp).
    add_test(NAME backlog.cap_0081.ac03_record_consent_entry_failed_key_chec COMMAND mg_qt_tests test_mg1367_key_check_audit)
    set_tests_properties(backlog.cap_0081.ac03_record_consent_entry_failed_key_chec PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2321 (R8-048, extends MG-105): batch takes keep their index and origin; their MIDI equals a single export.
    add_test(NAME backlog.r8_048.ac01 COMMAND mg_qt_tests test_mg2321_batch_take_origin)
    set_tests_properties(backlog.r8_048.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2334 (R8-061, extends MG-139): consent for a server on another computer, and the checked address.
    foreach(_mg2334 IN ITEMS "ac01|lanConsentTexts|lanTextVersionAsksAgain|lanNeedsConsentEveryPolicy|loopbackAndClaudeUnchanged|publicCompatibleKeepsCloudText|revertFails"
                             "ac02|mismatchRefused|equalPassesToGuard|originTable|originTableThroughTheTransport|factoryMismatchRefused|factorySetsCheckedOrigin|redirectNeverFollowed|revertFails")
        string(REPLACE "|" ";" _mg2334 "${_mg2334}")
        list(POP_FRONT _mg2334 _name)
        add_test(NAME backlog.r8_061.${_name} COMMAND mg_qt_tests test_mg2334_local_network_consent ${_mg2334})
        set_tests_properties(backlog.r8_061.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2335 (R8-062, extends MG-139): the destination allowlist is judged at send time, in every tool round.
    add_test(NAME backlog.r8_062.ac01 COMMAND mg_qt_tests test_mg2335_tool_time_allowlist)
    set_tests_properties(backlog.r8_062.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2623 (R8-350): the serialized next request on each route names no withheld track (real song tools, scripted model).
    add_test(NAME backlog.r8_350.ac01 COMMAND mg_qt_tests test_tool_result_alias_routes)
    set_tests_properties(backlog.r8_350.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3799 (R8-350): no way around the allowlist; the input limit; three figures per route (stand-ins only).
    foreach(_mg3799 IN ITEMS "ac02_allowlist_no_bypass|test_allowlist_no_bypass"
                             "ac03_cumulative_input_bound|test_send_report|inputLimitHoldsBeforeEachRequest|refusedRequestsAreCountedPerModel"
                             "ac04_separate_counts_per_route|test_send_report|figuresStayApart|claudeCodeIsNotCounted|bindCheckPerRoute|repeatAfterRateLimit|twoRoutesAtOnce")
        string(REPLACE "|" ";" _mg3799 "${_mg3799}")
        list(POP_FRONT _mg3799 _name)
        add_test(NAME backlog.r8_350.${_name} COMMAND mg_qt_tests ${_mg3799})
        set_tests_properties(backlog.r8_350.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1330 (CAP-0044, US1): the caching setting from the stored value to the bytes of the request.
    add_test(NAME backlog.cap_0044.ac01_cache_setting COMMAND mg_qt_tests test_cache_prefix_body)
    set_tests_properties(backlog.cap_0044.ac01_cache_setting PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3801 (CAP-0044): the live batch route against stand-in servers on 127.0.0.1.
    foreach(_mg3801 IN ITEMS "ac05_live_batch_one_guarded_submission|oneSubmission|redirectIsNotFollowed|requestErrorIsRefused|refusedBeforeConnecting"
                             "ac06_live_batch_uncertain_not_resent|uncertainIsNotResent"
                             "ac07_live_batch_results_same_host|resultsByName|damagedResults|otherAddress|changedAddress")
        string(REPLACE "|" ";" _mg3801 "${_mg3801}")
        list(POP_FRONT _mg3801 _name)
        add_test(NAME backlog.cap_0044.${_name} COMMAND mg_qt_tests test_claude_batch_route ${_mg3801})
        set_tests_properties(backlog.cap_0044.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1425: loop playback that takes a change at the next loop start (preview PCM, logical) and loops a region to an
    # external MIDI output (mock port, mock clock).
    foreach(_mg1425 IN ITEMS "gui.transport.swap_at_next_loop_start|swapAtNextLoopStart" "gui.transport.external_midi_loop|externalMidiLoop")
        string(REPLACE "|" ";" _mg1425 "${_mg1425}")
        list(GET _mg1425 0 _name)
        list(GET _mg1425 1 _slot)
        add_test(NAME ${_name} COMMAND mg_qt_tests test_loop_transport ${_slot})
        set_tests_properties(${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2022: extensions run with no network on Linux and macOS. The probe extension tries IPv4/IPv6 sockets through the
    # real ExtensionHost; the case fails when one opens there, and skips (reporting "not isolated") on Windows.
    add_executable(net_probe_extension tools/net_probe_extension.cpp)
    mg_apply_flags(net_probe_extension)
    if(WIN32)
        target_link_libraries(net_probe_extension PRIVATE ws2_32)
    endif()
    mg_test_program(mg_qt_tests extension_isolation_check qt/extension_isolation_check.cpp)
    target_link_libraries(extension_isolation_check PRIVATE mg_core mg_qtsupport Qt6::Test Qt6::Core)
    target_compile_definitions(extension_isolation_check PRIVATE MG_NET_PROBE_EXTENSION="$<TARGET_FILE:net_probe_extension>")
    set_target_properties(extension_isolation_check PROPERTIES AUTOMOC ON)
    mg_apply_flags(extension_isolation_check)
    add_dependencies(extension_isolation_check net_probe_extension)
    add_test(NAME platform.extension_isolation COMMAND mg_qt_tests extension_isolation_check)
    set_tests_properties(platform.extension_isolation PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "extension_isolation_check: OK" ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # test_sandbox measures CPU-time and wall-time kills of a sandboxed worker (wall limit 6 s, whole case < 10 s); under a
    # full parallel run the worker is starved and the case fails with no output (gates I and M, 2026-12-04; passes alone).
    set_tests_properties(test_sandbox PROPERTIES RUN_SERIAL TRUE)

    # Backlog acceptance checks with Qt: the program `prog` (not matched by the test_*.cpp globs) registered under the
    # acceptance test name `testname`, with the same environment as mg_add_qtest.
    function(mg_add_backlog_qtest testname prog)
        mg_test_program(mg_qt_tests ${prog} ${ARGN})
        target_link_libraries(${prog} PRIVATE mg_core Qt6::Test Qt6::Core)
        set_target_properties(${prog} PROPERTIES AUTOMOC ON)
        mg_apply_flags(${prog})
        add_test(NAME ${testname} COMMAND mg_qt_tests ${prog})
        set_tests_properties(${testname} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endfunction()
    # MG-1335 (CAP-0049 AC-2): the song factory stops at a spend refusal over HTTP (stand-in server on 127.0.0.1, a test key; no provider).
    mg_add_backlog_qtest(backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t spend_stop_http_check qt/spend_stop_http_check.cpp)
    target_link_libraries(spend_stop_http_check PRIVATE mg_qtsupport Qt6::Network)
    set_property(TEST backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t APPEND PROPERTY ENVIRONMENT "MG_NO_LIVE_CALLS=1")
    set_tests_properties(backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t PROPERTIES PASS_REGULAR_EXPRESSION "spend_stop_http_check: OK")
    # MG-2362: harmony.apply cadence rows (planned, ensemble, goal) and preview; ac01 runs ensembleCadence, ac02 previewAgainstGoal.
    mg_test_program(mg_qt_tests mg2362_harmony_cadence_check qt/mg2362_harmony_cadence_check.cpp)
    target_link_libraries(mg2362_harmony_cadence_check PRIVATE mg_mcp mg_core Qt6::Test Qt6::Core)
    set_target_properties(mg2362_harmony_cadence_check PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2362_harmony_cadence_check)
    foreach(_mg2362 IN ITEMS "ac01;ensembleCadence" "ac02;previewAgainstGoal")
        list(GET _mg2362 0 _mg2362_ac)
        list(GET _mg2362 1 _mg2362_fn)
        add_test(NAME backlog.r8_089.${_mg2362_ac} COMMAND mg_qt_tests mg2362_harmony_cadence_check ${_mg2362_fn})
        set_tests_properties(backlog.r8_089.${_mg2362_ac} PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "Totals: [0-9]+ passed, 0 failed" ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1300: keyring unavailable or locked -> storage error, recovery offers (offline, local model), no pasted canary in
    # any file after quitting; plaintext settings fallback plant found (mock keyring and model list only).
    mg_add_backlog_qtest(backlog.cap_0014.ac01_keyring_unavailable_no_canary key_custody_recovery_check qt/key_custody_recovery_check.cpp)
    target_link_libraries(key_custody_recovery_check PRIVATE mg_qtsupport Qt6::Network)
    # MG-2435 (R8-162 AC-1): a copied song folder is a song of its own; every spelling of a path opens the same song.
    mg_add_backlog_qtest(backlog.r8_162.ac01_copied_folder_and_path workspace_copy_path_check qt/workspace_copy_path_check.cpp)
    target_link_libraries(workspace_copy_path_check PRIVATE mg_workspace_qt)
    # MG-1302: the same mocks; a key kept for this session only, gone after a restart and in no file; a stored key waits for a yes.
    mg_add_backlog_qtest(backlog.cap_0016.ac01_keep_key_session_only_without_keyrin session_key_check qt/session_key_check.cpp)
    target_link_libraries(session_key_check PRIVATE mg_qtsupport Qt6::Network)
    # MG-1329 (CAP-0043 AC-1): with a key-ring label the connect never opens the key file, and an answer that does not name
    # the pinned model is refused and stops the later sends of the window (memory store and scripted adapter only).
    mg_add_backlog_qtest(backlog.cap_0043.ac01_apply_key_ring_connect cap_0043_key_ring_connect_check qt/cap_0043_key_ring_connect_check.cpp)
    target_link_libraries(cap_0043_key_ring_connect_check PRIVATE mg_qtsupport)

    # MG-323: SQLite workspace adapter (mg_workspace_qt) through the workspace service on real files, and the fixture
    # writer for the independent Python sqlite3 oracle (governance.workspace_sqlite_oracle).
    mg_add_qtest(mg_qt_tests test_workspace_sqlite workspace_qt/test_workspace_sqlite.cpp)
    target_link_libraries(test_workspace_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-2436 (R8-163 AC-1, residual after MG-323): Unicode titles byte-identical through a schema-4 downgrade, the upgrade on
    # open and a second reopen; a planted lossy copy is rejected by the same comparison.
    mg_add_backlog_qtest(backlog.r8_163.ac01_unicode_title_after_migration sqlite_unicode_migration_check qt/sqlite_unicode_migration_check.cpp)
    target_link_libraries(sqlite_unicode_migration_check PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-359: orchestration sessions on a real SQLite file across close/reopen and crash recovery (no provider calls).
    mg_add_qtest(mg_qt_tests test_session_sqlite workspace_qt/test_session_sqlite.cpp)
    target_link_libraries(test_session_sqlite PRIVATE mg_workspace_qt)
    # MG-324: single writer queue over the SQLite store (writer-thread connection, per-thread readers).
    mg_add_qtest(mg_qt_tests test_workspace_writer workspace_qt/test_workspace_writer.cpp)
    target_link_libraries(test_workspace_writer PRIVATE mg_workspace_qt)
    # MG-377..MG-381: persistent versions on real files (head-advance guard, metadata, undo after reopen, names, branches).
    mg_add_qtest(mg_qt_tests test_workspace_versions workspace_qt/test_workspace_versions.cpp)
    target_link_libraries(test_workspace_versions PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-337: durability policy on real files (recorded modes, refusal, explicit fallback, statement hook at COMMIT).
    mg_add_qtest(mg_qt_tests test_workspace_durability workspace_qt/test_workspace_durability.cpp)
    target_link_libraries(test_workspace_durability PRIVATE mg_workspace_qt)
    # MG-1309 (CAP-0023 AC-1): the durability record of a song in a synced cloud folder, on real files.
    mg_add_qtest(mg_qt_tests test_sync_folder_record workspace_qt/test_sync_folder_record.cpp)
    target_link_libraries(test_sync_folder_record PRIVATE mg_workspace_qt)
    add_test(NAME backlog.cap_0023.ac01_record COMMAND mg_qt_tests test_sync_folder_record)
    set_tests_properties(backlog.cap_0023.ac01_record PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-338: atomic revision commit on files; the full statement fault matrix runs in governance.workspace_fault_oracle.
    mg_add_qtest(mg_qt_tests test_workspace_atomic workspace_qt/test_workspace_atomic.cpp)
    target_link_libraries(test_workspace_atomic PRIVATE mg_workspace_qt)
    # MG-2447 (extends MG-338) backlog.r8_174.ac01..ac03: lost save acknowledgement resolved from the stored head;
    # linked components on one head after a fault at every statement; component digests equal before or after.
    mg_test_program(mg_qt_tests mg2447_atomic_components workspace_qt/mg2447_atomic_components.cpp)
    target_link_libraries(mg2447_atomic_components PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2447_atomic_components)
    foreach(_mg_case IN ITEMS ac01 ac02 ac03)
        add_test(NAME backlog.r8_174.${_mg_case} COMMAND mg_qt_tests mg2447_atomic_components ${_mg_case})
        set_tests_properties(backlog.r8_174.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2447_atomic_components ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2457 (extends MG-347): a restored backup is the same song (suggestion linkage, named snapshot, track digest),
    # backups during an edit are refused or exact, damaged backups and existing targets are refused.
    mg_test_program(mg_qt_tests mg2457_backup_restore workspace_qt/mg2457_backup_restore.cpp)
    target_link_libraries(mg2457_backup_restore PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2457_backup_restore)
    foreach(_mg_case ac03 ac04 ac05)
        add_test(NAME backlog.r8_184.${_mg_case} COMMAND mg_qt_tests mg2457_backup_restore ${_mg_case})
        set_tests_properties(backlog.r8_184.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2457_backup_restore ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2458 (extends MG-348): scheduled backups keep an unpromoted edit branch (rotation guard with a planted control),
    # and restoring a snapshot keeps the live edit (restore as a new workspace, in-song restore, undo).
    mg_test_program(mg_qt_tests mg2458_branch_backup workspace_qt/mg2458_branch_backup.cpp)
    target_link_libraries(mg2458_branch_backup PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2458_branch_backup)
    foreach(_mg_case ac01 ac02)
        add_test(NAME backlog.r8_185.${_mg_case} COMMAND mg_qt_tests mg2458_branch_backup ${_mg_case})
        set_tests_properties(backlog.r8_185.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2458_branch_backup ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2459 (extends MG-350): after a storage fault the safe version is named, saving resumes and export works, the
    # project lock and writer queue hold; the recovery copy holds the unsaved notes and no fault text shows a path; a
    # save cut off by process termination stays unresolved while the prior version is intact.
    mg_test_program(mg_qt_tests mg2459_disk_failure workspace_qt/mg2459_disk_failure.cpp)
    target_link_libraries(mg2459_disk_failure PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2459_disk_failure)
    foreach(_mg_case ac01 ac02 ac03)
        add_test(NAME backlog.r8_186.${_mg_case} COMMAND mg_qt_tests mg2459_disk_failure ${_mg_case})
        set_tests_properties(backlog.r8_186.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2459_disk_failure ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2784 (extends MG-344): the explicit close compaction folds the journal and leaves write-ahead logging (deferred
    # while another connection is open, no record changed); read-only opens work without the journal helper files.
    mg_test_program(mg_qt_tests mg2784_close_compaction workspace_qt/mg2784_close_compaction.cpp)
    target_link_libraries(mg2784_close_compaction PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2784_close_compaction)
    # The other program for ac03 (a writer holding the song) is fault_lock_holder in the same runner (tests/fault_storage.cmake).
    target_compile_definitions(mg2784_close_compaction PRIVATE MG_LOCK_HOLDER="$<TARGET_FILE:mg_qt_tests>" MG_LOCK_HOLDER_PROGRAM="fault_lock_holder")
    add_test(NAME workspace.mg2784_fallback_guard COMMAND mg_qt_tests mg2784_close_compaction ac03)
    set_tests_properties(workspace.mg2784_fallback_guard PROPERTIES PASS_REGULAR_EXPRESSION "mg2784_close_compaction ac03: OK"
        TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    foreach(_mg_case ac01 ac02)
        add_test(NAME backlog.r8_511.${_mg_case} COMMAND mg_qt_tests mg2784_close_compaction ${_mg_case})
        set_tests_properties(backlog.r8_511.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2784_close_compaction ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4167 (extends MG-2784): a read-only open never drops this program's record locks on a song it has open (POSIX:
    # closing any handle of a file drops them all). The other program is song_lock_probe in the same runner.
    mg_test_program(mg_qt_tests song_lock_probe tools/song_lock_probe.cpp)
    target_link_libraries(song_lock_probe PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(song_lock_probe)
    mg_test_program(mg_qt_tests mg4167_song_locks workspace_qt/mg4167_song_locks.cpp)
    target_link_libraries(mg4167_song_locks PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg4167_song_locks)
    target_compile_definitions(mg4167_song_locks PRIVATE MG_SONG_LOCK_PROBE="$<TARGET_FILE:mg_qt_tests>"
        MG_SONG_LOCK_PROBE_PROGRAM="song_lock_probe" MG_SOURCE_ROOT="${PROJECT_SOURCE_DIR}")
    foreach(_mg_case ac01 ac01_save ac02 ac03)
        add_test(NAME backlog.mg4167.${_mg_case} COMMAND mg_qt_tests mg4167_song_locks ${_mg_case})
        set_tests_properties(backlog.mg4167.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4167_song_locks ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4084 (extends MG-347, MG-348): a backup of a very long history is written without its history description
    # and reads back; an unreadable or failed backup holds the schedule for an hour and never costs a readable one; a
    # 64-256 MiB folder manifest reads again; a kill or a full disk during the copy leaves nothing listed.
    mg_test_program(mg_qt_tests mg4084_backup_manifest workspace_qt/mg4084_backup_manifest.cpp)
    target_link_libraries(mg4084_backup_manifest PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg4084_backup_manifest)
    target_compile_definitions(mg4084_backup_manifest PRIVATE MG4084_PROBE="$<TARGET_FILE:mg_qt_tests>")
    foreach(_mg_case ac01 ac01b ac01c_clock ac01c_ahead ac01c_space ac02 staging_kill disk_full)
        add_test(NAME backlog.mg4084.${_mg_case} COMMAND mg_qt_tests mg4084_backup_manifest ${_mg_case})
        set_tests_properties(backlog.mg4084.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4084_backup_manifest ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2482 (extends MG-391): a rejected alternate stays available through reopen, edits, export and import until a
    # confirmed cleanup; the history shows the same after a refresh and a new change at once.
    mg_test_program(mg_qt_tests mg2482_history_alternate workspace_qt/mg2482_history_alternate.cpp)
    target_link_libraries(mg2482_history_alternate PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2482_history_alternate)
    foreach(_mg_case ac01 ac02)
        add_test(NAME backlog.r8_209.${_mg_case} COMMAND mg_qt_tests mg2482_history_alternate ${_mg_case})
        set_tests_properties(backlog.r8_209.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2482_history_alternate ${_mg_case}: OK"
            TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2445 (extends MG-333): a very large project is refused cleanly by the import command (limit named, nothing
    # created, no path); fitting and ordinary projects import unchanged. MG-4181: not RUN_SERIAL; own temporary folder.
    mg_test_program(mg_qt_tests mg2445_large_import workspace_qt/mg2445_large_import.cpp)
    target_link_libraries(mg2445_large_import PRIVATE mg_core mg_workspace_qt mg_ws_cli Qt6::Core)
    mg_apply_flags(mg2445_large_import)
    add_test(NAME backlog.r8_172.ac01 COMMAND mg_qt_tests mg2445_large_import ac01)
    set_tests_properties(backlog.r8_172.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2445_large_import ac01: OK"
        TIMEOUT 600 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2446 (extends MG-334): a song folder outside the recent list opens by folder; wrong picks get one sentence.
    # MG-4181: not RUN_SERIAL; own temporary folder and library index.
    mg_test_program(mg_qt_tests mg2446_open_outside_recent workspace_qt/mg2446_open_outside_recent.cpp)
    target_link_libraries(mg2446_open_outside_recent PRIVATE mg_core mg_workspace_qt mg_ws_cli Qt6::Core)
    mg_apply_flags(mg2446_open_outside_recent)
    add_test(NAME backlog.r8_173.ac01 COMMAND mg_qt_tests mg2446_open_outside_recent ac01)
    set_tests_properties(backlog.r8_173.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2446_open_outside_recent ac01: OK"
        TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2968 (additions to MG-382): a view switch writes nothing across sessions; undo, merge staging, restore, history
    # search, promotion and the cleanup preview land on the right branch around switches.
    mg_test_program(mg_qt_tests mg2968_switch_journey workspace_qt/mg2968_switch_journey.cpp)
    target_link_libraries(mg2968_switch_journey PRIVATE mg_core mg_workspace_qt Qt6::Core)
    mg_apply_flags(mg2968_switch_journey)
    add_test(NAME workspace.switch_journey COMMAND mg_qt_tests mg2968_switch_journey)
    set_tests_properties(workspace.switch_journey PROPERTIES PASS_REGULAR_EXPRESSION "mg2968_switch_journey: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-339: crash tests - a child process is killed with TerminateProcess at exact points and the file is reopened.
    mg_test_program(mg_qt_tests workspace_crash_child tools/workspace_crash_child.cpp)
    target_link_libraries(workspace_crash_child PRIVATE mg_core mg_workspace_qt)
    target_include_directories(workspace_crash_child PRIVATE "${PROJECT_SOURCE_DIR}/tests/core_standalone")  # MG-4981: correction_song_fixture.h
    mg_apply_flags(workspace_crash_child)
    mg_add_qtest(mg_qt_tests test_workspace_crash workspace_qt/test_workspace_crash.cpp)
    target_link_libraries(test_workspace_crash PRIVATE mg_core mg_workspace_qt)
    target_include_directories(test_workspace_crash PRIVATE "${PROJECT_SOURCE_DIR}/tests/core_standalone")
    target_compile_definitions(test_workspace_crash PRIVATE MG_CRASH_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_CRASH_CHILD_PROGRAM="workspace_crash_child")
    mg_test_program(mg_qt_tests workspace_fault_fixture tools/workspace_fault_fixture.cpp)
    target_link_libraries(workspace_fault_fixture PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_fault_fixture)
    if(Python3_EXECUTABLE)
        add_test(NAME governance.workspace_fault_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_fault_oracle.py"
                 $<TARGET_FILE:mg_qt_tests> --program workspace_fault_fixture "${CMAKE_CURRENT_BINARY_DIR}/workspace_fault_oracle")
        set_tests_properties(governance.workspace_fault_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_fault_oracle: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        # MG-4303: the same matrix with a process per run, so the first reading of the songs' private marks can fail too.
        add_test(NAME governance.workspace_fault_oracle_cold COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_fault_oracle.py"
                 $<TARGET_FILE:mg_qt_tests> --program workspace_fault_fixture "${CMAKE_CURRENT_BINARY_DIR}/workspace_fault_oracle_cold")
        set_tests_properties(governance.workspace_fault_oracle_cold PROPERTIES PASS_REGULAR_EXPRESSION "workspace_fault_oracle: OK"
            ENVIRONMENT "MG_FAULT_COLD=1;PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-485: provider budget ledger on real files (restart, recovery, two handles, v1 upgrade).
    mg_add_qtest(mg_qt_tests test_provider_budget_sqlite workspace_qt/test_provider_budget_sqlite.cpp)
    target_link_libraries(test_provider_budget_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-340/MG-485 integration on real files (link column, both recoveries after reopen, single accounted total).
    mg_add_qtest(mg_qt_tests test_budget_link_sqlite workspace_qt/test_budget_link_sqlite.cpp)
    target_link_libraries(test_budget_link_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-494: interrupted durable tool loops and linked reservations on real files (close/reopen at every point).
    mg_add_qtest(mg_qt_tests test_resume_routing_sqlite workspace_qt/test_resume_routing_sqlite.cpp)
    target_link_libraries(test_resume_routing_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-372: retry policy on real files (chains, numbers, decisions and journal totals identical after reopen).
    mg_add_qtest(mg_qt_tests test_retry_policy_sqlite workspace_qt/test_retry_policy_sqlite.cpp)
    target_link_libraries(test_retry_policy_sqlite PRIVATE mg_workspace_qt)
    # MG-376: session integration gate on real files (three modes, real close and reopen, read-only second instance).
    mg_add_qtest(mg_qt_tests test_session_gate_sqlite workspace_qt/test_session_gate_sqlite.cpp)
    target_link_libraries(test_session_gate_sqlite PRIVATE mg_workspace_qt)
    # MG-490: provider audit on real files (restart, exact result link, candidate link, no text, v2 upgrade).
    mg_add_qtest(mg_qt_tests test_provider_audit_sqlite workspace_qt/test_provider_audit_sqlite.cpp)
    target_link_libraries(test_provider_audit_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-363: candidate storage on real files (close, reopen, list, load, approve; transcripts disabled).
    mg_add_qtest(mg_qt_tests test_candidate_store_sqlite workspace_qt/test_candidate_store_sqlite.cpp)
    target_link_libraries(test_candidate_store_sqlite PRIVATE mg_workspace_qt)
    # MG-368: collaborative mode on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_collaborative_sqlite workspace_qt/test_collaborative_sqlite.cpp)
    target_link_libraries(test_collaborative_sqlite PRIVATE mg_workspace_qt)
    # MG-369: autonomous mode on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_autonomous_sqlite workspace_qt/test_autonomous_sqlite.cpp)
    target_link_libraries(test_autonomous_sqlite PRIVATE mg_workspace_qt)
    # MG-370: pause and resume on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_pause_resume_sqlite workspace_qt/test_pause_resume_sqlite.cpp)
    target_link_libraries(test_pause_resume_sqlite PRIVATE mg_workspace_qt)
    # MG-371: cancellation on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_cancellation_sqlite workspace_qt/test_cancellation_sqlite.cpp)
    target_link_libraries(test_cancellation_sqlite PRIVATE mg_workspace_qt)
    # MG-367: guided-mode decisions and plan approval on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_guided_sqlite workspace_qt/test_guided_sqlite.cpp)
    target_link_libraries(test_guided_sqlite PRIVATE mg_workspace_qt)
    # MG-496: provider integration gate over a real project file with the curated MCP role tools (tests/qt glob adds it).
    target_link_libraries(test_provider_integration_gate PRIVATE mg_workspace_qt mg_mcp)
    # MG-491: Windows DPAPI transcript cipher and the vault on real workspace files (tests/qt glob adds the target).
    target_link_libraries(test_transcript_dpapi PRIVATE mg_workspace_qt)
    # MG-325: per-project lock with two real processes (workspace_lock_holder is the other app instance).
    mg_test_program(mg_qt_tests workspace_lock_holder tools/workspace_lock_holder.cpp)
    target_link_libraries(workspace_lock_holder PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_lock_holder)
    mg_add_qtest(mg_qt_tests test_workspace_lock workspace_qt/test_workspace_lock.cpp)
    target_link_libraries(test_workspace_lock PRIVATE mg_workspace_qt)
    target_compile_definitions(test_workspace_lock PRIVATE MG_LOCK_HOLDER="$<TARGET_FILE:mg_qt_tests>" MG_LOCK_HOLDER_PROGRAM="workspace_lock_holder")
    # Not serial (2026-12-20): every case locks a workspace in its own QTemporaryDir, and its waits (15 s for the holder
    # to start, 5 s for Windows to free a killed holder's lock) are generous retries, not timing measurements.
    # MG-332: workspace command line and workspace MCP host (needs workspace_lock_holder above).
    include(${CMAKE_CURRENT_SOURCE_DIR}/workspace_cli.cmake)
    mg_test_program(mg_qt_tests workspace_sqlite_fixture tools/workspace_sqlite_fixture.cpp)
    target_link_libraries(workspace_sqlite_fixture PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_sqlite_fixture)
    if(Python3_EXECUTABLE)
        add_test(NAME governance.workspace_sqlite_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_sqlite_oracle.py"
                 $<TARGET_FILE:mg_qt_tests> --program workspace_sqlite_fixture "${CMAKE_CURRENT_BINARY_DIR}/workspace_sqlite_oracle")
        set_tests_properties(governance.workspace_sqlite_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_sqlite_oracle: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-1083h: native form of the oracle above (D2 conditions a, b, d), registered beside it until research reviews it;
    # the Python oracle stays until then. The planted runs pass only on the oracle's FAILED line.
    if(TARGET Qt6::Sql)
        mg_r7_converted_test(
            NAME governance.workspace_sqlite_oracle_native
            PROGRAM workspace_sqlite_oracle_native RUNNER mg_qt_tests
            SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_sqlite_oracle_native.cpp"
            SUBJECT_HEADERS midigenesis/workspace_qt/sqlite_store.h
            SUBJECT_LIBS mg_workspace_qt mg_core
            ALLOW_INCLUDES QByteArray QCoreApplication QJsonDocument QJsonObject QJsonValue QProcess QSqlDatabase QSqlQuery
                           QSqlRecord QString QStringList QVariant
            ALLOW_LINKS Qt6::Core Qt6::Sql
            OLD_HARNESS tests/scripts/test_workspace_sqlite_oracle.py)
        foreach(_wso_case IN ITEMS "" schema corrupt)
            set(_wso_name governance.workspace_sqlite_oracle_native)
            set(_wso_args)
            set(_wso_pass "workspace_sqlite_oracle_native: OK")
            if(_wso_case)
                set(_wso_name ${_wso_name}_planted_${_wso_case})
                set(_wso_args --plant ${_wso_case})
                set(_wso_pass "workspace_sqlite_oracle_native: FAILED")
            endif()
            add_test(NAME ${_wso_name} COMMAND mg_qt_tests workspace_sqlite_oracle_native $<TARGET_FILE:mg_qt_tests>
                     "${CMAKE_CURRENT_BINARY_DIR}/${_wso_name}" --program workspace_sqlite_fixture ${_wso_args})
            set_tests_properties(${_wso_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_wso_pass}" TIMEOUT 300
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        endforeach()
        set_tests_properties(governance.workspace_sqlite_oracle_native_planted_schema PROPERTIES
            PASS_REGULAR_EXPRESSION "FAIL WSO-080")
    endif()

    # MG-128: hybrid composition harness. hybrid_run needs a live local server and an owner-chosen model, so it is
    # never run by CTest; its evidence writer/parser is covered by test_hybrid_run against the 127.0.0.1 mock.
    add_library(mg_hybrid_run STATIC tools/hybrid_run_lib.cpp tools/hybrid_run_lib.h)
    target_link_libraries(mg_hybrid_run PUBLIC mg_qtsupport mg_core Qt6::Core Qt6::Network)
    mg_apply_flags(mg_hybrid_run)
    mg_test_program(mg_qt_tests hybrid_run tools/hybrid_run.cpp)
    target_link_libraries(hybrid_run PRIVATE mg_hybrid_run)
    mg_apply_flags(hybrid_run)
    target_link_libraries(test_hybrid_run PRIVATE mg_hybrid_run)

    # MG-181: real provider smoke (owner-approved Claude request + local model). provider_smoke contacts real
    # providers, so it is never run by CTest; its guard rails are covered by test_provider_smoke on loopback mocks.
    add_library(mg_provider_smoke STATIC tools/provider_smoke_lib.cpp tools/provider_smoke_lib.h)
    target_link_libraries(mg_provider_smoke PUBLIC mg_hybrid_run mg_qtsupport mg_core Qt6::Core Qt6::Network)
    mg_apply_flags(mg_provider_smoke)
    mg_test_program(mg_qt_tests provider_smoke tools/provider_smoke.cpp)
    target_link_libraries(provider_smoke PRIVATE mg_provider_smoke)
    mg_apply_flags(provider_smoke)
    target_link_libraries(test_provider_smoke PRIVATE mg_provider_smoke)
    target_compile_definitions(test_provider_smoke PRIVATE MG_QT_TESTS_EXE="$<TARGET_FILE:mg_qt_tests>")

    # Owner-approved real-provider validation runs (2026-12-01: MG-494 crash-resume, MG-375 full song). Contacts LM Studio
    # on loopback and, when asked, the Claude API under a hard spend cap, so it is never run by CTest.
    # MG-1210..1213: the Claude Code CLI tool bridge (library, programs and test links).
    include("${CMAKE_CURRENT_LIST_DIR}/cli_bridge.cmake")
    # MG-607: the commands live in a library so the mock-only test drives the same code in process (connect, aisong).
    add_library(mg_real_validation STATIC tools/real_validation.cpp tools/real_validation.h)
    # MG-1215: the Claude Code CLI backend (`--backend cli`, `mg_real_run tool-bridge`) uses the group B bridge library.
    target_link_libraries(mg_real_validation PUBLIC mg_provider_smoke mg_workspace_qt mg_mcp mg_cli_bridge Qt6::Core Qt6::Network)
    mg_apply_flags(mg_real_validation)
    # MG-1081: the paid-run client is its own executable (mg_real_run <command> ...), never a program of a test runner, so
    # no test can start it (the tier check and the runner guard refuse it); no install rule.
    if(MIDIGENESIS_BUILD_REAL_RUN)
        add_executable(mg_real_run tools/real_validation_main.cpp)
        set_target_properties(mg_real_run PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        target_include_directories(mg_real_run PRIVATE "${MG_TEST_SUPPORT_DIR}")
        target_link_libraries(mg_real_run PRIVATE mg_real_validation)
        mg_apply_flags(mg_real_run)
    endif()
    target_link_libraries(test_real_validation_connect PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_connect PROPERTIES TIMEOUT 300)  # its keys stay in memory (MG-4831)
    # MG-642: the real song production mode of the same tool, mock adapters only. The tests in this family write only to
    # their own temporary folders (QTemporaryDir), so they run beside other tests unless a comment names another reason.
    target_link_libraries(test_real_song_production PRIVATE mg_real_validation)
    set_tests_properties(test_real_song_production PROPERTIES TIMEOUT 300)
    # MG-3474: one redaction result on the desktop transcript, the CLI transcript and the consent preview (fake values,
    # no provider). It reads the surface sources and fingerprints the registered study templates.
    target_compile_definitions(test_mg3474_redaction_parity PRIVATE MG_SOURCE_ROOT="${PROJECT_SOURCE_DIR}")
    foreach(_mg3474 IN ITEMS "ac01|threeSurfacesOneResult" "ac02|longInputBound" "ac03|templatesAndHelpers")
        string(REPLACE "|" ";" _mg3474 "${_mg3474}")
        list(POP_FRONT _mg3474 _name)
        add_test(NAME backlog.mg3474.${_name} COMMAND mg_qt_tests test_mg3474_redaction_parity ${_mg3474})
        set_tests_properties(backlog.mg3474.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2519: a stopped production run finished offline only by --finish-offline yes, mock adapters only.
    target_link_libraries(test_mg2519_finish_offline PRIVATE mg_real_validation)
    set_tests_properties(test_mg2519_finish_offline PROPERTIES TIMEOUT 300)
    add_test(NAME backlog.r8_246.ac02_run COMMAND mg_qt_tests test_mg2519_finish_offline)
    set_tests_properties(backlog.r8_246.ac02_run PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1354: bench rows record the saved answers the checkpoint served (replayed_requests), mock adapter only.
    target_link_libraries(test_real_validation_bench_replay PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_bench_replay PROPERTIES TIMEOUT 300)
    # MG-1078: authorization record, dry runs and option refusal of the same tool, mocks and dry runs only.
    target_link_libraries(test_real_validation_authz PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_authz PROPERTIES TIMEOUT 300)
    target_compile_definitions(test_real_validation_authz PRIVATE MG_RV_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/tools/real_validation.cpp")
    # MG-5229: a real dry run with a share takes no lock, opens no live record and says so (no request, folders of the test).
    foreach(_mg5229 IN ITEMS dryRunTakesNoLock dryRunOpensNoLiveRecord dryRunSaysWhatItDidNotRead dryRunRefusesASongCapAboveTheShare dryRunLeavesTheRecordOfARunAlone
            practiceDryRunAddsNothingToAResult)
        add_test(NAME backlog.mg_5229.${_mg5229} COMMAND $<TARGET_FILE:mg_qt_tests> test_real_validation_authz ${_mg5229})
        set_tests_properties(backlog.mg_5229.${_mg5229} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;MG_NO_LIVE_CALLS=1")
    endforeach()
    # MG-1079: money limits (reservation, cumulative cap vs allowance, deadlines, truncation) of the same tool, mocks only.
    # Serial because it times the reservation check (under 5 ms each) and races two of its own processes over the spend lock.
    target_link_libraries(test_real_validation_budget PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_budget PROPERTIES RUN_SERIAL TRUE TIMEOUT 600)
    # MG-1337 part 1 (T030): --spend-records FILE, mock adapter only, temporary folders; nothing is sent.
    target_link_libraries(test_real_validation_spend_records PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_spend_records PROPERTIES TIMEOUT 600)
    # MG-1128: the aisong plan limit, continuation and stop codes (mock adapter only).
    target_link_libraries(test_real_validation_plan_limit PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_plan_limit PROPERTIES TIMEOUT 600)
    # MG-1378 (CAP-0092 AC-2): the aisong dry run's whole-number bounds and `dry-compare` against a mock run (mock adapter
    # only, temporary folders; nothing is sent).
    target_link_libraries(test_real_validation_dry_compare PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_dry_compare PROPERTIES TIMEOUT 600)
    add_test(NAME backlog.cap_0092.ac02_dry_bounds_vs_mock_usage COMMAND mg_qt_tests test_real_validation_dry_compare)
    set_tests_properties(backlog.cap_0092.ac02_dry_bounds_vs_mock_usage PROPERTIES TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1338 (CAP-0052 AC-4): spend-total lists each held request of a share, and the key ring apart (planted files, nothing is sent).
    target_link_libraries(test_real_validation_spend_held PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_spend_held PROPERTIES TIMEOUT 300)
    add_test(NAME backlog.cap_0052.ac04_show_share_ring_reservation_separate COMMAND mg_qt_tests test_real_validation_spend_held)
    set_tests_properties(backlog.cap_0052.ac04_show_share_ring_reservation_separate PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_NO_LIVE_CALLS=1")
    # MG-1141: truncated role answers counted, coded and announced in the aisong record (mock adapter only).
    target_link_libraries(test_real_validation_role_outcomes PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_role_outcomes PROPERTIES TIMEOUT 600)
    # MG-4907 AC-2: the diagnosis of each reply in the request log and in result.json (mock adapter only).
    add_test(NAME backlog.mg4907.ac02 COMMAND mg_qt_tests test_real_validation_role_outcomes replyDiagnosisInTheRecords)
    set_tests_properties(backlog.mg4907.ac02 PROPERTIES TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1081 SC-004: usage and spend-total of the command library equal the base outputs (tests/fixtures/mg1081, read
    # only), on a temporary absent mock ledger, in process; never starts mg_real_run.
    target_link_libraries(test_real_run_parity PRIVATE mg_real_validation)
    target_compile_definitions(test_real_run_parity PRIVATE MG1081_FIXTURE_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/mg1081")
    set_tests_properties(test_real_run_parity PROPERTIES TIMEOUT 120)
    # MG-1080: payload minimisation and leak checks of the same tool (planted fake values, mocks only). Serial because it
    # times the bounding of a 1 MB message (under 2 s).
    target_link_libraries(test_real_validation_leaks PRIVATE mg_real_validation)
    set_tests_properties(test_real_validation_leaks PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    # MG-1215..1219: the CLI backend of the same tool over the fake claude programs (group A single-turn fake, group B
    # tool-loop fake and bridge); mocks only, never the real Claude Code. The bridge pipe name carries a fresh id and the CLI
    # cells are temporary folders.
    target_link_libraries(test_real_validation_cli PRIVATE mg_real_validation)
    target_compile_definitions(test_real_validation_cli PRIVATE MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_FAKE_CLAUDE_PROGRAM="fake_claude_cli"
        MG_QT_TESTS_EXE="$<TARGET_FILE:mg_qt_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    set_tests_properties(test_real_validation_cli PROPERTIES TIMEOUT 900)
    # MG-2775: the wire log names each request by its checkpoint key and attempt, equal across a resume (fakes only).
    add_test(NAME backlog.r8_502.ac01 COMMAND mg_qt_tests test_real_validation_cli stableRequestIdsAcrossResume)
    set_tests_properties(backlog.r8_502.ac01 PROPERTIES TIMEOUT 900 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # RP-173 integrity (MG-642 FR-015): resuming a real song production run commits the selected song exactly once.
    # Same tool code with mock adapters only, in its own temporary folder.
    mg_test_program(mg_qt_tests real_song_resume_commits_once integrity/real_song_resume_commits_once.cpp)
    target_link_libraries(real_song_resume_commits_once PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core)
    target_compile_definitions(real_song_resume_commits_once PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(real_song_resume_commits_once PROPERTIES AUTOMOC ON)
    mg_apply_flags(real_song_resume_commits_once)
    add_test(NAME qt.real_song_resume_commits_once COMMAND mg_qt_tests real_song_resume_commits_once)
    set_tests_properties(qt.real_song_resume_commits_once PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1145 (GEN adapter a): the G1 census digests and the G2 caps on the serialized request; MG-1146 (GEN adapter b):
    # the read-only context and refusals (gen.readonly_context; gen.no_hidden_constraint is one slot of the same program);
    # MG-1147 (GEN adapter c): replay with no output cache (gen.replay_no_cache) and the mock F16 verdict with receipts
    # (gen.mock_f16_complete).
    # Same tool code, planted tool sets and fixtures, scripted mock adapters and the transport spy only (no key, no
    # transport). Each run uses its own temporary folder, build-tokens folder included.
    foreach(_gen IN ITEMS census_digests serialized_caps readonly_context replay_no_cache mock_f16_complete)
        mg_test_program(mg_qt_tests gen_${_gen} qt/gen/gen_${_gen}.cpp)
        target_link_libraries(gen_${_gen} PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core)
        target_compile_definitions(gen_${_gen} PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
        set_target_properties(gen_${_gen} PROPERTIES AUTOMOC ON)
        mg_apply_flags(gen_${_gen})
        add_test(NAME gen.${_gen} COMMAND mg_qt_tests gen_${_gen})
        set_tests_properties(gen.${_gen} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    add_test(NAME gen.no_hidden_constraint COMMAND mg_qt_tests gen_readonly_context hiddenConstraintCheck)
    set_tests_properties(gen.no_hidden_constraint PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1127 FS-A: the fullsong safe spend path (scripted mock adapters, planted key-ring ledgers, transport spy; no key,
    # no transport). One program, one ctest per slot; each run writes only to its own temporary folder.
    mg_test_program(mg_qt_tests fsa_route qt/fs/fsa_route.cpp)
    target_link_libraries(fsa_route PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core)
    target_compile_definitions(fsa_route PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
    set_target_properties(fsa_route PROPERTIES AUTOMOC ON)
    mg_apply_flags(fsa_route)
    foreach(_fsa IN ITEMS mock_route:mockRoute dry_run_w:dryRunW song_cap:songCap strict_options:strictOptions resume_identity:resumeIdentity comparison:comparison
                         other_program:otherProgram)
        string(REPLACE ":" ";" _fsa_pair "${_fsa}")
        list(GET _fsa_pair 0 _fsa_name)
        list(GET _fsa_pair 1 _fsa_slot)
        add_test(NAME fullsong.fsa_${_fsa_name} COMMAND mg_qt_tests fsa_route ${_fsa_slot})
        set_tests_properties(fullsong.fsa_${_fsa_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1133 FS-B: fullsong study inputs (planted briefs, scripted mock adapters, transport spy; no key, no transport).
    mg_test_program(mg_qt_tests fsb_inputs qt/fs/fsb_inputs.cpp)
    target_link_libraries(fsb_inputs PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core)
    target_compile_definitions(fsb_inputs PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
    set_target_properties(fsb_inputs PROPERTIES AUTOMOC ON)
    mg_apply_flags(fsb_inputs)
    foreach(_fsb IN ITEMS brief:brief tool_turns:toolTurns form:form matched_prompts:matchedPrompts)
        string(REPLACE ":" ";" _fsb_pair "${_fsb}")
        list(GET _fsb_pair 0 _fsb_name)
        list(GET _fsb_pair 1 _fsb_slot)
        add_test(NAME fullsong.fsb_${_fsb_name} COMMAND mg_qt_tests fsb_inputs ${_fsb_slot})
        set_tests_properties(fullsong.fsb_${_fsb_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1144 FS-D: one identical validation call inside the fullsong window loop (fsd_* mock scripts, transport spy; no
    # key, no transport). One program, one ctest per slot.
    mg_test_program(mg_qt_tests fsd_same_call qt/fs/fsd_same_call.cpp)
    target_link_libraries(fsd_same_call PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core)
    target_compile_definitions(fsd_same_call PRIVATE MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_FAKE_CLAUDE_PROGRAM="fake_claude_cli")
    set_target_properties(fsd_same_call PROPERTIES AUTOMOC ON)
    mg_apply_flags(fsd_same_call)
    # Each ctest is its own process with its own temporary folder, no port and no timing claim, so they run side by side.
    foreach(_fsd IN ITEMS same_call_both_arms:sameCall record:record formatter:formatter plan_feedback:planFeedback strict_options:strictOptions
                          matched_requests:matched planted_negatives:negatives defaults:defaults)
        string(REPLACE ":" ";" _fsd_pair "${_fsd}")
        list(GET _fsd_pair 0 _fsd_name)
        list(GET _fsd_pair 1 _fsd_slot)
        add_test(NAME fullsong.fsd_${_fsd_name} COMMAND mg_qt_tests fsd_same_call ${_fsd_slot})
        set_tests_properties(fullsong.fsd_${_fsd_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3820: the position of each issue in that text; MG-3817, MG-3818, MG-3819: the repair turn and what the record says about
    # the answers; MG-4717: no raw track name in text sent to a model (same program)
    foreach(_fsp IN ITEMS issue_text_positions:positions issue_text_positions_limits:positionLimits issue_text_hash:textHash
                          repair_turn_location:repairTurnLocation repair_preserves_notes:repairPreservesNotes
                          record_tool_selections:recordToolSelections
                          raw_name_planted:rawNamePlanted raw_name_formatter:rawNameFormatter raw_name_private_mark:rawNamePrivate)
        string(REPLACE ":" ";" _fsp_pair "${_fsp}")
        list(GET _fsp_pair 0 _fsp_name)
        list(GET _fsp_pair 1 _fsp_slot)
        add_test(NAME fullsong.${_fsp_name} COMMAND mg_qt_tests fsd_same_call ${_fsp_slot})
        set_tests_properties(fullsong.${_fsp_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1342 (specs/1342-mg-1342-privacy-provider-provider-keys-and-connection-researcher-cre)
    add_test(NAME backlog.cap_0056.ac02_accept_on_check_cli COMMAND mg_qt_tests fsd_same_call acceptOnCheck)
    # The one slot of this program that takes the Claude Code route. The shell of the gate or of a developer may have one of the
    # variables which that route refuses (cli.api_key_env); test_claude_cli_preflight proves the refusal for each name.
    foreach(_key IN ITEMS ANTHROPIC_API_KEY ANTHROPIC_AUTH_TOKEN ANTHROPIC_BASE_URL ANTHROPIC_BEDROCK_BASE_URL ANTHROPIC_VERTEX_BASE_URL
                          ANTHROPIC_FOUNDRY_BASE_URL CLAUDE_CODE_OAUTH_TOKEN CLAUDE_CODE_USE_BEDROCK CLAUDE_CODE_USE_VERTEX
                          CLAUDE_CODE_USE_FOUNDRY AWS_BEARER_TOKEN_BEDROCK)
        set_property(TEST backlog.cap_0056.ac02_accept_on_check_cli APPEND PROPERTY ENVIRONMENT_MODIFICATION "${_key}=unset:")
    endforeach()
    set_tests_properties(backlog.cap_0056.ac02_accept_on_check_cli PROPERTIES RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1134 FS-C: fullsong records and resume (scripted mock adapters, planted stops in a child process). The local-model
    # slot is an operator step: it reports skipped (77) unless MG1134_LOCAL_QUALIFY=1 and a loopback server answers.
    mg_test_program(mg_qt_tests fsc_run_child tools/fsc_run_child.cpp)
    target_link_libraries(fsc_run_child PRIVATE mg_real_validation mg_core Qt6::Core)
    mg_apply_flags(fsc_run_child)
    mg_test_program(mg_qt_tests fsc_records qt/fs/fsc_records.cpp)
    target_link_libraries(fsc_records PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core Qt6::Network)
    target_compile_definitions(fsc_records PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_FSC_CHILD="$<TARGET_FILE:mg_qt_tests>"
        MG_FSC_CHILD_PROGRAM="fsc_run_child" MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_FAKE_CLAUDE_PROGRAM="fake_claude_cli")
    set_target_properties(fsc_records PROPERTIES AUTOMOC ON)
    mg_apply_flags(fsc_records)
    foreach(_fsc IN ITEMS resume:resume result_fields:resultFields kept_song:keptSong tool_log:toolLog lineage:lineage window_names:windowNames usage_rows:usageRows
                          pause:pause summary:summary write_failures:writeFailures start_check:startCheck reconcile:reconcile money_lock:moneyLock
                          other_model:otherModel missing_amount:missingAmount missing_damaged:missingAfterADamagedLine missing_lost:missingAfterALostLine missing_old:missingInOldRecords damaged_share:damagedShare
                          qualify_mock:qualifyMock qualify_local:qualifyLocal)
        string(REPLACE ":" ";" _fsc_pair "${_fsc}")
        list(GET _fsc_pair 0 _fsc_name)
        list(GET _fsc_pair 1 _fsc_slot)
        add_test(NAME fullsong.fsc_${_fsc_name} COMMAND mg_qt_tests fsc_records ${_fsc_slot})
        set_tests_properties(fullsong.fsc_${_fsc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5372: a kept song that can't be entered in the songs index is named; runs of the same second have their own folders.
    foreach(_mg5372 IN ITEMS ac02_real_names_song:indexFailureNamesSong ac03_same_second_folders:sameSecondFolders)
        string(REPLACE ":" ";" _mg5372_pair "${_mg5372}")
        list(GET _mg5372_pair 0 _mg5372_name)
        list(GET _mg5372_pair 1 _mg5372_slot)
        add_test(NAME backlog.mg_5372.${_mg5372_name} COMMAND mg_qt_tests fsc_records ${_mg5372_slot})
        set_tests_properties(backlog.mg_5372.${_mg5372_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # The local-model slot drives the real model server on 127.0.0.1:1234 when the operator turns it on, so it runs alone.
    set_tests_properties(fullsong.fsc_qualify_local PROPERTIES RUN_SERIAL TRUE TIMEOUT 900 SKIP_RETURN_CODE 77)

    file(GLOB _gui_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/gui/test_*.cpp")
    foreach(src IN LISTS _gui_tests)
        get_filename_component(n ${src} NAME_WE)
        # MG-4850: one program in two tests of 300 s, every other case each. On a loaded CI runner all cases together took 294 s
        # and more. The names come from the list of slots in the file, so a new case is in one of the two.
        # MG-4399: the same for test_unsaved_answer_kept (293 s on Linux CI, over 600 s on macOS CI).
        # MG-5402: the same for test_mg5402_close_held_song (273 s on the build computer: it waits for a song that is held).
        set(MG_QTEST_CASES "")
        set(_other_cases "")
        if(n MATCHES "^(test_mg4850_close_batch|test_unsaved_answer_kept|test_mg5402_close_held_song)$")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
            file(STRINGS "${src}" _slots REGEX "^    void [A-Za-z0-9_]+\\(\\);")
            string(REGEX MATCHALL "    void [A-Za-z0-9_]+\\(" _slots "${_slots}")  # without a comment behind a slot
            list(FILTER _slots EXCLUDE REGEX "_data\\(")  # the rows of a case, not a case
            foreach(_slot IN LISTS _slots)
                string(REGEX REPLACE "^    void ([A-Za-z0-9_]+).*" "\\1" _slot "${_slot}")
                list(LENGTH MG_QTEST_CASES _here)
                list(LENGTH _other_cases _there)
                if(_here GREATER _there)
                    list(APPEND _other_cases ${_slot})
                else()
                    list(APPEND MG_QTEST_CASES ${_slot})
                endif()
            endforeach()
            if(NOT _other_cases)
                message(FATAL_ERROR "${src}: no list of cases found")
            endif()
        endif()
        mg_add_qtest(mg_studio_tests ${n} ${src})
        target_link_libraries(${n} PRIVATE mg_gui Qt6::Widgets Qt6::Network)
        target_compile_definitions(${n} PRIVATE MG_SAMPLE_EXTENSION="$<TARGET_FILE:sample_extension>")
        if(n STREQUAL "test_mg1320_consent_windows")  # MG-1320: reads the consent register of the repository
            target_compile_definitions(${n} PRIVATE MG_SOURCE_ROOT="${PROJECT_SOURCE_DIR}")
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_glossary_tooltips")  # MG-1707: reads the user guide's Studio words section
            target_compile_definitions(${n} PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
        endif()
        if(n STREQUAL "test_cli_guided_export")  # MG-1528: the guided export dialog against export-guided of the real CLI
            target_compile_definitions(${n} PRIVATE MG_CLI_EXE="$<TARGET_FILE:midigenesis>")
            add_dependencies(${n} midigenesis)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_api_verb_route" OR n STREQUAL "test_mg4803_paid_answer_kept")  # MG-4716: a child (mg_core_tests api_verb_route_check hold_open) is killed mid-send
            target_compile_definitions(${n} PRIVATE MG_CORE_TESTS_EXE="$<TARGET_FILE:mg_core_tests>")
            add_dependencies(${n} mg_core_tests)
        endif()
        if(n STREQUAL "test_failure_class_card")  # MG-3780: the adherence card against the real adherence CLI
            target_compile_definitions(${n} PRIVATE MG_CLI_EXE="$<TARGET_FILE:midigenesis>")
            add_dependencies(${n} midigenesis)
        endif()
        if(n STREQUAL "test_album_panel" AND TARGET midigenesis_ws)  # MG-1414: the panel export against the real CLI
            target_compile_definitions(${n} PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_ALBUM_SONGS="${MG_FIXTURE_DIR}/r6/main/songs")
            add_dependencies(${n} midigenesis_ws)
            set_tests_properties(${n} PROPERTIES TIMEOUT 600)
        endif()
        if(n STREQUAL "test_restore_upgrade_copy")  # MG-1394: the command line restores the same copy
            target_compile_definitions(${n} PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>")
            add_dependencies(${n} midigenesis_ws)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg5235_ask_before_upgrade")  # MG-5235: the window, the real command line and the real tool server
            target_link_libraries(${n} PRIVATE mg_workspace_qt Qt6::Sql)
            target_compile_definitions(${n} PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>")
            add_dependencies(${n} midigenesis_ws midigenesis_ws_mcp)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_region_lock_cli_golden")  # MG-2107: the panel against the studio CLI in process
            target_link_libraries(${n} PRIVATE mg_studio_cli)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg4112_part_accepted_with_plan")  # MG-4112: the studio command line in process and the window
            target_link_libraries(${n} PRIVATE mg_ws_cli mg_workspace_qt)
            target_compile_definitions(${n} PRIVATE MG_4112_SONG="${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl")
        endif()
        if(n STREQUAL "test_mg4852_stop_is_certain")  # MG-4852: `factory resume` of the real CLI names a mark that stays
            if(TARGET midigenesis_ws)
                target_compile_definitions(${n} PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>")
                add_dependencies(${n} midigenesis_ws)
            endif()
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(_other_cases)  # MG-4850: one slot starts and ends a second studio; MG-4399; MG-5402
            add_test(NAME ${n}_2 COMMAND mg_studio_tests ${n} ${_other_cases})
            get_test_property(${n} ENVIRONMENT _env)
            set_tests_properties(${n}_2 PROPERTIES ENVIRONMENT "${_env}")
            set_tests_properties(${n} ${n}_2 PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg4888_rejected_everywhere")  # MG-4888: the window, both command lines and song.promote in process
            target_link_libraries(${n} PRIVATE mg_ws_cli mg_mcp mg_workspace_qt)
            target_compile_definitions(${n} PRIVATE MG_4888_SONG="${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl")
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg2901_approval_known_after_stop")  # MG-2901: the window and the studio command line in process
            target_link_libraries(${n} PRIVATE mg_ws_cli mg_workspace_qt)
            target_compile_definitions(${n} PRIVATE MG_2901_SONG="${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl")
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg4337_account_consent")  # MG-4337: each case opens a window
            set_tests_properties(${n} PROPERTIES TIMEOUT 900)
        endif()
        if(n STREQUAL "test_candidate_flow_gui")  # MG-3590 T001
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg4147_approval_draft")  # MG-4147: the studio document, the decisions panel and the studio CLI
            target_link_libraries(${n} PRIVATE mg_studio_cli)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg4146_ai_authorship")  # MG-4146: the AI panel, the candidate list, MCP chart.patch and the studio CLI
            target_link_libraries(${n} PRIVATE mg_mcp mg_studio_cli)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n STREQUAL "test_mg4428_edited_candidate_marks")  # MG-4428: the window, midigenesis_ws and the studio CLI in process
            target_link_libraries(${n} PRIVATE mg_ws_cli mg_studio_cli mg_workspace_qt)
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
        if(n MATCHES "^test_(safe_questions|ai_results_announced)$")  # MG-4864, MG-4866: read the source of the studio
            target_compile_definitions(${n} PRIVATE MG_SRC_DIR="${PROJECT_SOURCE_DIR}/src")
        endif()
        # MG-3588/MG-3592 (MG-4104, MG-4110): the Claude Code route's GUI tests start the fake claude only (never the real program).
        if(n MATCHES "^test_(cli_send_preview|mg4353_revoke|proof_d_cases|factory_ask|offline_stops_claude_code|unchosen_network_mode|verb_reply_kept|factory_claude_check|local_only_stops_claude_code|claude_cli_other_model|mg4805_last_look|mg4379_lost_settings_window|private_routes|safe_questions|ai_results_announced|mg1320_consent_windows|mg5228_send_records|mg5354_earlier_sends|cli_kept_replies)$")
            target_compile_definitions(${n} PRIVATE MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_FAKE_CLAUDE_PROGRAM="fake_claude_cli"
                MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli" MG_PROOF_D_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/proof_d")
            target_include_directories(${n} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/qt")
            set_tests_properties(${n} PROPERTIES TIMEOUT 300)
        endif()
    endforeach()
    # MG-1367 (CAP-0081 AC-1): eight offline states without a connection or a name lookup (tests/gui/test_mg1367_offline_states.cpp).
    add_test(NAME backlog.cap_0081.ac01_capture_network_traffic_during_offli COMMAND mg_studio_tests test_mg1367_offline_states)
    set_tests_properties(backlog.cap_0081.ac01_capture_network_traffic_during_offli PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1522 (CAP-0173 AC-1): the ledger name of the keyboard-only guided export test (tests/gui/test_export_dialog_keyboard.cpp, offscreen).
    add_test(NAME backlog.cap_0173.ac01_export_dialog_keyboard_only COMMAND mg_studio_tests test_export_dialog_keyboard)
    set_tests_properties(backlog.cap_0173.ac01_export_dialog_keyboard_only PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2432 (R8-159): Solo at hand in the Tracks dock on a laptop screen; a held roll drag outlives another track's change (offscreen).
    add_test(NAME backlog.r8_159.ac01 COMMAND mg_studio_tests test_track_solo_compact)
    add_test(NAME backlog.r8_159.ac02 COMMAND mg_studio_tests test_layered_roll_drag_kept)
    set_tests_properties(backlog.r8_159.ac01 backlog.r8_159.ac02 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1528 (CAP-0173 AC-7): the ledger name of the guided export CLI test (tests/gui/test_cli_guided_export.cpp, offscreen).
    add_test(NAME backlog.cap_0173.ac07_cli_guided_export_matches_studio COMMAND mg_studio_tests test_cli_guided_export)
    set_tests_properties(backlog.cap_0173.ac07_cli_guided_export_matches_studio PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2213: the ledger name of the lock warning test (tests/gui/test_tempo_key_lock_warning.cpp, offscreen).
    add_test(NAME backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks COMMAND mg_studio_tests test_tempo_key_lock_warning)
    set_tests_properties(backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3661: the Song factory panel (tests/gui/test_factory_panel.cpp, offscreen, scratch folders, no provider).
    set_tests_properties(test_factory_panel PROPERTIES TIMEOUT 300)
    # MG-5323: the reason for one song at a time in both factory windows (offscreen, a stand-in route that holds its songs).
    set_tests_properties(test_factory_first_song_alone PROPERTIES TIMEOUT 300)
    # MG-3635 (F26): the experiment monitor panel (tests/gui/test_experiment_monitor.cpp, offscreen, bounded).
    set_tests_properties(test_experiment_monitor PROPERTIES TIMEOUT 180)
    # MG-3603: the proof E window over captured replies (offscreen, bounded).
    set_tests_properties(test_proof_e_gui PROPERTIES TIMEOUT 300)
    # MG-1365 (CAP-0079 AC-2): the local-share line of a brief sent from the studio window; the Qt-free half is ac02.
    add_test(NAME backlog.cap_0079.ac02_window COMMAND mg_studio_tests test_proof_e_gui localReadingIsLoggedBeforeTheBriefSend)
    set_tests_properties(backlog.cap_0079.ac02_window PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1316: the studio window's Retry this step after a rate-limited plan request (offscreen, scripted mock, no provider).
    add_test(NAME test_ai_song_flow_retry_rate_limited COMMAND mg_studio_tests test_ai_song_flow retryRateLimitedPlanStep)
    set_tests_properties(test_ai_song_flow_retry_rate_limited PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4822: after a rate limit the studio's next request waits as long as the provider asked (offscreen window, its own AI
    # connection, a stand-in server on this computer, no real model).
    foreach(_wait "ac03_retry_waits;retryWaits" "ac04_cancel_ends_the_wait;cancelEndsTheWait" "ac05_long_wait_keeps_the_retry;longWaitKeepsTheRetry"
                  "ac06_no_named_wait;noNamedWait" "ac09_program_ends_in_the_wait;programEndsInTheWait"
                  "ac10_pause_after_the_record;pauseAfterTheRecord" "ac11_other_song_ends_the_wait;otherSongEndsTheWait"
                  "ac13_lock_ends_the_wait;lockEndsTheWait")
        list(GET _wait 0 _wait_name)
        list(GET _wait 1 _wait_slot)
        add_test(NAME backlog.mg_4822.${_wait_name} COMMAND mg_studio_tests test_mg4822_rate_limit_wait ${_wait_slot})
        set_tests_properties(backlog.mg_4822.${_wait_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1369: the same window with "Wait as long as the provider asks" ticked; the wait comes from the headers.
    add_test(NAME backlog.cap_0083.ac01_window_waits_by_the_headers COMMAND mg_studio_tests test_mg4822_rate_limit_wait waitsByTheHeaders)
    set_tests_properties(backlog.cap_0083.ac01_window_waits_by_the_headers PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    foreach(_shown "ac07_wait_shown_in_session;test_composer_session;pauseAfterRateLimitShown"
                   "ac08_wait_shown_in_action;test_mg4443_actions_reach_the_model;pauseIsShown"
                   "ac12_wait_shown_in_ai_verbs;test_api_verb_route;pauseShownInAiVerbs")
        list(GET _shown 0 _shown_name)
        list(GET _shown 1 _shown_program)
        list(GET _shown 2 _shown_slot)
        add_test(NAME backlog.mg_4822.${_shown_name} COMMAND mg_studio_tests ${_shown_program} ${_shown_slot})
        set_tests_properties(backlog.mg_4822.${_shown_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    set_tests_properties(test_mg4822_rate_limit_wait PROPERTIES TIMEOUT 600)
    # MG-3985: the window's approval of an AI plan with saved, unsaved and other plans (offscreen, scripted mock, no provider).
    add_test(NAME gui.ai_song_flow_saved_edit COMMAND mg_studio_tests test_ai_song_flow_saved_edit)
    set_tests_properties(test_ai_song_flow_saved_edit PROPERTIES TIMEOUT 300)
    set_tests_properties(gui.ai_song_flow_saved_edit PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3988: a tempo, metre or key typed in the Plan editor is used at approval (offscreen, scripted mock, no provider).
    add_test(NAME gui.plan_edit_third_value COMMAND mg_studio_tests test_plan_edit_third_value)
    set_tests_properties(test_plan_edit_third_value PROPERTIES TIMEOUT 300)
    set_tests_properties(gui.plan_edit_third_value PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3987: changes in the Plan editor that this song will not use are named before approval (offscreen, scripted mock).
    add_test(NAME gui.plan_edit_unused_fields COMMAND mg_studio_tests test_plan_edit_unused_fields)
    set_tests_properties(test_plan_edit_unused_fields PROPERTIES TIMEOUT 300)
    set_tests_properties(gui.plan_edit_unused_fields PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3852: the variant window's Read context and Context section controls (offscreen, offline engine, no provider).
    add_test(NAME gui.variant_context_section COMMAND mg_studio_tests test_variant_generation_panel contextSectionControls)
    set_tests_properties(gui.variant_context_section PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1614: the record's test name for one slot of the variant window test (offscreen, no provider).
    add_test(NAME backlog.cap_0223.ac07_duplicate_take_try_another_seed COMMAND mg_studio_tests test_variant_generation_panel tryAnotherSeed)
    set_tests_properties(backlog.cap_0223.ac07_duplicate_take_try_another_seed PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3830: the composition dialog's drums switch on its three ways to a song (offscreen, mock model adapters).
    add_test(NAME backlog.cap_0477c.drums_follow_parts_routes_window
             COMMAND mg_studio_tests test_provider_entrypoints drumsFollowPartsReachesEverySong)
    set_tests_properties(backlog.cap_0477c.drums_follow_parts_routes_window PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1318: the box in Generate > Compose names the AI that is asked (offscreen, mock model adapters).
    add_test(NAME backlog.cap_0032.ac02_show_selected_provider_plan_option
             COMMAND mg_studio_tests test_provider_entrypoints composeBoxNamesTheAi)
    set_tests_properties(backlog.cap_0032.ac02_show_selected_provider_plan_option PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2797: the evaluation dock's plot follows the dark and high-contrast themes; the light image is unchanged.
    add_test(NAME backlog.r8_524.ac01 COMMAND mg_studio_tests test_evaluation_dark_theme)
    set_tests_properties(backlog.r8_524.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2574: the declined-consent-to-offline-compose journey (offscreen, planted consent prompt, MOCK counters only).
    add_test(NAME backlog.r8_301.ac01 COMMAND mg_studio_tests test_declined_consent_offline)
    set_tests_properties(backlog.r8_301.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3797 (R8-301): a restart after a declined offer, and no contact from level, tour, help or project file.
    add_test(NAME backlog.r8_301.ac02_reopen_no_key_prompt_no_tour COMMAND mg_studio_tests test_declined_offer_reopen reopen tourIsNotRepeated)
    add_test(NAME backlog.r8_301.ac03_no_request_on_any_route COMMAND mg_studio_tests test_declined_offer_reopen ordinaryActions)
    set_tests_properties(backlog.r8_301.ac02_reopen_no_key_prompt_no_tour backlog.r8_301.ac03_no_request_on_any_route PROPERTIES
        TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2576 (T013): the retired saved model on reopen and the one connect flow, driven from the studio (offscreen, MOCK lists).
    add_test(NAME backlog.r8_303.ac03_studio_reopen_holds_retired_model COMMAND mg_studio_tests test_mg2576_retired_model_studio keptAtConnect reopenAnnounces oldRoute)
    add_test(NAME backlog.r8_303.ac04_studio_connect_entries COMMAND mg_studio_tests test_mg2576_retired_model_studio entries allowCoversOneLook)
    # An "api" verb session built before the model retired: held at every send (key check, date, open question, Write).
    add_test(NAME backlog.r8_303.ac05_every_send_asks_the_hold COMMAND mg_studio_tests test_verb_api_route_follows_limits retiredModelIsHeldAtEverySend)
    set_tests_properties(backlog.r8_303.ac03_studio_reopen_holds_retired_model backlog.r8_303.ac04_studio_connect_entries
        backlog.r8_303.ac05_every_send_asks_the_hold PROPERTIES
        TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3798 (R8-347): the provider window names the served and the pinned model (offscreen, loopback stand-in).
    add_test(NAME backlog.r8_347.ac02_studio_names_served_and_pinned COMMAND mg_studio_tests test_served_model_text)
    set_tests_properties(backlog.r8_347.ac02_studio_names_served_and_pinned PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3799 (R8-350): the send report in the provider window (offscreen, loopback stand-in).
    add_test(NAME backlog.r8_350.ac04_window COMMAND mg_studio_tests test_send_report_window)
    set_tests_properties(backlog.r8_350.ac04_window PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1330 (CAP-0044): the uncached-equivalent counter, its allowance and the batch part of the provider window.
    foreach(_mg1330 IN ITEMS "ac02_an_uncached_equivalent_booked_counte|counter" "ac03_uncached_equivalent_allowance_is_a_d|allowance"
                             "ac01_batch_offer_control|batchOfferControl")
        string(REPLACE "|" ";" _mg1330 "${_mg1330}")
        list(GET _mg1330 0 _name)
        list(GET _mg1330 1 _slot)
        add_test(NAME backlog.cap_0044.${_name} COMMAND mg_studio_tests test_uncached_counter ${_slot})
        set_tests_properties(backlog.cap_0044.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3801 (CAP-0044): the provider window sends an accepted batch offer (offscreen, loopback stand-in).
    add_test(NAME backlog.cap_0044.ac09_studio_control_uses_live_route COMMAND mg_studio_tests test_batch_control)
    set_tests_properties(backlog.cap_0044.ac09_studio_control_uses_live_route PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4337: a song's consent for the Claude API belongs to one account and key (invented keys, MOCK behind the real chain; offscreen).
    foreach(_mg4337 IN ITEMS "another_account_asks|anotherAccountAsks" "compared_key_is_the_sent_key|changedWhileAsked|changedDuringTheSend"
                             "question_names_the_account|questionNamesTheAccount" "no_key_and_no_name_stored|noKeyAndNoNameStored"
                             "same_account_not_asked|sameAccountNotAsked")
        string(REPLACE "|" ";" _mg4337 "${_mg4337}")
        list(POP_FRONT _mg4337 _name)
        add_test(NAME backlog.mg_4337.${_name} COMMAND mg_studio_tests test_mg4337_account_consent ${_mg4337})
        set_tests_properties(backlog.mg_4337.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4353: a person takes consents back in the window (scripted MOCK, loopback stand-in, planted Claude Code; offscreen).
    foreach(_mg4353 IN ITEMS "revoke_all_means_all|revokeAllMeansAll" "revoke_one_takes_what_builds_on_it|revokeOneTakesWhatBuildsOnIt"
                             "running_requests_stop|runningRequestsStop|planningJobStops|songBatchStops" "not_stored_is_said|notStoredIsSaid"
                             "old_entry_stays_is_said|oldEntryStaysIsSaid" "many_old_entries|manyOldEntries" "held_file_delays_nothing|heldFileDelaysNothing"
                             "new_yes_works|newYesWorks" "counts_go_on|countsGoOn"
                             "open_batch_stays_reachable|openBatchStaysReachable")
        string(REPLACE "|" ";" _mg4353 "${_mg4353}")
        list(POP_FRONT _mg4353 _name)
        add_test(NAME backlog.mg_4353.${_name} COMMAND mg_studio_tests test_mg4353_revoke ${_mg4353})
        set_tests_properties(backlog.mg_4353.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3802 (CAP-0044): batch records of a song after a restart (offscreen, loopback stand-in).
    foreach(_mg3802 IN ITEMS "ac10_batch_resumes_without_resend|submittedBatchIsCollected|amountsAndChecksWithoutTheText|recordsStayWithTheirSong|recordsStayOnThisComputer"
                             "ac11_saved_only_batch_is_uncertain|savedOnlyIsUncertain|savedOnlyIsNeverSubmitted|damagedRecordIsNamed")
        string(REPLACE "|" ";" _mg3802 "${_mg3802}")
        list(POP_FRONT _mg3802 _name)
        add_test(NAME backlog.cap_0044.${_name} COMMAND mg_studio_tests test_batch_resume ${_mg3802})
        set_tests_properties(backlog.cap_0044.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2107: the Region Lock panel and `studio lock add|remove --kind region` give the same lock state (offscreen).
    add_test(NAME backlog.cap_0492c.ac01_region_lock_panel_cli_golden COMMAND mg_studio_tests test_region_lock_cli_golden)
    set_tests_properties(backlog.cap_0492c.ac01_region_lock_panel_cli_golden PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2255 AC-1: every version of a 1,005-version branch is listed after reopening, and a restore appends one (offscreen).
    add_test(NAME backlog.cap_0614.ac01_show_revision_across_reopen COMMAND mg_studio_tests test_history_reopen everyVersionAfterReopen)
    set_tests_properties(backlog.cap_0614.ac01_show_revision_across_reopen PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1394: the copy made before a file upgrade is restored from the File menu (offscreen, temporary folders).
    add_test(NAME backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety COMMAND mg_studio_tests test_restore_upgrade_copy)
    set_tests_properties(backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1741: score edits go on while an extension's worker process is stopped; the command says why (offscreen).
    add_test(NAME backlog.cap_0272.ac01_edit_without_worker COMMAND mg_studio_tests test_edit_without_worker)
    set_tests_properties(backlog.cap_0272.ac01_edit_without_worker PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3813: what uses the space of a 1,005-edit song, and that a removal is permanent (offscreen).
    set_tests_properties(test_storage_use PROPERTIES TIMEOUT 300)
    add_test(NAME backlog.cap_0614.ac02_show_storage_use_large_history COMMAND mg_studio_tests test_storage_use largeHistory)
    set_tests_properties(backlog.cap_0614.ac02_show_storage_use_large_history PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3814: the archive import shows its steps and a cancel in any of them leaves nothing behind (offscreen).
    set_tests_properties(test_archive_import_progress PROPERTIES TIMEOUT 300)
    add_test(NAME backlog.cap_0614.ac03_show_archive_import_progress_cancel COMMAND mg_studio_tests test_archive_import_progress progressThenCancelInEveryStep)
    set_tests_properties(backlog.cap_0614.ac03_show_archive_import_progress_cancel PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3815: Undo and Restore version have their own names and keys and both bring the previous version back (offscreen).
    set_tests_properties(test_history_action_names PROPERTIES TIMEOUT 300)
    add_test(NAME backlog.cap_0614.ac04_show_history_action_distinctly COMMAND mg_studio_tests test_history_action_names distinctNamesSameVersion)
    set_tests_properties(backlog.cap_0614.ac04_show_history_action_distinctly PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3816: the recovery question names the last approved take and the exact notes changed since (offscreen).
    set_tests_properties(test_recovery_approved_take PROPERTIES TIMEOUT 300)
    add_test(NAME backlog.cap_0614.ac05_show_last_approved_take_delta_recove COMMAND mg_studio_tests test_recovery_approved_take questionNamesTakeAndNotes)
    set_tests_properties(backlog.cap_0614.ac05_show_last_approved_take_delta_recove PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1397: apply a diagnostic's fix in the studio MGL editor, then Undo (offscreen).
    add_test(NAME gui.mgl_editor.apply_fix_and_undo COMMAND mg_studio_tests test_mgl_editor applyFixAndUndo)
    set_tests_properties(gui.mgl_editor.apply_fix_and_undo PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2708: the preview of a diagnostic's fix in the studio MGL editor (offscreen).
    add_test(NAME gui.mgl_fix_preview COMMAND mg_studio_tests test_mgl_editor previewFixChangesNothing)
    set_tests_properties(gui.mgl_fix_preview PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-5374: the MGL window and the workbench name renamed or replaced parts before a plan changes the song (offscreen).
    add_test(NAME backlog.mg_5374.mgl_window COMMAND mg_studio_tests test_mgl_editor renamedPartInPreview)
    add_test(NAME backlog.mg_5374.workbench COMMAND mg_studio_tests test_composer_workbench renamedPartBeforeLoad)
    set_tests_properties(backlog.mg_5374.mgl_window backlog.mg_5374.workbench PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2791 (R8-518 AC-1): the wizard's Complexity and Creativity sliders change the song; 50/50 is byte-identical (offscreen).
    add_test(NAME backlog.r8_518.ac01 COMMAND mg_studio_tests test_wizard_dials)
    set_tests_properties(backlog.r8_518.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2989: both sliders rest on their stops and say in words what they change (offscreen).
    add_test(NAME backlog.cap_2989.ac01_wizard_sliders COMMAND mg_studio_tests test_wizard_dials slidersSnapAndShowRange)
    set_tests_properties(backlog.cap_2989.ac01_wizard_sliders PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1412 (CAP-0112 AC-2): completion offers the plan's bars, durations, roles and tracks; each one validates (offscreen).
    add_test(NAME gui.mgl_editor.context_completion COMMAND mg_studio_tests test_mgl_editor contextCompletion)
    set_tests_properties(gui.mgl_editor.context_completion PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2495: resize a note with clicks only, against a snapped drag (offscreen).
    # MG-1492: drum fill before a section, preview then undo (written, not run).
    add_test(NAME backlog.cap_0161.ac01_drum_fill_last_bar_only COMMAND mg_qt_tests test_mcp_rhythm fillBeforeSectionLastBarOnly)
    set_tests_properties(backlog.cap_0161.ac01_drum_fill_last_bar_only PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1358: redirect targets and relay hosts are judged by the allowlist (fake servers on 127.0.0.1 only).
    add_test(NAME backlog.cap_0072.ac01_enforce_host_allowlist_redirect COMMAND mg_qt_tests test_redirect_allowlist)
    set_tests_properties(backlog.cap_0072.ac01_enforce_host_allowlist_redirect PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1364 (CAP-0078 AC-6): the same check under the ledger's name.
    add_test(NAME backlog.cap_0078.ac06_refuse_relaying_host_side_channel COMMAND mg_qt_tests test_redirect_allowlist)
    set_tests_properties(backlog.cap_0078.ac06_refuse_relaying_host_side_channel PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3303: the plain local GET, the POST and the streaming POST each refuse a redirect and a relay host (127.0.0.1 only).
    add_test(NAME provider.redirect_relay_all_paths COMMAND mg_qt_tests test_transport_redirect_paths)
    set_tests_properties(provider.redirect_relay_all_paths PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1356: the recorded provider latency leaves out the key lookup (fake server on 127.0.0.1, fake keys).
    add_test(NAME backlog.cap_0070.ac01_start_latency_timer_after_credential COMMAND mg_qt_tests test_provider_latency)
    set_tests_properties(backlog.cap_0070.ac01_start_latency_timer_after_credential PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1357: the audit record keeps connection set-up and first-byte times beside the latency (fake servers on 127.0.0.1).
    add_test(NAME backlog.cap_0071.ac01_record_time_first_byte_separately COMMAND mg_qt_tests test_provider_transport_timing)
    set_tests_properties(backlog.cap_0071.ac01_record_time_first_byte_separately PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_NO_LIVE_CALLS=1")
    # MG-2543: the pipeline apply report names every dropped addition outside the applied region (planted sequence).
    add_test(NAME backlog.r8_270.ac01 COMMAND mg_qt_tests test_pipeline_dropped_additions sequenceAdditionsNamed)
    set_tests_properties(backlog.r8_270.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2549: an audition taking the transport in the song's release tail cuts it at the player's position (logical).
    add_test(NAME backlog.r8_276.ac01 COMMAND mg_qt_tests test_transport_release_tail tailCutAtPlayerPosition)
    set_tests_properties(backlog.r8_276.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2390 (specs/2390-mg-2390-extends-mg-234-bass-interaction): no MG-234 bass-interaction property holds for every run
    # of an accompaniment pattern, pad or arpeggio strategy, each exercised on the MG-234 inputs; planted: a vacuous property.
    foreach(_r8_117 "ac01;crossFamilyIndependence" "ac01_planted;crossFamilyPlanted")
        list(GET _r8_117 0 _r8_117_name)
        list(GET _r8_117 1 _r8_117_slot)
        add_test(NAME backlog.r8_117.${_r8_117_name} COMMAND mg_qt_tests test_bass_interaction ${_r8_117_slot})
        set_tests_properties(backlog.r8_117.${_r8_117_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2550: a deliberate accelerando range gives one rising tempo per bar; a steady range stays one midpoint tempo.
    add_test(NAME backlog.r8_277.ac01 COMMAND mg_qt_tests test_plan_accelerando accelerandoRisesPerBar)
    set_tests_properties(backlog.r8_277.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2554: Check MIDI loopback on mock ports (MOCK evidence): all back, none back, refusals.
    add_test(NAME backlog.r8_281.ac01 COMMAND mg_studio_tests test_midi_loopback_check loopbackAllReceived)
    set_tests_properties(backlog.r8_281.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME backlog.r8_281.ac02 COMMAND mg_studio_tests test_midi_loopback_check unwiredInputAllLost)
    set_tests_properties(backlog.r8_281.ac02 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME backlog.r8_281.ac03 COMMAND mg_studio_tests test_midi_loopback_check refusesUnsafeStarts)
    set_tests_properties(backlog.r8_281.ac03 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME backlog.r8_222.ac01 COMMAND mg_studio_tests test_layered_roll_move clickResizeMatchesSnappedDrag)
    set_tests_properties(backlog.r8_222.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2890: an item a screen reader remembers never names another note (offscreen).
    add_test(NAME backlog.mg_2890.ac01_stale_item_after_zoom COMMAND mg_studio_tests test_layered_roll_accessibility staleItemNeverNamesAnotherNote)
    set_tests_properties(backlog.mg_2890.ac01_stale_item_after_zoom PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2936: duplicate a section beside a locked drum track; the section panel at 1280x720 (offscreen).
    foreach(_mg2936 IN ITEMS ac01_duplicate_with_locked_drums:test_section_edit_panel:duplicateWithLockedDrums
                             ac01_section_panel_at_1280x720:test_responsive_layout:sectionPanelReachable)
        string(REPLACE ":" ";" _mg2936 "${_mg2936}")
        list(GET _mg2936 0 _mg2936_name)
        list(GET _mg2936 1 _mg2936_program)
        list(GET _mg2936 2 _mg2936_slot)
        add_test(NAME backlog.mg_2936.${_mg2936_name} COMMAND mg_studio_tests ${_mg2936_program} ${_mg2936_slot})
        set_tests_properties(backlog.mg_2936.${_mg2936_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2033: bars outside a regenerated window keep the engine that the plan names for them.
    add_test(NAME backlog.cap_0451.ac01_keep_planned_engine_outside_regenera COMMAND mg_qt_tests test_orch_revision otherSectionsKeepTheirEngine)
    set_tests_properties(backlog.cap_0451.ac01_keep_planned_engine_outside_regenera PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3076: planted variants that the revision role must throw away.
    add_test(NAME backlog.mg_3076.ac01_planted_rejections COMMAND mg_qt_tests test_orch_revision rejectsPlantedVariants)
    add_test(NAME backlog.mg_3076.ac01_outside_and_distance COMMAND mg_qt_tests test_orch_revision outsideAndDistance)
    set_tests_properties(backlog.mg_3076.ac01_planted_rejections backlog.mg_3076.ac01_outside_and_distance PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2417 AC-1/AC-3: evaluate.metrics calibration_detail, and genre-neutral advisory ranges.
    add_test(NAME backlog.r8_144.ac01 COMMAND mg_qt_tests test_mcp_evaluation calibrationDistribution)
    add_test(NAME backlog.r8_144.ac03 COMMAND mg_qt_tests test_mcp_evaluation genreNeutralRanges)
    set_tests_properties(backlog.r8_144.ac01 backlog.r8_144.ac03 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2370 AC-2: every melody candidate kind states its score basis; stored parts and score recomputed independently.
    add_test(NAME backlog.r8_097.ac02 COMMAND mg_qt_tests test_orch_melody scoreBasisAndComponents)
    set_tests_properties(backlog.r8_097.ac02 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1544 AC-1: a preview that was given up is never shown; closing the panel during a preview (offscreen).
    foreach(_mg1544 IN ITEMS ac01_cancelled_preview_result_dropped:cancelledPreviewResultDropped ac01_close_during_preview:closeDuringPreview
            ac02_guard_shows_and_never_acts:guardShowsAndNeverActs)
        string(REPLACE ":" ";" _mg1544 "${_mg1544}")
        list(GET _mg1544 0 _mg1544_name)
        list(GET _mg1544 1 _mg1544_slot)
        add_test(NAME backlog.cap_0182.${_mg1544_name} COMMAND mg_studio_tests test_generator_browser ${_mg1544_slot})
        set_tests_properties(backlog.cap_0182.${_mg1544_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1549 (CAP-0185): generator Audition plays through the transport within 1 s with the song unchanged; a held
    # preparation keeps the window responsive and a repeat click cancels it (offscreen, logical playback).
    foreach(_mg1549 IN ITEMS ac01_preview_audio_fast_song_unchanged:auditionPlaysFastSongUnchanged
            ac02_preview_nonblocking_and_cancellable:previewNonBlockingAndCancellable)
        string(REPLACE ":" ";" _mg1549 "${_mg1549}")
        list(GET _mg1549 0 _mg1549_name)
        list(GET _mg1549 1 _mg1549_slot)
        add_test(NAME backlog.cap_0185.${_mg1549_name} COMMAND mg_studio_tests test_mg1549_preview_audition ${_mg1549_slot})
        set_tests_properties(backlog.cap_0185.${_mg1549_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1562 (CAP-0195): wheel residue, trimming, isolation, ghost outlines, one lock refusal (offscreen).
    add_test(NAME backlog.cap_0195.ac01_no_zoom_from_scroll_residue COMMAND mg_studio_tests test_layered_roll_navigation scrollResidueDoesNotZoom)
    add_test(NAME backlog.cap_0195.ac02_no_paging_during_trim COMMAND mg_studio_tests test_layered_roll_isolation noPagingDuringTrim)
    add_test(NAME backlog.cap_0195.ac03_isolate_and_restore_exact COMMAND mg_studio_tests test_layered_roll_isolation isolateAndRestoreExact isolationEndsWhenItMust isolateFromTheMenu)
    add_test(NAME backlog.cap_0195.ac04_ghost_outline_in_greyscale COMMAND mg_studio_tests test_layered_roll_isolation ghostOutlineInGreyscale)
    add_test(NAME backlog.cap_0195.ac05_lock_refusal_same_from_all_entries COMMAND mg_studio_tests test_command_palette lockRefusalSameFromKeyAndSearch)
    set_tests_properties(backlog.cap_0195.ac01_no_zoom_from_scroll_residue
        backlog.cap_0195.ac02_no_paging_during_trim
        backlog.cap_0195.ac03_isolate_and_restore_exact
        backlog.cap_0195.ac04_ghost_outline_in_greyscale
        backlog.cap_0195.ac05_lock_refusal_same_from_all_entries
        PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1659 (CAP-0237 AC-2/AC-3): exclusive solo in the track mixer, one undo restores the earlier solos (offscreen).
    add_test(NAME backlog.cap_0237.ac02_exclusive_solo_one_undo COMMAND mg_studio_tests test_track_mixer exclusiveSoloOneUndo)
    set_tests_properties(backlog.cap_0237.ac02_exclusive_solo_one_undo PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1672 (CAP-0240 AC-1): File > New on an unsaved song asks Save, Discard or Cancel (offscreen).
    add_test(NAME backlog.cap_0240.ac01_new_song_asks_to_save COMMAND mg_studio_tests test_new_song_unsaved newSongAsksToSave defaultQuestionEscapeCancels)
    set_tests_properties(backlog.cap_0240.ac01_new_song_asks_to_save PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1660 (CAP-0237 AC-4): the show-panel command brings an off-screen Inspector back; a reset keeps other layouts.
    add_test(NAME backlog.cap_0237.ac04_dock_reachable_reset_isolated COMMAND mg_studio_tests test_dock_reach inspectorReachableAfterRestore resetLeavesOtherLayouts)
    set_tests_properties(backlog.cap_0237.ac04_dock_reachable_reset_isolated PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1679 (CAP-0242 AC-2): a higher energy target gives a candidate with higher measured section energy.
    add_test(NAME backlog.cap_0242.ac02_energy_target_candidate COMMAND mg_studio_tests test_energy_candidate candidateRaisesSection acceptDiscardStale refusals)
    set_tests_properties(backlog.cap_0242.ac02_energy_target_candidate PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1658 (CAP-0237 AC-1): audio level per bar of the FluidSynth render, beside the Energy curve's MIDI proxies.
    add_test(NAME backlog.cap_0237.ac01_audio_level_per_bar COMMAND mg_studio_tests test_audio_level levelsPerBar viewBesideEnergyCurve refusesWithoutSoundFont)
    set_tests_properties(backlog.cap_0237.ac01_audio_level_per_bar PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1684 (CAP-0243 AC-2, AC-4 merged): the composer view's next action matches the song state at 1280x720, no clipping.
    add_test(NAME backlog.cap_0243.ac02_composer_next_action_matches_state COMMAND mg_studio_tests test_composer_next_action nextActionMatchesState)
    set_tests_properties(backlog.cap_0243.ac02_composer_next_action_matches_state PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1696 (CAP-0247 AC-1): a section written by a fallback engine is announced per section (asked for, played).
    add_test(NAME backlog.cap_0247.ac01_fallback_engine_announced_per_section COMMAND mg_studio_tests test_fallback_announced announcedPerSection noFallbackNoLine)
    set_tests_properties(backlog.cap_0247.ac01_fallback_engine_announced_per_section PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1544 amendment 004 (CAP-0182 AC-2): the pad and bass guard of the studio window (menu switch, setting, notices).
    add_test(NAME backlog.cap_0182.ac02_window_guard COMMAND mg_studio_tests test_pad_bass_guard_window switchRepairsAndSays)
    set_tests_properties(backlog.cap_0182.ac02_window_guard PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3837: Alt and a menu letter open the menu on every page and with every dock; a field without its letter stays usable.
    add_test(NAME gui.menu_letters_free COMMAND mg_studio_tests test_menu_letters_free)
    set_tests_properties(gui.menu_letters_free PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1707 (CAP-0253 AC-1): the guide lists the studio words with the glossary wording; main label tooltips begin with it.
    add_test(NAME backlog.cap_0253.ac01_tooltips_match_glossary COMMAND mg_studio_tests test_glossary_tooltips tooltipsMatchGlossary)
    set_tests_properties(backlog.cap_0253.ac01_tooltips_match_glossary PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3780 (CAP-0247 AC-2/AC-4): one closed-list failure class with advice per failed generation; the adherence card
    # equals the adherence CLI's output for the same song (the real CLI, run on the saved song).
    add_test(NAME backlog.cap_0247.ac02_failure_class_and_advice COMMAND mg_studio_tests test_failure_class_card failureClassAndAdvice)
    set_tests_properties(backlog.cap_0247.ac02_failure_class_and_advice PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME backlog.cap_0247.ac04_adherence_card_equals_cli COMMAND mg_studio_tests test_failure_class_card adherenceCardEqualsCli)
    set_tests_properties(backlog.cap_0247.ac04_adherence_card_equals_cli PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4254: the adherence card reads a typed description with whole words, as the CLI's --prompt does.
    add_test(NAME gui.adherence_card_whole_words COMMAND mg_studio_tests test_failure_class_card adherenceCardReadsWholeWords)
    set_tests_properties(gui.adherence_card_whole_words PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3781 (CAP-0247 AC-3): an applied edit the studio could not verify keeps its difference on show (mock provider).
    add_test(NAME backlog.cap_0247.ac03_unverified_edit_difference COMMAND mg_studio_tests test_ai_verbs_gui unverifiedEditDifference verifiedEditShowsNoDifference)
    set_tests_properties(backlog.cap_0247.ac03_unverified_edit_difference PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4146: an AI edit applied in the studio is recorded as the model's work (offscreen, mock backends only).
    foreach(_mg4146 IN ITEMS "ac01:panelApplyNamesModel listApplyNamesModel" "ac02:createNamesModel chartRepairAndMcpPatchNameUnknownModel"
                             "ac03:exportCarriesMark" "ac04:variantStaysUnmarked" "ac05:oldApprovalsRead"
                             "ac06:newSongWindowNamesModel factoryOpenNamesModel")
        string(FIND "${_mg4146}" ":" _mg4146_at)
        string(SUBSTRING "${_mg4146}" 0 ${_mg4146_at} _mg4146_ac)
        math(EXPR _mg4146_at "${_mg4146_at} + 1")
        string(SUBSTRING "${_mg4146}" ${_mg4146_at} -1 _mg4146_slots)
        separate_arguments(_mg4146_slots)
        add_test(NAME backlog.mg_4146.${_mg4146_ac} COMMAND mg_studio_tests test_mg4146_ai_authorship ${_mg4146_slots})
        set_tests_properties(backlog.mg_4146.${_mg4146_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5228: a lost call record is said and holds the next send; a cut-off Claude Code call is named once (offscreen, stand-ins).
    foreach(_mg5228 IN ITEMS apiLostRecordIsSaidAndHolds openingSavesTheKeptLine closingSavesTheKeptLine openingSavesTheKeptCliLine killedCallIsNamedOnce readOnlyWindowMakesNoPromise startNotSavedStartsNothing endedCallsAreNotNamed failedCallsAreNotNamed notStartedIsMarked runningCallIsNotNamed newSongCallIsNamed)
        add_test(NAME backlog.mg_5228.${_mg5228} COMMAND mg_studio_tests test_mg5228_send_records ${_mg5228})
        set_tests_properties(backlog.mg_5228.${_mg5228} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5354: the notice before a mark lists what the AI panel and the New song window sent (offscreen, stand-ins).
    foreach(_mg5354 IN ITEMS panelSendsAreListed newSongSendsAreListed twoSongsFromOneWindow linkThatCannotBeWritten unusedAnswerStaysWithItsSong songWithoutFolder)
        add_test(NAME backlog.mg_5354.${_mg5354} COMMAND mg_studio_tests test_mg5354_earlier_sends ${_mg5354})
        set_tests_properties(backlog.mg_5354.${_mg5354} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4803: a paid answer counts as kept only once it was kept (offscreen, scripted stand-in).
    foreach(_mg4803 IN ITEMS lostAnswerNamedOnce lostNewSongNamedInItsWindow lostNewSongNamedAtStart keptAnswersNotNamed failedKeepIsNoLine briefAnswersCountToo killedAfterTheAnswer closedDuringTheRequest firstAnswerRecordedBeforeTheRepairQuestion newSongWindowStoresOrNot transcriptsDoNotCountAsKept discardedOnlyWhenTheStudioCloses unclosedNewSongNotNamedAtStart storedAnswerNotNamed neverSentAmountNamedOnce)
        add_test(NAME backlog.mg_4803.${_mg4803} COMMAND mg_studio_tests test_mg4803_paid_answer_kept ${_mg4803})
        set_tests_properties(backlog.mg_4803.${_mg4803} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5284: a stored paid answer is offered again until it is used or discarded (offscreen, scripted stand-in).
    foreach(_mg5284 IN ITEMS openingWritesNothing createBroughtBackApplied editBroughtBackApplied editBroughtBackStale wrongBranch
                             modelNamedFromRecord labelNotTheBoxText factsUnknownNotApplicable refusedByCheckBehindUsable
                             stopBeforeStoreOffered stopAfterStoreHeldOnce keptCandidateBothStops markFailedThenEdited repeatedCallNumber
                             discardedCandidateHolds alreadyHeldRefused storeFailsGivesBack newSongAnswerOffered newSongStoredNotOffered
                             newSongStoredUnappliedOfferedInSong stopBetweenFolderAndMark newSongAppliedNotStored secondStudioLeavesTaken
                             noCrossOffer cancelResultDiscards putAsideDiscards newSendNotDiscard olderCreateBeforeQuestion
                             wholeAfterCancelApplicable secondPanelDoesNotOffer readOnlyShowsOnly questionToldOnce
                             closedPanelNotYetDeletedLetsGo stoodInSentenceNeverShownOrSent
                             shellCreateKeepsNewSongOffer shellCreateKeepsSongOffer
                             storingMarkSongsFolderUnreadable storingMarkDamagedSong storingMarkLeavesSongsAlone
                             newSongCancelDiscards newSongOlderMarkStoredAgain editAfterOpeningRefusedBeforeKeep
                             unmatchedFileGetsNoKeptLine verbChangedThenPutAsideKeepsLine readOnlyNoDelete
                             storingMarkRecentSongDriveMissing newSongAiChangedStillMarked newSongUnreadableAnswerNamed
                             newSongSeveralFirstFolderNamed newSongRecordMissingCounted createBroughtBackStaleNoPrepareAgain
                             storingMarkAfterStudioClosed createBroughtBackStaleNewSongWindow)
        add_test(NAME backlog.mg_5284.window_${_mg5284} COMMAND mg_studio_tests test_mg5284_answers_offered_again ${_mg5284})
        set_tests_properties(backlog.mg_5284.window_${_mg5284} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5284 (FR-013, T030): a real stop on the user path: the program killed at three points, each step a child process of itself.
    add_test(NAME backlog.mg_5284.real_stop COMMAND mg_studio_tests test_mg5284_real_stop realStopAndRestart)
    set_tests_properties(backlog.mg_5284.real_stop PROPERTIES TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4147, MG-4319: approvals name the draft they came from, and the version shows it (offscreen, offline).
    target_link_libraries(test_mg4147_approval_draft PRIVATE Qt6::Sql)  # MG-4319: the test is another program that holds the song
    foreach(_mg4147 IN ITEMS "ac01:approveNamesDraft partialNamesDraftEdited composerApproveNamesDraft resumedOtherNotesStoredAgain resumedClosedReopenedCommitsShown resumedAnswerNotStored approvalStoresItsDraftFirst reopenAfterApprovalNotStale lockAfterDraftTakesOtherPath lockThenUnlockNamesDraft" "ac02:commandsShowDraft unreadableDraftLeavesEditedOut" "ac03:reopenShowsSame")
        string(FIND "${_mg4147}" ":" _mg4147_at)
        string(SUBSTRING "${_mg4147}" 0 ${_mg4147_at} _mg4147_ac)
        math(EXPR _mg4147_at "${_mg4147_at} + 1")
        string(SUBSTRING "${_mg4147}" ${_mg4147_at} -1 _mg4147_slots)
        separate_arguments(_mg4147_slots)
        add_test(NAME backlog.mg_4147.${_mg4147_ac} COMMAND mg_studio_tests test_mg4147_approval_draft ${_mg4147_slots})
        set_tests_properties(backlog.mg_4147.${_mg4147_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4349: another song asks first when the song in the window is unsaved and in no song folder (offscreen, mock replies).
    foreach(_mg4349 IN ITEMS "ac01:cancelKeepsTheSong savedSongIsNotAsked escapeKeepsTheSong damagedProjectIsNotAsked cancelledNewSongLeavesNoFolder newEmptySongAfterASavedOneIsNotAsked newEmptySongAfterDiscardIsAskedAbout songChangedMeanwhileIsAskedAbout"
                             "ac02:saveStoresTheSongFirst sameFileShowsTheSavedSong fileUnreadableAfterTheQuestionKeepsTheSong failedSaveStopsTheWay songChangedWhileTheFileIsChosen"
                             "ac03:discardSaysTheTruth importSaysThatUndoBringsItBack anotherWindowsJournalStays damagedFolderAfterDiscardLosesNothing"
                             "ac04:keptAiSongCanBeOpened aiSongThatCannotBeStoredAsksNothing"
                             "ac05:folderSongStoresWaitingEditsFirst folderSongKeepsWaitingEditsWhenTheyCannotBeStored")
        string(FIND "${_mg4349}" ":" _mg4349_at)
        string(SUBSTRING "${_mg4349}" 0 ${_mg4349_at} _mg4349_ac)
        math(EXPR _mg4349_at "${_mg4349_at} + 1")
        string(SUBSTRING "${_mg4349}" ${_mg4349_at} -1 _mg4349_slots)
        separate_arguments(_mg4349_slots)
        add_test(NAME backlog.mg_4349.${_mg4349_ac} COMMAND mg_studio_tests test_other_song_asks ${_mg4349_slots})
        set_tests_properties(backlog.mg_4349.${_mg4349_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4434: a song that comes in while the file is chosen is not saved in place of the first one (offscreen, offline Compose job).
    foreach(_mg4434 IN ITEMS "ac01:closingKeepsTheSong closingWithoutAChangeSaves closingWithoutAFileSaysWhy chosenFileIsNotTouched questionComesAgain"
                             "ac02:newKeepsTheSong newWithoutAChangeSaves"
                             "ac03:firstSaveKeepsTheSong songWithAFileIsWrittenThere"
                             "ac04:exportsLeaveTheSongUnsaved")
        string(FIND "${_mg4434}" ":" _mg4434_at)
        string(SUBSTRING "${_mg4434}" 0 ${_mg4434_at} _mg4434_ac)
        math(EXPR _mg4434_at "${_mg4434_at} + 1")
        string(SUBSTRING "${_mg4434}" ${_mg4434_at} -1 _mg4434_slots)
        separate_arguments(_mg4434_slots)
        add_test(NAME backlog.mg_4434.${_mg4434_ac} COMMAND mg_studio_tests test_save_keeps_the_song ${_mg4434_slots})
        set_tests_properties(backlog.mg_4434.${_mg4434_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4457: a composed song is not saved over the file of the song before it (offscreen, offline).
    foreach(_mg4457 IN ITEMS "ac01|test_save_keeps_the_song|composedSongAsksForAPlace composedSongWithoutAPlace undoneComposeAsksForAPlace"
                             "ac02|test_save_keeps_the_song|editsKeepTheFile failedComposeKeepsTheFile"
                             "ac03|test_composer_session|sessionFromABriefHasNoFile")
        string(REPLACE "|" ";" _mg4457 "${_mg4457}")
        list(GET _mg4457 0 _mg4457_ac)
        list(GET _mg4457 1 _mg4457_test)
        list(GET _mg4457 2 _mg4457_slots)
        separate_arguments(_mg4457_slots)
        add_test(NAME backlog.mg_4457.${_mg4457_ac} COMMAND mg_studio_tests ${_mg4457_test} ${_mg4457_slots})
        set_tests_properties(backlog.mg_4457.${_mg4457_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4554: a role with less than one turn left answers without tools (offscreen, mock remote). MG-4558: the requests with
    # no known outcome in the status (ac01) and a role's model change shown and recorded before the first send (ac02).
    # MG-4950 (ac01): with one turn left the role's request asks for the answer.
    foreach(_mgpm IN ITEMS "mg_4554.ac01|test_composer_session|roleWithLittleBudgetAnswersWithoutTools"
                           "mg_4950.ac01|test_composer_session|roleWithOneTurnLeftAnswersWithoutTools"
                           "mg_4558.ac01|test_connection_status_indicator|uncertainCountShown"
                           "mg_4558.ac02|test_composer_session|modelChangeShownBeforeSend")
        string(REPLACE "|" ";" _mgpm "${_mgpm}")
        list(GET _mgpm 0 _mgpm_ac)
        list(GET _mgpm 1 _mgpm_test)
        list(GET _mgpm 2 _mgpm_slots)
        add_test(NAME backlog.${_mgpm_ac} COMMAND mg_studio_tests ${_mgpm_test} ${_mgpm_slots})
        set_tests_properties(backlog.${_mgpm_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4465: Undo back past a composer session's first approval never saves the earlier song into the session song's file.
    foreach(_mg4465 IN ITEMS "ac01|sessionSongUndoAsksForAPlace" "ac02|sessionSongEditsKeepTheFile")
        string(REPLACE "|" ";" _mg4465 "${_mg4465}")
        list(GET _mg4465 0 _mg4465_ac)
        list(GET _mg4465 1 _mg4465_slot)
        add_test(NAME backlog.mg_4465.${_mg4465_ac} COMMAND mg_studio_tests test_composer_session ${_mg4465_slot})
        set_tests_properties(backlog.mg_4465.${_mg4465_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3795 (CAP-0247 AC-5): the summary before Apply lists changes outside the part the sentence names (mock provider).
    add_test(NAME backlog.cap_0247.ac05_changes_outside_part_listed COMMAND mg_studio_tests test_ai_verbs_gui changesOutsidePartListed)
    set_tests_properties(backlog.cap_0247.ac05_changes_outside_part_listed PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3834: a drum fill before the selected section: previewed first, Keep is one revision, Undo is exact (offscreen).
    add_test(NAME gui.insert_fill_preview_keep_undo COMMAND mg_studio_tests test_insert_fill)
    set_tests_properties(gui.insert_fill_preview_keep_undo PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2329 (R8-056 AC-1): the piano roll start check draws in software with OpenGL turned off (offscreen).
    add_test(NAME backlog.r8_056.ac01 COMMAND mg_studio_tests test_layered_roll_accel glTurnedOffDrawsSoftware)
    set_tests_properties(backlog.r8_056.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2966: the nine additions to the multi-track roll in the roll of the studio window, one slot each (offscreen).
    add_test(NAME gui.roll_additions COMMAND mg_studio_tests test_roll_additions)
    set_tests_properties(gui.roll_additions PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2967: section inspector, track manager, harmony and motif lanes and energy curve in the studio window (offscreen).
    add_test(NAME gui.arrangement_additions COMMAND mg_studio_tests test_arrangement_additions)
    set_tests_properties(gui.arrangement_additions PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2559 (R8-286 AC-1): after Retry the keyboard is back in the editor and the status line names what is edited (offscreen).
    add_test(NAME backlog.r8_286.ac01 COMMAND mg_studio_tests test_ai_connection_wiring returnsToTheRollAfterRetry)
    set_tests_properties(backlog.r8_286.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2211 (CAP-0570 AC-1): Alt+Left and Alt+Right go back and forward through the piano-roll views.
    add_test(NAME backlog.cap_0570.ac01_back_forward_view_history COMMAND mg_studio_tests test_view_history)
    set_tests_properties(backlog.cap_0570.ac01_back_forward_view_history PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3122 (RR05-0014): bar 12, then bar 40, then View Back: bar 12's zoom, row height and both scrolls come back.
    add_test(NAME backlog.rr05_0014.ac01_view_back_bar12 COMMAND mg_studio_tests test_view_history barTwelveThenForty)
    set_tests_properties(backlog.rr05_0014.ac01_view_back_bar12 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2542 (R8-269): the candidate browser filters by tag.
    add_test(NAME backlog.r8_269.ac01 COMMAND mg_studio_tests test_candidate_browser_panel filterByTag)
    set_tests_properties(backlog.r8_269.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2573 (R8-300): loop, selection, playhead and unapplied values survive a panel switch while playing.
    add_test(NAME backlog.r8_300.ac01 COMMAND mg_studio_tests test_panels_tab switchingKeepsLoopSelectionAndUnsavedValues)
    set_tests_properties(backlog.r8_300.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3782 (CAP-0247 AC-6/AC-7): a chords-only song is not an empty song; the Inspector shows declared vs estimated key.
    add_test(NAME backlog.cap_0247.ac06_chord_only_song_not_empty COMMAND mg_studio_tests test_song_content_key chordOnlySongNotEmpty)
    set_tests_properties(backlog.cap_0247.ac06_chord_only_song_not_empty PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME backlog.cap_0247.ac07_declared_vs_estimated_key COMMAND mg_studio_tests test_song_content_key declaredVsEstimatedKey)
    set_tests_properties(backlog.cap_0247.ac07_declared_vs_estimated_key PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3775 (MG-1412 AC-1/AC-4): a reopened song shows its approved plan with section states; the window's per-field plan
    # value choice equals the CLI's accept-plan-value rule (offscreen, scripted mock provider).
    add_test(NAME gui.ai_song_flow.reopen_shows_plan COMMAND mg_studio_tests test_plan_reopen_parity reopenShowsPlan)
    set_tests_properties(gui.ai_song_flow.reopen_shows_plan PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME gui.ai_song_flow.accept_plan_value_parity COMMAND mg_studio_tests test_plan_reopen_parity acceptPlanValueParity)
    set_tests_properties(gui.ai_song_flow.accept_plan_value_parity PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3776 (MG-1412 AC-6/AC-8): the plan card labels a tempo reset apart from an override, and names a metre conflict at
    # plan review before generation (offscreen, scripted mock provider).
    add_test(NAME gui.plan.tempo_reset_vs_override COMMAND mg_studio_tests test_plan_tempo_metre tempoResetVsOverride)
    set_tests_properties(gui.plan.tempo_reset_vs_override PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME gui.plan_preview.metre_conflict_before_generation COMMAND mg_studio_tests test_plan_tempo_metre metreConflictBeforeGeneration)
    set_tests_properties(gui.plan_preview.metre_conflict_before_generation PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1650 (CAP-0234 AC-3/AC-4): music synonyms list their command with its keys; keyboard selection names the target.
    add_test(NAME backlog.cap_0234.ac03_palette_music_term_synonyms COMMAND mg_studio_tests test_command_palette musicSynonymsListKeysAndTarget)
    set_tests_properties(backlog.cap_0234.ac03_palette_music_term_synonyms PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2789 (R8-516, extends MG-598): palette history and use ranking (AC-1), focus into the opened panel with the song
    # intact (AC-2), the F1 keyboard reference and shortcut refusals of MG-538/MG-527 (AC-3), every available panel entry
    # opens a visible panel in both shells (AC-4/AC-5). Offscreen.
    add_test(NAME backlog.r8_516.ac01 COMMAND mg_studio_tests test_command_palette historyRanksRecentAndPersists)
    add_test(NAME backlog.r8_516.ac02_panel_focus_song_intact COMMAND mg_studio_tests test_command_palette panelOpenFocusesPanelSongIntact)
    add_test(NAME backlog.r8_516.ac03_f1_reference_lists_live_map COMMAND mg_studio_tests test_shortcut_help rowsMatchLiveMap)
    add_test(NAME backlog.r8_516.ac03_shortcut_refusals COMMAND mg_studio_tests test_keyboard_action_map assignClearResetAndRefusals)
    add_test(NAME backlog.r8_516.ac04_every_panel_entry_opens COMMAND mg_studio_tests test_palette_catalogue everyAvailablePanelEntryOpens)
    set_tests_properties(backlog.r8_516.ac01 backlog.r8_516.ac02_panel_focus_song_intact backlog.r8_516.ac03_f1_reference_lists_live_map
        backlog.r8_516.ac03_shortcut_refusals backlog.r8_516.ac04_every_panel_entry_opens PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1503, MG-1556, MG-1560, MG-1566, MG-1574, MG-1575: tools of the layered piano roll (offscreen; written, not run).
    add_test(NAME backlog.cap_0164.ac01_fold_drum_lane_used_rows COMMAND mg_studio_tests test_layered_roll_tools foldedDrums)
    add_test(NAME backlog.cap_0192.ac01_crescendo_preview_single_undo COMMAND mg_studio_tests test_layered_roll_tools crescendoPreview)
    add_test(NAME backlog.cap_0193.ac01_shift_arrow_extends_over_empty_bars COMMAND mg_studio_tests test_layered_roll_tools timeRangeKeys)
    add_test(NAME backlog.cap_0193.ac02_swing_quantise_window COMMAND mg_studio_tests test_layered_roll_tools swingInRange)
    add_test(NAME backlog.cap_0193.ac08_moved_note_uses_track_timbre COMMAND mg_studio_tests test_layered_roll_tools movedNoteSounds)
    add_test(NAME backlog.cap_0199.ac01_extend_vs_section_jump_distinct COMMAND mg_studio_tests test_layered_roll_tools rangeAndJumpAreDistinct)
    add_test(NAME backlog.cap_0199.ac02_overlap_picker_cancel_no_change COMMAND mg_studio_tests test_layered_roll_tools pickerCancel)
    add_test(NAME backlog.cap_0199.ac03_set_selection_velocity_value COMMAND mg_studio_tests test_layered_roll_tools setVelocity)
    add_test(NAME backlog.cap_0199.ac05_snap_switch_off_for_all_gestures COMMAND mg_studio_tests test_layered_roll_tools snapSwitch)
    add_test(NAME backlog.cap_0204.ac02_scope_reverts_on_release COMMAND mg_studio_tests test_layered_roll_tools momentaryScope)
    add_test(NAME backlog.cap_0204.ac03_undo_selection_change COMMAND mg_studio_tests test_layered_roll_tools earlierSelection otherSongStartsUnselected undoAcrossSongs)
    set_tests_properties(backlog.cap_0164.ac01_fold_drum_lane_used_rows
        backlog.cap_0192.ac01_crescendo_preview_single_undo
        backlog.cap_0193.ac01_shift_arrow_extends_over_empty_bars
        backlog.cap_0193.ac02_swing_quantise_window
        backlog.cap_0193.ac08_moved_note_uses_track_timbre
        backlog.cap_0199.ac01_extend_vs_section_jump_distinct
        backlog.cap_0199.ac02_overlap_picker_cancel_no_change
        backlog.cap_0199.ac03_set_selection_velocity_value
        backlog.cap_0199.ac05_snap_switch_off_for_all_gestures
        backlog.cap_0204.ac02_scope_reverts_on_release
        backlog.cap_0204.ac03_undo_selection_change
        PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1558 (CAP-0192 AC-3): the layered roll draws in the system high-contrast colour pairs (offscreen, simulated system).
    add_test(NAME backlog.cap_0192.ac03_roll_uses_system_contrast_palette COMMAND mg_studio_tests test_theme_tokens systemContrastPairs)
    set_tests_properties(backlog.cap_0192.ac03_roll_uses_system_contrast_palette PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2560 (R8-287 AC-1): every text of the Edit page against what is behind it, as drawn, in the three themes at the
    # default and the largest text size (offscreen).
    add_test(NAME backlog.r8_287.ac01 COMMAND mg_studio_tests test_edit_contrast_walk)
    set_tests_properties(backlog.r8_287.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1564 (CAP-0197): in the studio window, a drag keeps its first direction, the note cursor reaches every note of a
    # dense passage, and Enter on a voice-leading finding shows its bar and selects its notes (offscreen).
    add_test(NAME backlog.cap_0197.ac03_drag_keeps_initial_axis COMMAND mg_studio_tests test_mg1564_axis_drag)
    add_test(NAME backlog.cap_0197.ac04_keyboard_reaches_dense_notes COMMAND mg_studio_tests test_mg1564_dense_keyboard)
    add_test(NAME backlog.cap_0197.ac05_open_finding_in_roll COMMAND mg_studio_tests test_mg1564_open_finding)
    set_tests_properties(backlog.cap_0197.ac03_drag_keeps_initial_axis backlog.cap_0197.ac04_keyboard_reaches_dense_notes
        backlog.cap_0197.ac05_open_finding_in_roll PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1565 (CAP-0198 AC-1/AC-2): Enter on a voice-leading finding selects its two notes; Shift+F10 opens the note menu
    # at the note and focus returns to it (offscreen).
    add_test(NAME backlog.cap_0198.ac01_enter_selects_finding_note_pair COMMAND mg_studio_tests test_layered_roll_interact enterSelectsFindingPair)
    add_test(NAME backlog.cap_0198.ac02_shift_f10_note_menu COMMAND mg_studio_tests test_layered_roll_interact shiftF10NoteMenu)
    set_tests_properties(backlog.cap_0198.ac01_enter_selects_finding_note_pair backlog.cap_0198.ac02_shift_f10_note_menu
        PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1604: the Studio asks before it opens a damaged MIDI file (offscreen).
    add_test(NAME backlog.mg_1604.studio_asks_before_opening_damaged_file COMMAND mg_studio_tests test_import_damaged asksBeforeOpening refusesWithoutNotes)
    set_tests_properties(backlog.mg_1604.studio_asks_before_opening_damaged_file PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4163 (reader a44): the import status line counts only warnings, names real losses first, the tempo notes once (offscreen).
    add_test(NAME gui.import_losses_before_tempo_notes COMMAND mg_studio_tests test_import_damaged lossesBeforeTempoNotes)
    set_tests_properties(gui.import_losses_before_tempo_notes PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2995: the parts and roles of a MIDI file are shown before it opens, and the person may name the lead (offscreen).
    add_test(NAME gui.import_preview_lead COMMAND mg_studio_tests test_import_preview)
    set_tests_properties(gui.import_preview_lead PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3460: a refused MIDI file names the reader's own code and text; a file that is not MIDI still says so (offscreen).
    add_test(NAME backlog.mg_3460.import_message_gives_real_reason COMMAND mg_studio_tests test_import_damaged refusalGivesTheReadersReason)
    set_tests_properties(backlog.mg_3460.import_message_gives_real_reason PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1602: sections and chords are estimated only when the box in "Develop an idea" is ticked (offscreen).
    add_test(NAME backlog.mg_1602.studio_estimates_on_request COMMAND mg_studio_tests test_import_estimate estimatesOnlyWhenTicked)
    set_tests_properties(backlog.mg_1602.studio_estimates_on_request PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2587 (R8-314): start-screen announcements, Enter in the five named views, drop-down names and dialog button contrast
    # (tests/gui/test_mg2587_a11y.cpp, offscreen; the accessibility update handler stands in for a screen reader).
    foreach(_a11y "ac01;startScreenAnnounces" "ac02;enterInNamedViews" "ac03;comboNames" "ac04;dialogButtonsContrast"
                  "ac05;enterInNamedViews" "ac06;comboNames" "ac07;dialogButtonsContrast")
        list(GET _a11y 0 _a11y_ac)
        list(GET _a11y 1 _a11y_slot)
        add_test(NAME backlog.r8_314.${_a11y_ac} COMMAND mg_studio_tests test_mg2587_a11y ${_a11y_slot})
        set_tests_properties(backlog.r8_314.${_a11y_ac} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3525: Enter on the current row of the instrument browser, the Panels tree, the recent songs and the settings results.
    add_test(NAME backlog.mg_3525.ac02_enter_in_lists COMMAND mg_studio_tests test_enter_key)
    set_tests_properties(backlog.mg_3525.ac02_enter_in_lists PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2161 (CAP-0529 AC-1): a drag is refused with a message when the active track changes (offscreen).
    add_test(NAME backlog.cap_0529.ac01_refuse_drag_on_active_track_change COMMAND mg_studio_tests test_layered_roll_move activeTrackChangeRefusesDrag)
    set_tests_properties(backlog.cap_0529.ac01_refuse_drag_on_active_track_change PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2161 (CAP-0529 AC-1): a refusal of the layered roll is also in the status bar of the window (offscreen).
    add_test(NAME backlog.cap_0529.ac01_refusal_in_the_status_bar COMMAND mg_studio_tests test_studio_pages rollRefusalInTheStatusBar)
    set_tests_properties(backlog.cap_0529.ac01_refusal_in_the_status_bar PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1456 (CAP-0135): recovered candidates apart from held drafts, explicit promotion; the browser's archive order
    # and read-only audition; the empty panel's generation request (offscreen).
    foreach(_mg1456 IN ITEMS "gui.approval_inbox.recovered_separate|test_approval_inbox_panel|recoveredSeparate"
                             "gui.candidate_browser.archive_order|test_candidate_browser_panel|archiveOrder"
                             "gui.candidate_browser.empty_starts_generation|test_candidate_browser_panel|emptyStartsGeneration"
                             # MG-3853: the unlike-candidates view and Open as draft over the shared not_draft fixture.
                             "gui.candidate_browser.unlike_archive|test_candidate_browser_panel|unlikeArchive")
        string(REPLACE "|" ";" _mg1456 "${_mg1456}")
        list(GET _mg1456 0 _n)
        list(GET _mg1456 1 _t)
        list(GET _mg1456 2 _s)
        add_test(NAME ${_n} COMMAND mg_studio_tests ${_t} ${_s})
        set_tests_properties(${_n} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3030 (CAP gui-studio, AC-1): Boundary cadences and Punch joins are studio docks on their pages, reached by
    # keyboard, the Panels tab and the palette; an old layout keeps them hidden; a studio without one fails (offscreen).
    add_test(NAME backlog.cap_3030.ac01_two_panels_docked COMMAND mg_studio_tests test_studio_docks_mg3030)
    set_tests_properties(backlog.cap_3030.ac01_two_panels_docked PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3013 (CAP provenance-audit, AC-1): role cells in the three proposal views and the roles line apart from the song
    # line, in the composer session and the AI song flow (offscreen, offline or scripted mock only).
    foreach(_mg3013 IN ITEMS "backlog.cap_3013.ac01_role_cells|test_composer_session|roleCells"
                             "backlog.cap_3013.ac01_inbox_role_cells|test_approval_inbox_panel|emptyRoleCell"
                             "backlog.cap_3013.ac01_detail_role|test_proposal_detail_panel|emptyRole"
                             "backlog.cap_3013.ac01_roles_line|test_composer_session|rolesLine"
                             "backlog.cap_3013.ac01_flow_roles_line|test_ai_song_flow|journey"
                             "backlog.cap_3013.ac01_cut_off|test_composer_session|cutOffRole")
        string(REPLACE "|" ";" _mg3013 "${_mg3013}")
        list(GET _mg3013 0 _n)
        list(GET _mg3013 1 _t)
        list(GET _mg3013 2 _s)
        add_test(NAME ${_n} COMMAND mg_studio_tests ${_t} ${_s})
        set_tests_properties(${_n} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1454 (CAP-0133 part 4): a stale disjoint candidate gets a replacement preview, an overlapping or locked one is
    # refused with the reason, the original stays in the inbox as stale (offscreen).
    add_test(NAME gui.approval_inbox.replacement_preview COMMAND mg_studio_tests test_approval_inbox_panel replacementPreview)
    set_tests_properties(gui.approval_inbox.replacement_preview PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2468 (guided mode: edit before accepting, analysis without a click; offscreen, offline).
    foreach(_mg2468 IN ITEMS "backlog.r8_195.ac02|autoAnalysis" "gui.approval_inbox.auto_analysis|autoAnalysis"
                             "gui.approval_inbox.edit_candidate|editCandidate")
        string(REPLACE "|" ";" _mg2468 "${_mg2468}")
        list(GET _mg2468 0 _n)
        list(GET _mg2468 1 _s)
        add_test(NAME ${_n} COMMAND mg_studio_tests test_approval_inbox_panel ${_s})
        set_tests_properties(${_n} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1819: the Keyboard shortcuts dialog lists the piano roll's K, J and Ctrl+Shift+D (offscreen).
    # MG-1434: an armed track finds its same-named MIDI input again after a replug, with the measured input latency (MOCK).
    add_test(NAME gui.midi_input.reconnect_same_name COMMAND mg_studio_tests test_midi_input_reconnect)
    set_tests_properties(gui.midi_input.reconnect_same_name PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME gui.keymap_lists_roll_keys COMMAND mg_studio_tests test_keyboard_action_map rollKeysListed)
    set_tests_properties(gui.keymap_lists_roll_keys PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-828, RP-178 F1-01/F1-02: the real studio connection flow with scripted local detection and a scripted
    # MOCK Claude model list (nothing contacted). One program outside the test_*.cpp glob, one ctest per QTest slot.
    mg_test_program(mg_studio_tests r6_connect_flow gui/r6_connect_flow.cpp)
    target_link_libraries(r6_connect_flow PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    target_compile_definitions(r6_connect_flow PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(r6_connect_flow PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_connect_flow)
    foreach(_mg828 "local_not_ready_explained;localNotReadyExplained" "cancel_restores_offer;cancelRestoresOffer")
        list(GET _mg828 0 _mg828_name)
        list(GET _mg828 1 _mg828_slot)
        add_test(NAME gui.r6_connect_${_mg828_name} COMMAND mg_studio_tests r6_connect_flow ${_mg828_slot})
        set_tests_properties(gui.r6_connect_${_mg828_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4060: the 16 values that are not a Claude key, on every write and read route (store double in memory, loopback
    # stand-in) and the person's way through the windows (offscreen, scripted clipboard and model list).
    mg_test_program(mg_qt_tests claude_key_writes_check qt/claude_key_writes_check.cpp)
    target_link_libraries(claude_key_writes_check PRIVATE mg_core mg_qtsupport Qt6::Test Qt6::Core Qt6::Network)
    mg_test_program(mg_studio_tests claude_key_routes_check gui/claude_key_routes_check.cpp)
    target_link_libraries(claude_key_routes_check PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    foreach(_mg4060 IN ITEMS "us1_write_routes|mg_qt_tests|claude_key_writes_check|writeRoutesRefuse"
                             "us1_old_settings_and_key_file|mg_qt_tests|claude_key_writes_check|oldSettingsAndKeyFile"
                             "us2_stored_value_never_sent|mg_qt_tests|claude_key_writes_check|storedValueIsNeverSent"
                             "tokens_and_rollback|mg_qt_tests|claude_key_writes_check|tokensAndRollback"
                             "us1_settings_page|mg_studio_tests|claude_key_routes_check|settingsPageReplace"
                             "us1_models_panel|mg_studio_tests|claude_key_routes_check|modelsPanel"
                             "us1_connect_dialog|mg_studio_tests|claude_key_routes_check|connectDialog"
                             "us1_keys_panel|mg_studio_tests|claude_key_routes_check|keysPanel"
                             "us2_stored_value_named|mg_studio_tests|claude_key_routes_check|storedValueIsNamed")
        string(REPLACE "|" ";" _mg4060 "${_mg4060}")
        list(GET _mg4060 0 _mg4060_name)
        list(GET _mg4060 1 _mg4060_runner)
        list(GET _mg4060 2 _mg4060_program)
        list(GET _mg4060 3 _mg4060_slot)
        set_target_properties(${_mg4060_program} PROPERTIES AUTOMOC ON)
        add_test(NAME backlog.mg_4060.${_mg4060_name} COMMAND ${_mg4060_runner} ${_mg4060_program} ${_mg4060_slot})
        set_tests_properties(backlog.mg_4060.${_mg4060_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4535: the Claude keys window says what governs the studio's sends (empty, past stop, coming stop through the window's clock).
    add_test(NAME backlog.mg_4535.ac01 COMMAND mg_studio_tests claude_key_routes_check keysPanelSaysWhatGoverns)
    set_tests_properties(backlog.mg_4535.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    mg_apply_flags(claude_key_writes_check)
    mg_apply_flags(claude_key_routes_check)
    # MG-730 (R6-199) ux.r6_metric_tooltip: the Compare metrics view shows each metric's registry card text as the first
    # tooltip line, its accessible description and, on keyboard row moves, the status line (offscreen, scripted MOCK).
    mg_test_program(mg_studio_tests test_r6_metric_tooltip ${CMAKE_CURRENT_SOURCE_DIR}/r6/metric_cards/test_metric_tooltip.cpp)
    target_link_libraries(test_r6_metric_tooltip PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    set_target_properties(test_r6_metric_tooltip PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r6_metric_tooltip)
    add_test(NAME ux.r6_metric_tooltip COMMAND mg_studio_tests test_r6_metric_tooltip)
    set_tests_properties(ux.r6_metric_tooltip PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1592: the song flow's last step names the real ending and the sections with changes waiting.
    mg_test_program(mg_studio_tests test_status_text_outcome ${CMAKE_CURRENT_SOURCE_DIR}/gui/status_text/test_status_text_outcome.cpp)
    target_link_libraries(test_status_text_outcome PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    set_target_properties(test_status_text_outcome PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_status_text_outcome)
    add_test(NAME backlog.cap_0216.ac01_song_flow_ending COMMAND mg_studio_tests test_status_text_outcome)
    set_tests_properties(backlog.cap_0216.ac01_song_flow_ending PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-832 (plan item 256, RP-178 F5-02): composer Cancel and close stop the provider request in flight within 2 s (scripted
    # slow provider, offscreen, no network). Named test gui.r6_composer_cancel_stops_request.
    mg_test_program(mg_studio_tests test_r6_composer_cancel_stops_request ${CMAKE_CURRENT_SOURCE_DIR}/r6/provider_cancel/test_composer_cancel_stops_request.cpp)
    target_link_libraries(test_r6_composer_cancel_stops_request PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    target_compile_definitions(test_r6_composer_cancel_stops_request PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(test_r6_composer_cancel_stops_request PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r6_composer_cancel_stops_request)
    add_test(NAME gui.r6_composer_cancel_stops_request COMMAND mg_studio_tests test_r6_composer_cancel_stops_request)
    set_tests_properties(gui.r6_composer_cancel_stops_request PROPERTIES TIMEOUT 120 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-833 (plan item 257, RP-178 F5-04/F5-05/F5-06): Provider Studio limits and prices hold on the composer session and the AI
    # song flow chain; spend is recorded in the song's ledger and shown in the Cost and tokens panel (scripted priced
    # adapter, offscreen, no network, 0 USD). One program, two named ctests over its slot groups.
    mg_test_program(mg_studio_tests test_r6_spend_safety ${CMAKE_CURRENT_SOURCE_DIR}/r6/spend_safety/test_spend_safety.cpp)
    target_link_libraries(test_r6_spend_safety PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    target_compile_definitions(test_r6_spend_safety PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(test_r6_spend_safety PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r6_spend_safety)
    add_test(NAME gui.r6_composer_respects_session_limits COMMAND mg_studio_tests test_r6_spend_safety limitCostRefusedBeforeSending
             limitRequestsHoldsExactly limitUnlimitedControl flowChainUsesStricterLimits saveFailurePausesComposer limitViewsReadNoLiveRun)
    add_test(NAME gui.r6_cost_panel_shows_spend COMMAND mg_studio_tests test_r6_spend_safety costPanelShowsSummedSpend
             costPanelUncertainAfterReopen costPanelKeyboardAndNames)
    set_tests_properties(gui.r6_composer_respects_session_limits gui.r6_cost_panel_shows_spend PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-834 (plan item 258, RP-178 F5-07): the Run controls' Promote draft merges the draft into main (main edits made after
    # the draft was created are kept; conflicts refuse with the items listed). Offscreen, scripted MOCK candidates only.
    mg_test_program(mg_studio_tests test_r6_promote_merges_main_edits ${CMAKE_CURRENT_SOURCE_DIR}/r6/drafts_provenance/test_promote_merges_main_edits.cpp)
    target_link_libraries(test_r6_promote_merges_main_edits PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    target_compile_definitions(test_r6_promote_merges_main_edits PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(test_r6_promote_merges_main_edits PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r6_promote_merges_main_edits)
    add_test(NAME gui.r6_promote_merges_main_edits COMMAND mg_studio_tests test_r6_promote_merges_main_edits)
    set_tests_properties(gui.r6_promote_merges_main_edits PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-530/MG-537: these suites turn accessibility on through the platform accessibility object (as Qt's own
    # accessibility tests do); QAccessible::setActive(true) does not make QAccessible::isActive() true in Qt 6.8.
    # Qt 6.8 defines Qt6::GuiPrivate with Qt6::Gui; newer Qt (6.11) ships it as a separate package.
    if(NOT TARGET Qt6::GuiPrivate)
        set(QT_NO_PRIVATE_MODULE_WARNING ON)  # test-only use; the Qt version is pinned per build
        find_package(Qt6 QUIET COMPONENTS GuiPrivate)
    endif()
    if(NOT TARGET Qt6::GuiPrivate)
        message(FATAL_ERROR "Qt6::GuiPrivate (private Qt GUI headers) is required by the accessibility tests")
    endif()
    target_link_libraries(test_accessible_alerts PRIVATE Qt6::GuiPrivate)
    target_link_libraries(test_ai_change_announcement PRIVATE Qt6::GuiPrivate)  # MG-2430
    target_link_libraries(test_layered_roll_accessibility PRIVATE Qt6::GuiPrivate)
    target_link_libraries(test_composer_accessibility_ext PRIVATE Qt6::GuiPrivate)  # MG-2522
    target_link_libraries(test_mg4443_actions_reach_the_model PRIVATE Qt6::GuiPrivate)  # MG-4443: a click as the desktop sends it
    target_link_libraries(test_ai_results_announced PRIVATE Qt6::GuiPrivate)  # MG-4866
    target_link_libraries(test_mg2587_a11y PRIVATE Qt6::GuiPrivate)  # MG-2587: announcements of the start screen
    # Studio-window tests run side by side (gate speed-up, 2026-12-20). MG-1197 had put them under one RESOURCE_LOCK,
    # qt-offscreen, so they ran one at a time: the offscreen platform is per process, but the programs shared one
    # settings store (QSettings() without a settings file: the registry under HKCU on Windows) and one set of
    # QStandardPaths test-mode folders. Each QtTest process now gets its own settings file and data folders
    # (QtTestIsolation in tests/support/mg_test_main.h), so that lock is gone. Later tests copied it from
    # their neighbours again; MG-5205 removed it from them. Only these still hold qt-offscreen: five
    # that start the studio program itself, each with a profile of its own (MG-5234) and kept apart as the careful choice
    # (studio.startup_workspace, studio.startup_own_profile, studio.mg4856_opening_is_safe, gui.studio_missing_runtime
    # and release.offline_pre_acceptance), and the two programs without a QtTest main
    # (test_dpi_scaling_ext, ux_baseline). governance.r8_serial_locks_b refuses the lock on any other test.
    # test_studio failed under parallel load and passed on the rerun (chore 2026-12-05), so an explicit wider bound for
    # its window starts under machine-wide load (other slots and gates).
    set_tests_properties(test_studio PROPERTIES TIMEOUT 900)

    # MG-521/523: real-port MIDI probe for the owner's virtual-port and physical-device runs (cmake/owner). CTest
    # runs only the MOCK loopback self-check (comparison logic) and the API enumeration; neither is device evidence.
    mg_test_program(mg_qt_tests midi_roundtrip_probe tools/midi_roundtrip_probe.cpp)
    target_link_libraries(midi_roundtrip_probe PRIVATE mg_qtsupport mg_core Qt6::Core)
    mg_apply_flags(midi_roundtrip_probe)
    add_test(NAME midi.roundtrip_probe_self_check COMMAND mg_qt_tests midi_roundtrip_probe --self-check)
    add_test(NAME midi.roundtrip_probe_self_check_drop COMMAND mg_qt_tests midi_roundtrip_probe --self-check-drop)
    add_test(NAME midi.roundtrip_probe_list COMMAND mg_qt_tests midi_roundtrip_probe --list)
    set_tests_properties(midi.roundtrip_probe_self_check midi.roundtrip_probe_self_check_drop midi.roundtrip_probe_list PROPERTIES
        PASS_REGULAR_EXPRESSION "midi_roundtrip_probe: done"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-526: the audio integration gate starts studio windows (transport, mock MIDI devices, guided export).
    set_tests_properties(test_audio_integration PROPERTIES TIMEOUT 600)
    # MG-531: arrangement timeline views and the overlay panel over an on-disk workspace (one window activates focus).
    set_tests_properties(test_accessible_arrangement PROPERTIES TIMEOUT 180)
    # MG-533: studio windows switch themes and audit the live palette.
    set_tests_properties(test_contrast_audit PROPERTIES TIMEOUT 180)
    # MG-534: the DPI suite runs once per display scale (toolkit scale factor on the offscreen platform); the glob's
    # plain registration is the 100% run.
    set_tests_properties(test_dpi_scaling PROPERTIES TIMEOUT 300 ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:1")
    foreach(_scale "125;1.25" "150;1.5" "200;2")
        list(GET _scale 0 _pct)
        list(GET _scale 1 _factor)
        add_test(NAME test_dpi_scaling_${_pct} COMMAND mg_studio_tests test_dpi_scaling)
        set_tests_properties(test_dpi_scaling_${_pct} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
            ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:${_factor}")
    endforeach()

    # MG-527: builds and activates the studio window and drives menus with key events; must not share focus with others.
    set_tests_properties(test_keyboard_action_map PROPERTIES TIMEOUT 120)
    # MG-528: activates the studio window and its dialogs and drives Tab/F6 through every control.
    set_tests_properties(test_focus_traversal PROPERTIES TIMEOUT 180)
    # MG-529: builds the studio window and its dialogs and scans every widget's accessible name.
    set_tests_properties(test_accessible_naming PROPERTIES TIMEOUT 180)
    # Host-independent system preferences: builds studio windows and changes the application font.
    set_tests_properties(test_system_prefs PROPERTIES TIMEOUT 120)
    # MG-535: starts the studio window and changes the application font (text size).
    set_tests_properties(test_text_scale PROPERTIES TIMEOUT 180)
    # MG-536: starts studio windows and changes application-wide widget effects.
    set_tests_properties(test_reduced_motion PROPERTIES TIMEOUT 180)
    # MG-537: starts studio windows (real workspace, offline composer session) and installs an accessibility handler.
    set_tests_properties(test_accessible_alerts PROPERTIES TIMEOUT 300)
    # MG-538: starts studio windows and installs a Qt translator (application-wide).
    set_tests_properties(test_shortcut_help PROPERTIES TIMEOUT 180)
    # MG-387: the history search test starts the studio window (Edit > Search history).
    set_tests_properties(test_studio_history_search PROPERTIES TIMEOUT 180)
    # MG-388: the promotion test starts the studio window (Edit > Promote candidate).
    set_tests_properties(test_studio_promotion PROPERTIES TIMEOUT 180)
    # MG-389: the storage test starts the studio window (Tools > Storage and cleanup).
    set_tests_properties(test_studio_storage PROPERTIES TIMEOUT 180)
    # MG-539: activates studio windows and drives the first-song journey with key events only.
    set_tests_properties(test_first_run_accessibility PROPERTIES TIMEOUT 300)
    # MG-540: builds both shells and compares the review document's expected announcements with the live studio.
    set_tests_properties(test_accessibility_review PROPERTIES TIMEOUT 180)
    # MG-541: activates both shells and drives Tab, Shift+Tab and Space through every control.
    set_tests_properties(test_accessibility_gate PROPERTIES TIMEOUT 600)
    # MG-608: the AI-first plan accessibility gate over every new or moved the AI-first plan surface (MOCK providers; offscreen).
    set_tests_properties(test_round4_accessibility_gate PROPERTIES TIMEOUT 600)
    # MG-2787: scans every dock panel and the accessibility tree of every page in both levels.
    set_tests_properties(test_accessibility_gate_ext PROPERTIES TIMEOUT 900)
    target_compile_definitions(test_accessibility_review PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
    # MG-568: drives the W7 keyboard-only journey in both shells and compares failures with the document's register.
    set_tests_properties(test_keyboard_journey PROPERTIES TIMEOUT 400)
    target_compile_definitions(test_keyboard_journey PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
    # MG-1074: drives the first-song path (describe, create, Export MIDI) with key events only; compares the page and
    # menu routes and checks the Professional surface against the recorded before-list.
    set_tests_properties(test_first_song_task_path PROPERTIES TIMEOUT 300)
    target_compile_definitions(test_first_song_task_path PRIVATE MG_MG1074_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/r8/mg1074")
    # MG-1075: imports an owned synthetic hook, locks it, adds bass and drums, accepts, undoes; stale accept refused.
    set_tests_properties(test_develop_idea_task_path PROPERTIES TIMEOUT 300)
    # MG-1076: keyboard journeys of the G17 paths, focus recovery cases and 1280x720 layout cells at 100/150/200% text.
    set_tests_properties(test_access_task_paths PROPERTIES TIMEOUT 600)
    # MG-1077: recovery messages for brief refusals and export faults (four routes x four faults), one catalogue.
    set_tests_properties(test_recovery_messages PROPERTIES TIMEOUT 300)

    # MG-492: transcript controls dialog over a real SQLite workspace (tests/gui glob adds the target).
    target_link_libraries(test_transcript_controls PRIVATE mg_workspace_qt Qt6::Sql)

    # MG-418: the layered roll navigation test again at emulated Qt display scale factors 1.25, 1.5 and 2.
    foreach(_mg_scale IN ITEMS "125=1.25" "150=1.5" "200=2")
        string(REPLACE "=" ";" _mg_pair "${_mg_scale}")
        list(GET _mg_pair 0 _mg_tag)
        list(GET _mg_pair 1 _mg_factor)
        add_test(NAME test_layered_roll_navigation_scale${_mg_tag} COMMAND mg_studio_tests test_layered_roll_navigation)
        set_tests_properties(test_layered_roll_navigation_scale${_mg_tag} PROPERTIES ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_SCALE_FACTOR=${_mg_factor}")
    endforeach()

    # MG-296: test-only stand-ins for libprojectM, loaded through the real runtime loader (never reported as projectM).
    if(WIN32)
        add_library(projectm_stub SHARED stubs/projectm_stub.cpp)
        add_library(projectm_stub_incomplete SHARED stubs/projectm_stub.cpp)
        target_compile_definitions(projectm_stub_incomplete PRIVATE MG_STUB_INCOMPLETE)
        mg_apply_flags(projectm_stub)
        mg_apply_flags(projectm_stub_incomplete)
        target_compile_definitions(test_projectm_loader PRIVATE MG_PROJECTM_STUB="$<TARGET_FILE:projectm_stub>"
            MG_PROJECTM_STUB_INCOMPLETE="$<TARGET_FILE:projectm_stub_incomplete>")
        add_dependencies(test_projectm_loader projectm_stub projectm_stub_incomplete)
        # Must never block on UI: the loader validates files and suppresses system error dialogs.
        set_tests_properties(test_projectm_loader PROPERTIES TIMEOUT 60)
    endif()
    set(_mg_qt_env "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME visualhost.probe_refuses_relative COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis_visualhost>"
             "-DARGS=probe|--projectm|projectM-4.dll" "-DEXPECT=2" "-DREGEX=absolute" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
    set_tests_properties(visualhost.probe_refuses_relative PROPERTIES ENVIRONMENT "${_mg_qt_env}")
    # The projectM stand-in is built on Windows only (above), so this test is registered only where it exists
    # (first linux-ci run, 2026-12-07: "No target projectm_stub" at generate time).
    if(TARGET projectm_stub)
        add_test(NAME visualhost.render_missing_package COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis_visualhost>"
                 "-DARGS=render|--projectm|$<TARGET_FILE:projectm_stub>|--package|${CMAKE_CURRENT_BINARY_DIR}/no-such-package|--report|${CMAKE_CURRENT_BINARY_DIR}/never-report.json"
                 "-DEXPECT=4" "-DABSENT=${CMAKE_CURRENT_BINARY_DIR}/never-report.json" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
        set_tests_properties(visualhost.render_missing_package PROPERTIES ENVIRONMENT "${_mg_qt_env}")
    endif()

    # MG-296 / MG-130 observed real projectM integration: opt-in only. Registered when the owner points
    # MIDIGENESIS_PROJECTM_LIBRARY at a locally installed libprojectM (never downloaded or shipped by MidiGenesis).
    set(MIDIGENESIS_PROJECTM_LIBRARY "" CACHE FILEPATH "Absolute path of a user-installed libprojectM 4.x (opt-in real-projectm tests)")
    set(MIDIGENESIS_PROJECTM_PRESETS "" CACHE PATH "Optional directory of .milk presets for the real-projectm test")
    if(MIDIGENESIS_PROJECTM_LIBRARY)
        set(_mg_real_work "${CMAKE_CURRENT_BINARY_DIR}/real_projectm")
        add_test(NAME real_projectm.package COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${_mg_real_work}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/av_package_test.cmake")
        set_tests_properties(real_projectm.package PROPERTIES LABELS real-projectm FIXTURES_SETUP real_projectm_pkg)
        set(_mg_real_args render --projectm "${MIDIGENESIS_PROJECTM_LIBRARY}" --package "${_mg_real_work}/pkg"
            --frames 100000 --sample-every 30 --report "${_mg_real_work}/projectm_run_report.json")
        if(MIDIGENESIS_PROJECTM_PRESETS)
            list(APPEND _mg_real_args --preset-dir "${MIDIGENESIS_PROJECTM_PRESETS}")
        endif()
        # Kept RUN_SERIAL: it renders 100,000 frames through the person's own libprojectM and graphics driver within a
        # 600 s limit, which other tests beside it would slow down. Opt-in only: gates and CI never register it.
        add_test(NAME real_projectm.render COMMAND midigenesis_visualhost ${_mg_real_args})
        set_tests_properties(real_projectm.render PROPERTIES LABELS real-projectm FIXTURES_REQUIRED real_projectm_pkg
            TIMEOUT 600 RUN_SERIAL TRUE ENVIRONMENT "${_mg_qt_env}"
            PASS_REGULAR_EXPRESSION "render ok: frames=[0-9]+ ")
    endif()

    # MG-302: baseline UX inventory. ux_inventory enumerates the live studio window offscreen (never shown, no
    # network, temporary settings); `mg_repo_check ux-inventory` (through tests/repo_check/r6-268/ux_inventory_driver.cmake)
    # regenerates tools/repo_check/data/ux/inventory.* and fails on drift.
    mg_test_program(mg_studio_tests ux_inventory tools/ux_inventory.cpp)
    target_link_libraries(ux_inventory PRIVATE mg_gui Qt6::Widgets Qt6::Network)
    set_target_properties(ux_inventory PROPERTIES AUTOMOC ON)
    mg_apply_flags(ux_inventory)
    # MG-302/MG-431: native on-screen screenshot inventory tool (shows real windows; run by a person on purpose through
    # tests/repo_check/r6-271/screenshot_driver.cmake -DMODE=capture, never as a CTest).
    mg_test_program(mg_studio_tests screenshot_inventory tools/screenshot_inventory.cpp)
    target_link_libraries(screenshot_inventory PRIVATE mg_gui Qt6::Widgets Qt6::Network)
    set_target_properties(screenshot_inventory PROPERTIES AUTOMOC ON)
    mg_apply_flags(screenshot_inventory)
    # governance.screenshot_inventory(_selftest) and ux.screenshot_inventory_plan: mg_repo_check screenshot-inventory,
    # tests/repo_check/batches/r6-271.cmake (MG-847).
    # ux.inventory_drift and ux.inventory_negative: tests/repo_check/batches/r6-268.cmake (MG-844).

    # MG-314: usability baseline (automated measurement, not user research). ux_baseline replays the MG-303 journeys on
    # the real studio window offscreen with QTest input; mg_repo_check ux-baseline (MG-845) checks counts against the
    # committed tools/repo_check/data/ux/usability-baseline.json (timings only against ceilings). RESOURCE_LOCK qt-offscreen, also for
    # ux.studio2_first_song below: ux_baseline has no QtTest main, so its data folders are not its own (MG-5205).
    # Kept RUN_SERIAL as well: the check fails when one plan run takes over 30 s or the whole check over 120 s
    # (tools/repo_check/checks/ux_baseline.cpp), and other tests running beside it slow its studio windows down.
    mg_test_program(mg_studio_tests ux_baseline tools/ux_baseline.cpp)
    target_link_libraries(ux_baseline PRIVATE mg_gui Qt6::Widgets Qt6::Network Qt6::Test)
    set_target_properties(ux_baseline PROPERTIES AUTOMOC ON)
    mg_apply_flags(ux_baseline)
    include("${PROJECT_SOURCE_DIR}/cmake/MidiGenesisRepoToolCheck.cmake")
    mg_add_repo_tool_check(NAME ux.usability_baseline CHECK ux-baseline
        TOOL $<TARGET_FILE:mg_studio_tests> TOOL_ARGS ux_baseline --plan "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/workbench/plan.mgl" --runs 3
        ARGS check --runs 3
        PASS_REGULAR_EXPRESSION "usability baseline: 12 plans, 5 probes, 3 runs, 0 defects" TIMEOUT 300)
    set_tests_properties(ux.usability_baseline PROPERTIES RUN_SERIAL ON RESOURCE_LOCK qt-offscreen ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-394: Studio 2.0 first-song journey (Simple mode) after project setup, <= 3 primary actions, 3 stable runs.
    # Separate tool mode so the committed classic baseline above is unchanged. Automated measurement, not user research.
    add_test(NAME ux.studio2_first_song COMMAND mg_studio_tests ux_baseline --plan "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/workbench/plan.mgl"
             --runs 3 --shell studio2)
    set_tests_properties(ux.studio2_first_song PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 300
        PASS_REGULAR_EXPRESSION "first song \\(studio2 simple\\): primary=[0-3] outcome=completed runs=3 stable=yes" ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-5234: every start of the real program has a profile of its own, never the person's settings, songs and keys
    # (build.studio_own_profile looks for one that has not).
    set(_mg_studio_profiles "${CMAKE_BINARY_DIR}/studio_profiles")
    add_test(NAME studio.startup COMMAND midigenesis_studio --smoke-test --profile "${_mg_studio_profiles}/startup")
    set_tests_properties(studio.startup PROPERTIES TIMEOUT 60 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-406: the default shell is Studio 2.0; the classic studio still starts behind --shell=classic.
    add_test(NAME studio.startup_classic COMMAND midigenesis_studio --smoke-test --shell=classic --profile "${_mg_studio_profiles}/startup_classic")
    set_tests_properties(studio.startup_classic PROPERTIES TIMEOUT 60 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # An unknown shell name starts the default shell (with a status message) instead of failing.
    add_test(NAME studio.startup_unknown_shell COMMAND midigenesis_studio --smoke-test --shell=unknown --profile "${_mg_studio_profiles}/startup_unknown_shell")
    set_tests_properties(studio.startup_unknown_shell PROPERTIES TIMEOUT 60 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4856: the real program never makes a song in a folder it was asked to open. RESOURCE_LOCK
    # qt-offscreen keeps it apart from the other starts of the real program (MG-5205).
    add_test(NAME studio.mg4856_opening_is_safe COMMAND ${CMAKE_COMMAND} "-DSTUDIO=$<TARGET_FILE:midigenesis_studio>"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4856_studio" -P "${CMAKE_CURRENT_SOURCE_DIR}/qt/studio_opening_is_safe.cmake")
    set_tests_properties(studio.mg4856_opening_is_safe PROPERTIES TIMEOUT 240 RESOURCE_LOCK qt-offscreen ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3531 (W7-60): the studio program opens an existing song workspace made by midigenesis_ws, shows the window on
    # that song, exits normally and releases the workspace (lock description "released", then a write by the command
    # line). Judged by its exit code; the planted held description is refused inside the script. It keeps RESOURCE_LOCK
    # qt-offscreen beside the other starts of the real program; its profile is in its work folder (MG-5234).
    if(TARGET midigenesis_ws)
        add_test(NAME studio.startup_workspace COMMAND ${CMAKE_COMMAND} "-DSTUDIO=$<TARGET_FILE:midigenesis_studio>"
            "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_startup_workspace"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/qt/studio_startup_workspace.cmake")
        set_tests_properties(studio.startup_workspace PROPERTIES TIMEOUT 120 RESOURCE_LOCK qt-offscreen ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()

    # MG-319 governance.workspace_schema_oracle; MG-967 (the platform plan HA, decision D1): converted from Python's sqlite3 to
    # Qt's SQLite engine with hand-written SQL and constants (moved here from tests/governance/CMakeLists.txt, whose
    # Python block it left; the core build has no Qt and does not register it).
    if(TARGET Qt6::Sql)
        mg_r7_converted_test(
            NAME governance.workspace_schema_oracle
            PROGRAM workspace_schema_oracle RUNNER mg_qt_tests
            SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_schema.cpp"
            SUBJECT_HEADERS midigenesis/workspace/schema.h midigenesis/workspace_qt/sqlite_store.h
            SUBJECT_LIBS mg_workspace_qt mg_core
            ALLOW_INCLUDES QByteArray QCoreApplication QSqlDatabase QSqlError QSqlQuery QSqlRecord QString QVariant
            ALLOW_LINKS Qt6::Core Qt6::Sql
            FIXTURES tests/fixtures/workspace/schema
            OLD_HARNESS tests/scripts/test_workspace_schema.py)
        add_test(NAME governance.workspace_schema_oracle COMMAND mg_qt_tests workspace_schema_oracle)
        set_tests_properties(governance.workspace_schema_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_schema_oracle: OK")
    endif()
    # MG-1077: the refused-redirect case runs a role task with the curated role tools on a real song (tests/qt glob adds it).
    if(TARGET test_cloud_regression)
        target_link_libraries(test_cloud_regression PRIVATE mg_mcp)
    endif()
    # A/B player acceptance tests (MG-1381, MG-1382, MG-1384, MG-1389): one ctest per QTest slot of the same program.
    foreach(_ab "alignment_mode_kept_on_return;alignmentModeKeptOnReturn" "keyboard_accept;keyboardAccept" "fair_pair;fairPairInPanel"
            "fair_pair_choices;fairPairChoices"
            "judge_and_render_labels;judgeAndRenderLabels")
        list(GET _ab 0 _ab_name)
        list(GET _ab 1 _ab_slot)
        add_test(NAME gui.ab_audition.${_ab_name} COMMAND mg_studio_tests test_ab_audition ${_ab_slot})
        set_tests_properties(gui.ab_audition.${_ab_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2787 (R8-514): the MG-541 gate extended to panel reading order (ac02), the UI Automation bridge rules (ac03) and
    # the refused-prompt recovery (ac04), each with a planted passed-state variant (ac01 is Qt-free, tests/accessibility_gate_ext.cmake).
    foreach(_ax "ac02;panelReadingOrder" "ac02_planted;panelReadingOrderPlanted" "ac03;uiaBridgeRules" "ac03_planted;uiaBridgeRulesPlanted"
            "ac04;promptRecovery" "ac04_planted;promptRecoveryPlanted")
        list(GET _ax 0 _ax_name)
        list(GET _ax 1 _ax_slot)
        add_test(NAME backlog.r8_514.${_ax_name} COMMAND mg_studio_tests test_accessibility_gate_ext ${_ax_slot})
        set_tests_properties(backlog.r8_514.${_ax_name} PROPERTIES TIMEOUT 600 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2430: an AI change is announced on the accessibility tree (planted: the MG-308 count-only wiring is caught).
    foreach(_ac "ac01;announced refusedAndManual restoredApproval" "ac01_planted;announcedPlanted")
        list(GET _ac 0 _ac_name)
        list(GET _ac 1 _ac_slots)
        separate_arguments(_ac_slots)
        add_test(NAME backlog.r8_157.${_ac_name} COMMAND mg_studio_tests test_ai_change_announcement ${_ac_slots})
        set_tests_properties(backlog.r8_157.${_ac_name} PROPERTIES TIMEOUT 600 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3928: roll edits refused inside a region lock in classic songs and song folders, lock named; planted.
    set_tests_properties(test_roll_region_lock PROPERTIES TIMEOUT 900)
    foreach(_rl "ac01;rollEditsHonourRegionLocksClassic" "ac02;rollEditsHonourRegionLocksSongFolder" "ac03_planted;rollEditsHonourRegionLocksPlanted")
        list(GET _rl 0 _rl_name)
        list(GET _rl 1 _rl_slot)
        add_test(NAME backlog.mg_3928.${_rl_name} COMMAND mg_studio_tests test_roll_region_lock ${_rl_slot})
        set_tests_properties(backlog.mg_3928.${_rl_name} PROPERTIES TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2557 (R8-284): contrast measured on what the studio draws (pages, focus and selection, tab bars, the AI composer
    # dock), each with a planted variant that MG-533's palette audit misses. The glob's plain registration runs every slot.
    set_tests_properties(test_drawn_contrast PROPERTIES TIMEOUT 900)
    foreach(_dc "ac01;paintedPages" "ac01_planted;paintedPagesPlanted" "ac02;focusSelectionReport" "ac02_planted;focusSelectionPlanted" "ac02_ring;focusRingHiddenFromAccessibility"
            "ac03;tabBarLabels" "ac03_planted;tabBarLabelsPlanted" "ac04;composerTabsApprovals" "ac04_planted;composerTabsUnmarkedPlanted"
            "ac05;composerTabsBrief" "ac05_planted;composerTabsFaintPlanted")
        list(GET _dc 0 _dc_name)
        list(GET _dc 1 _dc_slot)
        add_test(NAME backlog.r8_284.${_dc_name} COMMAND mg_studio_tests test_drawn_contrast ${_dc_slot})
        set_tests_properties(backlog.r8_284.${_dc_name} PROPERTIES TIMEOUT 600 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2557 fix (batch P, macOS 2026-12-22): the focus ring's handle lives as long as its connection; a window with a
    # focused child dialog is deleted while focus changes are sent; planted: the old handle, deleted on destroyed().
    set_tests_properties(test_focus_ring_teardown PROPERTIES TIMEOUT 600)
    foreach(_fr "ac06_teardown;ringSurvivesWindowTeardown" "ac06_teardown_planted;ringSurvivesWindowTeardownPlanted")
        list(GET _fr 0 _fr_name)
        list(GET _fr 1 _fr_slot)
        add_test(NAME backlog.r8_284.${_fr_name} COMMAND mg_studio_tests test_focus_ring_teardown ${_fr_slot})
        set_tests_properties(backlog.r8_284.${_fr_name} PROPERTIES TIMEOUT 600 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2522 (R8-249): MG-465's composer accessibility extended (region-lock words, announced roll and approval
    # refusals, narrow composer tab strip), planted variants against a reproduction of MG-465's behaviour.
    set_tests_properties(test_composer_accessibility_ext PROPERTIES TIMEOUT 900)
    foreach(_ca "ac01;lockStateNames" "ac01_planted;lockStateNamesPlanted" "ac02;refusalAnnounced" "ac02_planted;refusalAnnouncedPlanted"
            "ac03;approvalAndNarrowTabs" "ac03_planted;approvalAndNarrowTabsPlanted")
        list(GET _ca 0 _ca_name)
        list(GET _ca 1 _ca_slot)
        add_test(NAME backlog.r8_249.${_ca_name} COMMAND mg_studio_tests test_composer_accessibility_ext ${_ca_slot})
        set_tests_properties(backlog.r8_249.${_ca_name} PROPERTIES TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5334: a click with a locked track active names the lock and the step that unlocks it.
    add_test(NAME backlog.mg_5334.ac01_next_step COMMAND mg_studio_tests test_composer_accessibility_ext lockedTrackNextStep)
    set_tests_properties(backlog.mg_5334.ac01_next_step PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2382 (R8-109): MG-221's composer session extended (tools on/off compared on accepted events, the staged plan
    # through six panel contracts, staged changes pending after a cancel), planted variants.
    set_tests_properties(test_composer_session_ext PROPERTIES TIMEOUT 900)
    foreach(_cs "ac01;toolArmsCompared" "ac01_planted;toolArmsComparedPlanted" "ac02;stagedPlanContracts"
            "ac02_planted;stagedPlanContractsPlanted" "ac03;pendingAfterCancel" "ac03_planted;pendingAfterCancelPlanted")
        list(GET _cs 0 _cs_name)
        list(GET _cs 1 _cs_slot)
        add_test(NAME backlog.r8_109.${_cs_name} COMMAND mg_studio_tests test_composer_session_ext ${_cs_slot})
        set_tests_properties(backlog.r8_109.${_cs_name} PROPERTIES TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3309: a held Space never leaves a stuck note (focus loss, destroy, next press) on both keyboards; planted.
    set_tests_properties(test_held_space_stop PROPERTIES TIMEOUT 900)
    foreach(_hs "ac01;heldSpaceStops" "ac01_planted;heldSpaceStopsPlanted")
        list(GET _hs 0 _hs_name)
        list(GET _hs 1 _hs_slot)
        add_test(NAME backlog.mg_3309.${_hs_name} COMMAND mg_studio_tests test_held_space_stop ${_hs_slot})
        set_tests_properties(backlog.mg_3309.${_hs_name} PROPERTIES TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2558 (R8-285): MG-534's scaling suite extended (dense piano roll screen, names at every scale, boundary tie
    # rule at 125 %), planted variants once. The glob's plain registration runs every slot at 125 %.
    # RESOURCE_LOCK qt-offscreen: the program has its own main() without QtTestIsolation, so its data folders are shared (MG-5205).
    set_tests_properties(test_dpi_scaling_ext PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 900 ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:1.25")
    foreach(_ds "ac01;denseRollScreen;1;" "ac01_125;denseRollScreen;1.25;" "ac01_150;denseRollScreen;1.5;" "ac01_200;denseRollScreen;2;"
            "ac01_planted;denseRollScreenPlanted;1;" "ac02;namesAtScale;1;" "ac02_125;namesAtScale;1.25;" "ac02_150;namesAtScale;1.5;"
            "ac02_200;namesAtScale;2;" "ac02_planted;namesAtScalePlanted;1;" "ac03;boundaryClick;1.25;" "ac03_planted;boundaryClickPlanted;1.25;")
        list(GET _ds 0 _ds_name)
        list(GET _ds 1 _ds_slot)
        list(GET _ds 2 _ds_scale)
        add_test(NAME backlog.r8_285.${_ds_name} COMMAND mg_studio_tests test_dpi_scaling_ext ${_ds_slot})
        set_tests_properties(backlog.r8_285.${_ds_name} PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
            ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:${_ds_scale}")
    endforeach()
    # MG-3779: a located finding auditioned before and after its repair at its location (one ctest for the acceptance slot).
    add_test(NAME gui.critique.finding_audition_before_after COMMAND mg_studio_tests test_finding_audition beforeAfterAtLocation)
    set_tests_properties(gui.critique.finding_audition_before_after PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2243: the role findings show the support of each finding, and a whole-song finding keeps the view.
    foreach(_af "gui.agent_findings.support_column;showAndNavigate" "gui.agent_findings.whole_song_keeps_view;wholeSongKeepsView")
        list(GET _af 0 _af_name)
        list(GET _af 1 _af_slot)
        add_test(NAME ${_af_name} COMMAND mg_studio_tests test_agent_findings_panel ${_af_slot})
        set_tests_properties(${_af_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3794: the panel docked in the studio window, and kept on the song the studio shows (one ctest per acceptance slot).
    # MG-3113: Enter on a finding shows its bar in the roll; Alt+Left returns to the earlier view.
    # MG-4127: back from a finding the selected notes come back; the roll, the shared selection and the inspector agree.
    foreach(_fa "gui.finding_opens_in_roll;opensInRollAndReturns" "gui.critique.finding_audition_docked;docked" "gui.critique.finding_audition_refreshes_on_revision;refreshesOnRevision"
            "backlog.mg_4127.ac01_return_keeps_notes;returnKeepsNotes" "backlog.mg_4127.ac02_deleted_note_left_out;returnLeavesOutDeleted"
            "backlog.mg_4127.ac03_roll_and_inspector_agree;rollAndInspectorAgree" "backlog.mg_4127.us1_ac3_new_choice_kept;returnKeepsNewChoice"
            "backlog.mg_4127.edge3_two_findings_two_returns;twoFindingsTwoReturns" "backlog.mg_4127.edge4_deleted_track;returnWithoutDeletedTrack")
        list(GET _fa 0 _fa_name)
        list(GET _fa 1 _fa_slot)
        add_test(NAME ${_fa_name} COMMAND mg_studio_tests test_finding_audition ${_fa_slot})
        set_tests_properties(${_fa_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4145: the Kept candidates tab's Edit as child keeps a child that names its parent; locks and scope hold.
    foreach(_ec "backlog.mg_4145.ac01_studio_child;studioChild" "backlog.mg_4145.ac02_studio_locks_scope;studioLocksScope" "backlog.mg_4145.fr007_not_offered_legacy_read_only;notOfferedLegacyReadOnly"
            "backlog.mg_4145.us1_ac1_second_track_keys_and_clicks;secondTrackByKeysAndClicks")
        list(GET _ec 0 _ec_name)
        list(GET _ec 1 _ec_slot)
        add_test(NAME ${_ec_name} COMMAND mg_studio_tests test_candidate_edit_child ${_ec_slot})
        set_tests_properties(${_ec_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4428: an edited candidate of a model shows the person's and the model's notes apart (offscreen, stand-in model).
    foreach(_em "ac01_window_two_authors;windowEditHasTwoAuthors" "ac02_file_two_authors;fileEditHasTwoAuthors"
            "ac03_export_and_history_name_model;exportAndHistoryNameModel" "ac04_offline_variant_persons;offlineVariantStaysPersons"
            "fr007_redo_discard_keep_marks;redoAndDiscardKeepTheMarks")
        list(GET _em 0 _em_name)
        list(GET _em 1 _em_slot)
        add_test(NAME backlog.mg_4428.${_em_name} COMMAND mg_studio_tests test_mg4428_edited_candidate_marks ${_em_slot})
        set_tests_properties(backlog.mg_4428.${_em_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4114: the studio window's song open names the damaged version, its date, name and part.
    add_test(NAME backlog.mg_4114.ac01_studio_window COMMAND mg_studio_tests test_damage_names_version windowNamesVersion)
    set_tests_properties(backlog.mg_4114.ac01_studio_window PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4050: the window's own check of a song whose history can't be read at all.
    add_test(NAME backlog.mg_4050.window_history_unreadable COMMAND mg_studio_tests test_damage_names_version windowNamesUnreadableHistory)
    set_tests_properties(backlog.mg_4050.window_history_unreadable PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2524 user path (group 14 part 2): the studio window's Task cards tab shows a damaged result on its own card.
    add_test(NAME gui.mg2524.window_unreadable_card COMMAND mg_studio_tests test_g14_task_cards_window damagedResultStaysOnItsCard)
    set_tests_properties(gui.mg2524.window_unreadable_card PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4186: the Kept candidates tab names a damaged kept candidate; the others stay usable.
    foreach(_dc "backlog.mg_4186.ac01_tab_names_damaged;tabNamesDamaged" "backlog.mg_4186.ac02_damaged_not_applied;damagedNotApplied")
        list(GET _dc 0 _dc_name)
        list(GET _dc 1 _dc_slot)
        add_test(NAME ${_dc_name} COMMAND mg_studio_tests test_damaged_candidate ${_dc_slot})
        set_tests_properties(${_dc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4128: opening or importing a song names its recorded provider when it is not set up here.
    foreach(_sp "backlog.mg_4128.ac01_studio_open_names_provider;opensAndNamesProvider" "backlog.mg_4128.ac02_import_names_provider;importNamesProvider"
            "backlog.mg_4128.ac04_damaged_choice_opens;damagedChoiceOpens" "backlog.mg_4128.fr009_one_song_per_window;oneSongPerWindow"
            "backlog.mg_4128.ac04_damaged_choice_imported;damagedChoiceImported" "backlog.mg_4128.fr001_draft_names_provider;namesProviderOnADraft")
        list(GET _sp 0 _sp_name)
        list(GET _sp 1 _sp_slot)
        add_test(NAME ${_sp_name} COMMAND mg_studio_tests test_song_provider_notice ${_sp_slot})
        set_tests_properties(${_sp_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-3808: the page Originality in the studio window, and the screen file of the window's bundle export.
    foreach(_op "backlog.r8_360.ac10_studio_reference_picker;referencePicker" "backlog.r8_360.ac11_studio_export_screen_file;exportScreenFile"
            "backlog.mg5009.window_not_compared;notCompared" "backlog.mg4007.window_export_mode;exportMode")  # MG-5009, MG-4007
        list(GET _op 0 _op_name)
        list(GET _op 1 _op_slot)
        add_test(NAME ${_op_name} COMMAND mg_studio_tests test_originality_panel ${_op_slot})
        set_tests_properties(${_op_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4067: a complete Claude Code reply is kept when the program does not end by itself (the studio route with the fake
    # claude only, never the real program).
    foreach(_kr "backlog.mg4067.ac01_complete_reply_kept;completeReplyKept"
                "backlog.mg4067.ac01_complete_reply_kept_at_wall_limit;completeReplyKeptAtWallLimit"
                "backlog.mg4067.ac02_cancel_keeps_unused;cancelKeepsUnused"
                "backlog.mg4067.ac03_cut_off_saves_stream;cutOffSavesStream")
        list(GET _kr 0 _kr_name)
        list(GET _kr 1 _kr_slot)
        add_test(NAME ${_kr_name} COMMAND mg_qt_tests test_claude_cli_mg4067_reply_kept ${_kr_slot})
        set_tests_properties(${_kr_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4999 (ruling 359): the studio's Claude Code idle limit equals its wall limit; a silent healthy call is not stopped,
    # and the send window says each long silence (the fake claude only, never the real program).
    foreach(_iw "backlog.mg4999.ac01_limits_equal;mg_qt_tests;test_claude_cli_mg4999_idle_wall;limitsEqual"
                "backlog.mg4999.ac01_silent_reply_kept;mg_qt_tests;test_claude_cli_mg4999_idle_wall;silentReplyKept"
                "backlog.mg4999.ac01_wall_stop_once;mg_qt_tests;test_claude_cli_mg4999_idle_wall;wallStopOnce"
                "backlog.mg4999.ac02_each_silence_said;mg_studio_tests;test_cli_send_preview;eachLongSilenceIsSaid"
                "backlog.mg4999.ac02_no_silence_no_sentence;mg_studio_tests;test_cli_send_preview;noSilenceNoSentence"
                "backlog.mg4999.ac02_silence_after_end;mg_studio_tests;test_cli_send_preview;silenceAfterTheEndIsDropped")
        list(GET _iw 0 _iw_name)
        list(GET _iw 1 _iw_runner)
        list(GET _iw 2 _iw_test)
        list(GET _iw 3 _iw_slot)
        add_test(NAME ${_iw_name} COMMAND ${_iw_runner} ${_iw_test} ${_iw_slot})
        set_tests_properties(${_iw_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4151: the Develop idea panel answers a motif as a pending proposal with its relation report, and refuses empty
    # source bars and locked answer bars with the reason (tests/gui/test_mg4151_motif_answer_window.cpp, offscreen).
    set_tests_properties(test_mg4151_motif_answer_window PROPERTIES TIMEOUT 300)
    # MG-5266: an extension's proposal and a motif's answer are made on the song with the edit that still waits to be stored
    # (tests/gui/test_mg5266_waiting_edit_proposals.cpp, offscreen).
    set_tests_properties(test_mg5266_waiting_edit_proposals PROPERTIES TIMEOUT 300)
    # MG-4048: Vary with AI keeps the answers already paid for (tests/gui/test_mg4048_vary_keeps_paid.cpp, offscreen,
    # MOCK models list and MOCK Claude adapter behind the real chain; no network).
    add_test(NAME backlog.mg4048.ac01_vary_keeps_paid_studio COMMAND mg_studio_tests test_mg4048_vary_keeps_paid)
    set_tests_properties(backlog.mg4048.ac01_vary_keeps_paid_studio PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4314: a text for an AI goes out whole or is refused before the send: the real chain over stand-in servers
    # (tests/qt/test_mg4314_never_cut.cpp) and the studio offscreen (tests/gui/test_mg4314_never_cut_studio.cpp, MOCK only).
    foreach(_nc IN ITEMS "ac01_chain_whole|mg_qt_tests|test_mg4314_never_cut|wholeTextArrives"
                         "ac02_chain_refused|mg_qt_tests|test_mg4314_never_cut|tooLongIsRefusedBeforeAnyConnection"
                         "ac02_claude_code_refused|mg_qt_tests|test_mg4314_never_cut|claudeCodeRouteRefusesToo"
                         "ac03_preview_says_refused|mg_qt_tests|test_mg4314_never_cut|previewSaysThatItWouldBeRefused"
                         "ac03_compose_note|mg_qt_tests|test_mg4314_never_cut|composeNoteSaysWhy"
                         "ac03_studio_ai_verb|mg_studio_tests|test_mg4314_never_cut_studio|aiVerbSaysWhy"
                         "ac03_studio_compose_with_ai|mg_studio_tests|test_mg4314_never_cut_studio|composeWithAiSaysWhy"
                         "ac01_every_route_entry|mg_qt_tests|test_mg4314_never_cut|everyRouteEntry"
                         "ac01_studio_regenerate|mg_studio_tests|test_mg4314_never_cut_studio|regenerateSendsWholeAndSaysWhy"
                         "ac01_studio_vary|mg_studio_tests|test_mg4314_never_cut_studio|varySendsWholeAndSaysWhy"
                         "ac01_studio_revise|mg_studio_tests|test_mg4314_never_cut_studio|reviseSendsWholeAndSaysWhy")
        string(REPLACE "|" ";" _nc "${_nc}")
        list(GET _nc 0 _nc_name)
        list(GET _nc 1 _nc_runner)
        list(GET _nc 2 _nc_program)
        list(GET _nc 3 _nc_slot)
        add_test(NAME backlog.mg_4314.${_nc_name} COMMAND ${_nc_runner} ${_nc_program} ${_nc_slot})
        set_tests_properties(backlog.mg_4314.${_nc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4048 / MG-4131: an AI verb reply that is cut off or refused by the response checks is not used, says why and
    # records the served model (tests/gui/test_mg4048_verb_reply_refused.cpp, offscreen, scripted MOCK Claude behind the
    # real chain; no network).
    foreach(_vr "backlog.mg4048.ac02_verb_cut_off_not_used;cutOffReplyNotUsed" "backlog.mg4048.ac03_verb_chain_refused_kept;chainRefusedReplyKept")
        list(GET _vr 0 _vr_name)
        list(GET _vr 1 _vr_slot)
        add_test(NAME ${_vr_name} COMMAND mg_studio_tests test_mg4048_verb_reply_refused ${_vr_slot})
        set_tests_properties(${_vr_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4131: answers in the song's own tuning are kept, and a refused one says why and is found again
    # (tests/gui/test_mg4131_tuned_answers.cpp, offscreen, MOCK models list and MOCK adapter behind the real chain; no network).
    foreach(_tu "ac01_studio_tuned_notes_accepted;tunedNotesAccepted" "ac05_studio_refused_answer_kept;refusedAnswerKept"
                "ac05_studio_refused_revision;refusedRevision")
        list(GET _tu 0 _tu_name)
        list(GET _tu 1 _tu_slot)
        add_test(NAME backlog.mg_4131.${_tu_name} COMMAND mg_studio_tests test_mg4131_tuned_answers ${_tu_slot})
        set_tests_properties(backlog.mg_4131.${_tu_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4148: "lower" on a violin gives notes a violin can play, and a refused preview says why in the status line
    # (tests/gui/test_mg4148_steering_range.cpp, offscreen, offline engine only).
    foreach(_sr "ac01_studio_violin_lower;violinLower" "ac02_studio_refused_says_why;refusedSaysWhy")
        list(GET _sr 0 _sr_name)
        list(GET _sr 1 _sr_slot)
        add_test(NAME backlog.mg_4148.${_sr_name} COMMAND mg_studio_tests test_mg4148_steering_range ${_sr_slot})
        set_tests_properties(backlog.mg_4148.${_sr_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4079: an AI action works on the bars or notes that were chosen last (tests/gui/test_mg4079_action_range.cpp,
    # offscreen, stand-in model as a function; no network).
    foreach(_ar "ac01_bars_after_a_note;barsAfterANote" "ac01_note_after_bars;noteAfterBars" "ac01_open_window_keeps_its_bars;openWindowKeepsItsBars"
                "ac01_section_brings_its_tracks;sectionBringsItsTracks" "ac01_locked_choice_stops;lockedChoiceStops"
                "ac01_clicks_in_the_roll;clicksInTheRoll")
        list(GET _ar 0 _ar_name)
        list(GET _ar 1 _ar_slot)
        add_test(NAME backlog.mg4079.${_ar_name} COMMAND mg_studio_tests test_mg4079_action_range ${_ar_slot})
        set_tests_properties(backlog.mg4079.${_ar_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4165: Vary, Regenerate and Revise use a connected local model (tests/gui/test_mg4165_local_context_actions.cpp,
    # offscreen, MOCK loopback model list and MOCK adapters behind the real chain; no network).
    foreach(_lc "backlog.mg4165.probe_local_binding;probeLocalBinding" "backlog.mg4165.ac01_local_route_offered;localRouteOffered"
                "backlog.mg4165.ac02_no_paid_route;noPaidRoute" "backlog.mg4165.ac03_reason_shown;reasonShown"
                "backlog.mg4165.ac04_local_only;localOnly")
        list(GET _lc 0 _lc_name)
        list(GET _lc 1 _lc_slot)
        add_test(NAME ${_lc_name} COMMAND mg_studio_tests test_mg4165_local_context_actions ${_lc_slot})
        set_tests_properties(${_lc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4051: a failed Compose plan on each route is announced (tests/gui/test_mg4051_compose_fallback_announced.cpp,
    # offscreen, MOCK adapter behind the real chain; no network).
    foreach(_fb "backlog.mg4051.ac01_claude_failure_announced;claudeFailureAnnounced"
                "backlog.mg4051.ac01_local_failure_announced;localFailureAnnounced"
                "backlog.mg4051.ac01_claude_not_a_plan_announced;claudeNotAPlanAnnounced"
                "backlog.mg4051.ac01_claude_refused_locally_not_counted;claudeRefusedLocallyNotCounted"
                "backlog.mg4051.ac01_local_refused_locally_not_counted;localRefusedLocallyNotCounted"
                "backlog.mg4051.ac02_no_notice_on_success;noNoticeOnSuccess")
        list(GET _fb 0 _fb_name)
        list(GET _fb 1 _fb_slot)
        add_test(NAME ${_fb_name} COMMAND mg_studio_tests test_mg4051_compose_fallback_announced ${_fb_slot})
        set_tests_properties(${_fb_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1362: the parameters screen labels unstated limits assumed and shows the model's retirement date
    # (tests/gui/test_provider_parameters_panel.cpp, offscreen, planted model lists; no network).
    foreach(_ret "backlog.cap_0076.ac01_mark_model_limit_assumed_unknown_fam;assumedLimitsLabelled"
                 "backlog.cap_0076.ac02_show_model_retirement_date_provider_;retirementDateShownAndChanged")
        list(GET _ret 0 _ret_name)
        list(GET _ret 1 _ret_slot)
        add_test(NAME ${_ret_name} COMMAND mg_studio_tests test_provider_parameters_panel ${_ret_slot})
        set_tests_properties(${_ret_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4280: Generate > Compose keeps the Provider studio limits and enters each request in the song's cost record
    # (tests/gui/test_mg4280_compose_limits.cpp, offscreen, MOCK adapter behind the real chain; no network).
    foreach(_cl "token_limit;tokenLimit" "cost_limit;costLimit" "cost_limit_without_price;costLimitWithoutPrice" "token_limit_without_workspace;tokenLimitWithoutWorkspace"
                "request_limit_over_two_composes;requestLimitOverTwoComposes" "request_limit_stops_repair;requestLimitStopsRepair"
                "cancelled_wait_sends_nothing;cancelledWaitSendsNothing" "no_limit_sends_both;noLimitSendsBoth"
                "record_before_and_after;recordBeforeAndAfter" "record_unwritable_sends_nothing;recordUnwritableSendsNothing")
        list(GET _cl 0 _cl_name)
        list(GET _cl 1 _cl_slot)
        add_test(NAME backlog.mg_4280.${_cl_name} COMMAND mg_studio_tests test_mg4280_compose_limits ${_cl_slot})
        set_tests_properties(backlog.mg_4280.${_cl_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4280_compose_limits)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4280_compose_limits PROPERTIES TIMEOUT 900)
    endif()
    # MG-5240: a request that failed at the service counts against the window's cost limit, a refused one doesn't
    # (tests/gui/test_mg5240_failed_request_counts.cpp, offscreen, MOCK adapter behind the real chain; no network).
    foreach(_fc "overloaded_counts;overloadedCounts" "rate_limit_is_free;rateLimitIsFree")
        list(GET _fc 0 _fc_name)
        list(GET _fc 1 _fc_slot)
        add_test(NAME backlog.mg_5240.${_fc_name} COMMAND mg_studio_tests test_mg5240_failed_request_counts ${_fc_slot})
        set_tests_properties(backlog.mg_5240.${_fc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg5240_failed_request_counts)
        set_tests_properties(test_mg5240_failed_request_counts PROPERTIES TIMEOUT 300)
    endif()
    # MG-4802: every answer of the paid Compose is stored before it is used, and its song is made later without a request
    # (tests/gui/test_mg4802_paid_plan_kept.cpp, offscreen, MOCK adapter behind the real chain; no network).
    foreach(_kp "kept_before_the_check;keptBeforeTheCheck" "late_cancel_keeps_the_plan;lateCancelKeepsThePlan" "killed_studio_names_the_plan;killedStudioNamesThePlan"
                "failed_compose_keeps_the_plan;failedComposeKeepsThePlan" "lock_in_the_classic_window;lockInTheClassicWindow"
                "unwritable_folder_sends_nothing;unwritableFolderSendsNothing" "denied_answer_not_on_disk;deniedAnswerNotOnDisk" "success_is_quiet;successIsQuiet"
                "write_fails_later;writeFailsLater" "closing_asks_about_the_answer;closingAsksAboutTheAnswer" "earlier_answer_stays_named;earlierAnswerStaysNamed"
                "compatible_elsewhere_sends_nothing;compatibleElsewhereSendsNothing" "unreadable_file_is_listed;unreadableFileIsListed"
                "deleted_plan_is_gone;deletedPlanIsGone")
        list(GET _kp 0 _kp_name)
        list(GET _kp 1 _kp_slot)
        add_test(NAME backlog.mg_4802.${_kp_name} COMMAND mg_studio_tests test_mg4802_paid_plan_kept ${_kp_slot})
        set_tests_properties(backlog.mg_4802.${_kp_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4843: a composed song takes only the place of the song it was made for (tests/gui/test_mg4843_song_for_its_song.cpp, offscreen).
    foreach(_cs "another_folder;anotherFolder" "another_project;anotherProject" "new_song;newSong" "another_branch;anotherBranch"
                "an_edit;anEdit" "unchanged_song;unchangedSong" "classic_layout;classicLayout" "same_song_opened_again;sameSongOpenedAgain"
                "undo_to_before_the_restart;undoToAVersionFromBeforeTheRestart")
        list(GET _cs 0 _cs_name)
        list(GET _cs 1 _cs_slot)
        add_test(NAME backlog.mg_4843.${_cs_name} COMMAND mg_studio_tests test_mg4843_song_for_its_song ${_cs_slot})
        set_tests_properties(backlog.mg_4843.${_cs_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5098: region locks that cannot be read are not answered with "unlock it" (the same file, offscreen, MOCK).
    add_test(NAME backlog.mg_5098.compose_claude_and_local COMMAND mg_studio_tests test_mg4883_compose_asks_locks unreadableRegionLocks)
    set_tests_properties(backlog.mg_5098.compose_claude_and_local PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4806: a brief sent with "Ask AI for a plan" is in the prompt history (tests/gui/test_mg4806_ai_plan_in_history.cpp, offscreen, MOCK).
    foreach(_ph "listed_reused_deleted;listedReusedDeleted" "full_history_sends_nothing;fullHistorySendsNothing")
        list(GET _ph 0 _ph_name)
        list(GET _ph 1 _ph_slot)
        add_test(NAME backlog.mg_4806.${_ph_name} COMMAND mg_studio_tests test_mg4806_ai_plan_in_history ${_ph_slot})
        set_tests_properties(backlog.mg_4806.${_ph_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4969: the answer of another model than the pinned one is kept, not used (offscreen, MOCK providers).
    foreach(_om "other_model_compose_kept;test_mg4802_paid_plan_kept;otherModelPlanKept" "other_model_plan_kept;test_mg4806_ai_plan_in_history;otherModelPlanIsRefusedAndKept"
                "other_model_window_kept;test_mg4131_tuned_answers;otherModelKept" "other_model_session_listed;test_composer_session;otherModelAnswerListed"
                "other_model_only_in_its_song;test_composer_session;otherModelAnswerOnlyInItsSong"
                "other_model_verb_panel_and_brief;test_mg4048_verb_reply_refused;otherModelIsNamed")
        list(GET _om 0 _om_name)
        list(GET _om 1 _om_program)
        list(GET _om 2 _om_slot)
        add_test(NAME backlog.mg_4969.${_om_name} COMMAND mg_studio_tests ${_om_program} ${_om_slot})
        set_tests_properties(backlog.mg_4969.${_om_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4805: one last look before a paid AI verb is sent (tests/gui/test_mg4805_last_look.cpp, offscreen; the stand-in program and
    # scripted providers only).
    foreach(_ll "stop_during_program_check;stopDuringProgramCheck" "cancel_before_api_send;cancelBeforeApiSend"
                "song_changed_behind_consent;songChangedBehindConsent" "song_changed_behind_preview;songChangedBehindPreview"
                "look_after_the_wait;lookAfterTheWait" "cancel_during_the_wait;cancelDuringTheWait"
                "lock_set_behind_consent;lockSetBehindConsent" "edits_not_stored;editsNotStored"
                "window_closed_during_look;windowClosedDuringLook" "stop_at_the_last_look;stopAtTheLastLook" "settings_changed_during_look;settingsChangedDuringLook" "cancel_in_the_sentence_window;cancelInTheSentenceWindow")
        list(GET _ll 0 _ll_name)
        list(GET _ll 1 _ll_slot)
        add_test(NAME backlog.mg_4805.${_ll_name} COMMAND mg_studio_tests test_mg4805_last_look ${_ll_slot})
        set_tests_properties(backlog.mg_4805.${_ll_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4379: a lost or damaged protective setting is never read as permission. The stores are a text file and, on Windows, a
    # registry key of the test's own (tests/support/mg4379_stores.h); no network, no provider, MOCK models only.
    foreach(_ls "mg_qt_tests;test_mg4379_lost_network_mode;lost_mode_counts_as_stored;lostModeCountsAsStored"
                "mg_qt_tests;test_mg4379_lost_network_mode;refusal_names_lost_mode;refusalNamesLostMode"
                "mg_qt_tests;test_mg4379_lost_network_mode;lost_mode_stops_key_check;lostModeStopsKeyCheck"
                "mg_qt_tests;test_mg4379_lost_network_mode;damaged_text_stops_key_check;damagedTextStopsKeyCheck"
                "mg_qt_tests;test_mg4379_lost_network_mode;damaged_text_is_offline;damagedTextIsOffline"
                "mg_qt_tests;test_mg4379_lost_network_mode;nonsense_mode_is_offline;nonsenseModeIsOffline"
                "mg_qt_tests;test_mg4379_lost_network_mode;never_chosen_stays;neverChosenStaysAsItWas"
                "mg_qt_tests;test_mg4379_lost_limits;lost_limit_sends_nothing;lostLimitSendsNothing"
                "mg_qt_tests;test_mg4379_lost_limits;unreadable_version_sends_nothing;unreadableVersionSendsNothing"
                "mg_qt_tests;test_mg4379_lost_limits;lost_payload_choice_shows;lostPayloadChoiceShows"
                "mg_qt_tests;test_mg4379_lost_limits;new_installation_as_before;newInstallationAsBefore"
                "mg_qt_tests;test_mg4379_lost_limits;old_settings_as_before;oldSettingsAsBefore"
                "mg_qt_tests;test_mg4379_lost_limits;zero_stays_no_limit;zeroStaysNoLimit"
                "mg_studio_tests;test_mg4379_lost_settings_window;lost_mode_starts_no_claude;lostModeStartsNoClaude"
                "mg_studio_tests;test_mg4379_lost_settings_window;lost_limit_sends_no_paid_plan;lostLimitSendsNoPaidPlan"
                "mg_studio_tests;test_mg4379_lost_settings_window;lost_limit_sends_no_paid_check;lostLimitSendsNoPaidCheck"
                "mg_studio_tests;test_mg4379_lost_settings_window;free_local_model_goes_on;freeLocalModelGoesOn"
                "mg_studio_tests;test_mg4379_lost_settings_window;lost_payload_choice_asks;lostPayloadChoiceAsks"
                "mg_studio_tests;test_mg4379_lost_settings_window;closing_keeps_the_damaged_file;closingKeepsTheDamagedFile"
                "mg_studio_tests;test_mg4379_lost_settings_window;cut_file_sends_nothing;cutFileSendsNothing"
                "mg_qt_tests;test_mg4379_cut_settings_file;cut_at_every_byte;cutAtEveryByte"
                "mg_qt_tests;test_mg4379_cut_settings_file;zero_bytes_from_every_byte;zeroBytesFromEveryByte"
                "mg_qt_tests;test_mg4379_cut_settings_file;whole_section_gone;wholeSectionGone"
                "mg_qt_tests;test_mg4379_cut_settings_file;whole_file_gone;wholeFileGone"
                "mg_qt_tests;test_mg4379_cut_settings_file;record_holds_names_only;recordHoldsNamesOnly"
                "mg_qt_tests;test_mg4379_cut_settings_file;undone_connection_leaves_no_record;undoneConnectionLeavesNoRecord"
                "mg_studio_tests;test_mg4379_every_paid_way;plan_page_sends_nothing;planPageSendsNothing"
                "mg_studio_tests;test_mg4379_every_paid_way;region_action_sends_nothing;regionActionSendsNothing"
                "mg_studio_tests;test_mg4379_every_paid_way;session_sends_nothing;sessionSendsNothing"
                "mg_studio_tests;test_mg4379_every_paid_way;verb_sends_nothing;verbSendsNothing"
                "mg_studio_tests;test_mg4379_every_paid_way;batch_sends_nothing;batchSendsNothing"
                "mg_studio_tests;test_mg4379_damaged_settings_file;copy_is_never_written_over;copyIsNeverWrittenOver"
                "mg_studio_tests;test_mg4379_damaged_settings_file;without_copy_nothing_is_written;withoutCopyNothingIsWritten"
                "mg_studio_tests;test_mg4379_damaged_settings_file;everything_lost_after_damage;everythingLostAfterDamage"
                "mg_studio_tests;test_mg4379_damaged_settings_file;told_before_anything_is_written;toldBeforeAnythingIsWritten"
                "mg_studio_tests;test_mg4379_damaged_settings_file;smoke_start_leaves_file_alone;smokeStartLeavesFileAlone"
                "mg_studio_tests;test_mg4379_damaged_settings_file;told_while_running;toldWhileRunning"
                "mg_studio_tests;test_mg4379_damaged_settings_file;told_at_next_start;toldAtNextStart"
                "mg_studio_tests;test_mg4379_damaged_settings_file;last_resort_is_strict;lastResortIsStrict"
                "mg_studio_tests;test_mg4379_damaged_settings_file;no_backup_deleted;noBackupDeleted"
                "mg_studio_tests;test_mg4379_damaged_settings_file;smoke_start_adds_no_record;smokeStartAddsNoRecord"
                "mg_studio_tests;test_mg4379_damaged_settings_file;retention_put_right;retentionPutRight"
                "mg_studio_tests;test_mg4379_damaged_settings_file;loss_seen_when_page_is_shown;lossSeenWhenPageIsShown"
                "mg_studio_tests;test_mg4379_damaged_settings_file;limits_put_right;limitsPutRight"
                "mg_studio_tests;test_mg4379_damaged_settings_file;payload_put_right;payloadPutRight"
                "mg_studio_tests;test_mg4379_damaged_settings_file;mode_put_right;modePutRight"
                "mg_studio_tests;test_mg4379_damaged_settings_file;close_adds_the_mark;closeAddsTheMark")
        list(GET _ls 0 _ls_program)
        list(GET _ls 1 _ls_file)
        list(GET _ls 2 _ls_name)
        list(GET _ls 3 _ls_slot)
        add_test(NAME backlog.mg_4379.${_ls_name} COMMAND ${_ls_program} ${_ls_file} ${_ls_slot})
        set_tests_properties(backlog.mg_4379.${_ls_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        if(_ls_program STREQUAL "mg_studio_tests")
        endif()
    endforeach()
    foreach(_ls test_mg4379_lost_settings_window test_mg4379_every_paid_way test_mg4379_damaged_settings_file)
        if(TEST ${_ls})  # the glob's whole-program test opens every window of the file in one run
            set_tests_properties(${_ls} PROPERTIES TIMEOUT 900)
        endif()
    endforeach()
    # MG-4281: the Create page uses the Claude account the person chose, or refuses by name
    # (tests/gui/test_mg4281_create_account.cpp, offscreen, invented keys, MOCK adapter behind the real chain; no network).
    foreach(_ca "chosen_account_used;chosenAccountUsed" "first_account_used;firstAccountUsed" "credential_manager_choice_used;credentialManagerChoiceUsed"
                "switch_holds_for_next_request;switchHoldsForNextRequest" "region_action_uses_chosen_account;regionActionUsesChosenAccount"
                "missing_key_file_refused;missingKeyFileRefused" "empty_key_file_refused;emptyKeyFileRefused" "unreadable_key_file_refused;unreadableKeyFileRefused"
                "account_not_in_file_refused;accountNotInFileRefused" "rejected_accounts_refused;rejectedAccountsRefused"
                "removed_stored_key_refused;removedStoredKeyRefused" "connect_selects_pasted_key;connectSelectsPastedKey"
                "connect_undone_keeps_choice;connectUndoneKeepsChoice")
        list(GET _ca 0 _ca_name)
        list(GET _ca 1 _ca_slot)
        add_test(NAME backlog.mg_4281.${_ca_name} COMMAND mg_studio_tests test_mg4281_create_account ${_ca_slot})
        set_tests_properties(backlog.mg_4281.${_ca_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4281_create_account)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4281_create_account PROPERTIES TIMEOUT 900)
    endif()
    # MG-4286: every page uses the Claude account the person chose, or refuses by name
    # (tests/gui/test_mg4286_every_page_account.cpp, offscreen, invented keys, MOCK adapter and a stand-in on 127.0.0.1).
    foreach(_ea "compose_refused;composeRefused" "session_refused;sessionRefused" "status_check_refused;statusCheckRefused" "batch_refused;batchRefused"
                "batch_results_refused;batchResultsRefused" "retry_refused;retryRefused" "retry_uses_chosen_account;retryUsesChosenAccount"
                "removed_stored_key_refused;removedStoredKeyRefused" "rejected_accounts_refused;rejectedAccountsRefused" "replaced_key_is_used;replacedKeyIsUsed"
                "replace_keeps_other_settings;replaceKeepsOtherSettings" "classic_window_reads_again;classicWindowReadsAgain" "chosen_account_used;chosenAccountUsed")
        list(GET _ea 0 _ea_name)
        list(GET _ea 1 _ea_slot)
        add_test(NAME backlog.mg_4286.${_ea_name} COMMAND mg_studio_tests test_mg4286_every_page_account ${_ea_slot})
        set_tests_properties(backlog.mg_4286.${_ea_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4286_every_page_account)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4286_every_page_account PROPERTIES TIMEOUT 900)
    endif()
    # MG-4965: both buttons that delete transcripts ask first; Enter, Escape, closing and No delete nothing
    # (tests/gui/test_mg4965_transcripts_ask_first.cpp, offscreen, invented transcripts in a fresh temporary folder).
    foreach(_td "all_asks_first;allAsksFirst" "kept_asks_first;keptAsksFirst" "nothing_stored_no_question;nothingStoredNoQuestion"
                "change_while_open_asks_again;changeWhileOpenAsksAgain" "all_clears_the_kept_count;allClearsTheKeptCount"
                "kept_question_reads_well;keptQuestionReadsWell")
        list(GET _td 0 _td_name)
        list(GET _td 1 _td_slot)
        add_test(NAME backlog.mg_4965.${_td_name} COMMAND mg_studio_tests test_mg4965_transcripts_ask_first ${_td_slot})
        set_tests_properties(backlog.mg_4965.${_td_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4965_transcripts_ask_first)
        set_tests_properties(test_mg4965_transcripts_ask_first PROPERTIES TIMEOUT 600)
    endif()
    # MG-4362: "Remove key" in the Models panel names the reason when the key could not be deleted
    # (tests/gui/test_mg4362_panel_key_removal.cpp, offscreen, invented keys in a store of the test).
    foreach(_pk "failed_delete_says_why;failedDeleteSaysWhy" "unreadable_store_says_why;unreadableStoreSaysWhy"
                "claimed_delete_is_not_believed;claimedDeleteIsNotBelieved" "deleted_key_as_before;aDeletedKeyAsBefore"
                "enter_and_escape_delete_nothing;enterAndEscapeDeleteNothing")
        list(GET _pk 0 _pk_name)
        list(GET _pk 1 _pk_slot)
        add_test(NAME backlog.mg_4362.${_pk_name} COMMAND mg_studio_tests test_mg4362_panel_key_removal ${_pk_slot})
        set_tests_properties(backlog.mg_4362.${_pk_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4362_panel_key_removal)
        set_tests_properties(test_mg4362_panel_key_removal PROPERTIES TIMEOUT 600)
    endif()
    # MG-4362 US8: another song opened behind the question about locked material (tests/gui/test_mg4362_song_changed_refusal.cpp).
    add_test(NAME backlog.mg_4362.song_changed_refusal_shown COMMAND mg_studio_tests test_mg4362_song_changed_refusal refusalIsShownOnce)
    set_tests_properties(backlog.mg_4362.song_changed_refusal_shown PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4362 US7: region locks that cannot be read are never answered with "unlock it" (tests/gui/test_mg4362_unreadable_locks.cpp).
    add_test(NAME backlog.mg_4362.unreadable_locks_no_unlock COMMAND mg_studio_tests test_mg4362_unreadable_locks)
    set_tests_properties(backlog.mg_4362.unreadable_locks_no_unlock PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    if(TEST test_mg4362_unreadable_locks)
        set_tests_properties(test_mg4362_unreadable_locks PROPERTIES TIMEOUT 300)
    endif()
    if(TEST test_mg4362_song_changed_refusal)
        set_tests_properties(test_mg4362_song_changed_refusal PROPERTIES TIMEOUT 300)
    endif()
    # MG-4823: after "Remove key" the page never says that Claude is off while another key still works
    # (tests/gui/test_mg4823_key_removal_says_true.cpp, offscreen, invented keys and a MOCK adapter).
    foreach(_kr "removed_key_names_the_key_file;removedKeyNamesTheKeyFile" "stopped_file_names_the_stored_key;stoppedFileNamesTheStoredKey"
                "without_a_file_as_before;withoutAFileTheTextIsAsBefore" "loaded_file_not_used;loadedFileThatIsNotUsed"
                "old_message_goes;oldMessageGoesWhenAFileIsChosen" "claude_code_stays_on;claudeCodeStaysOn")
        list(GET _kr 0 _kr_name)
        list(GET _kr 1 _kr_slot)
        add_test(NAME backlog.mg_4823.${_kr_name} COMMAND mg_studio_tests test_mg4823_key_removal_says_true ${_kr_slot})
        set_tests_properties(backlog.mg_4823.${_kr_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4823_key_removal_says_true)
        set_tests_properties(test_mg4823_key_removal_says_true PROPERTIES TIMEOUT 600)
    endif()
    # MG-4287: every request follows the limits and is entered in the song's cost record, or the cost view says that it is not
    # (tests/gui/test_mg4287_every_send_booked.cpp, offscreen, invented keys, MOCK adapter and a stand-in on 127.0.0.1).
    foreach(_sb "session_limit_over_runs;sessionLimitOverRuns" "session_cancelled_run_counts;sessionCancelledRunCounts" "session_count_goes_on_in_song;sessionCountGoesOnInSong"
                "no_limit_runs_both;noLimitRunsBoth"
                "status_check_entered;statusCheckEntered" "status_check_unwritable;statusCheckUnwritable" "connection_test_limited;connectionTestLimited"
                "connection_test_entered;connectionTestEntered" "connection_test_unwritable;connectionTestUnwritable" "no_song_no_entry;noSongNoEntry"
                "cost_view_names_batches;costViewNamesBatches")
        list(GET _sb 0 _sb_name)
        list(GET _sb 1 _sb_slot)
        add_test(NAME backlog.mg_4287.${_sb_name} COMMAND mg_studio_tests test_mg4287_every_send_booked ${_sb_slot})
        set_tests_properties(backlog.mg_4287.${_sb_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4287_every_send_booked)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4287_every_send_booked PROPERTIES TIMEOUT 900)
    endif()
    # MG-4017 (CAP-0089 AC-4): Role settings store the input limit of one role and refuse a number out of range; "Cost and tokens" shows the
    # calls that passed their estimate (offscreen, songs in memory, a scripted mock).
    add_test(NAME backlog.cap_0089.ac04_studio_overrun_view COMMAND mg_studio_tests test_mg4017_studio_overrun_view)
    set_tests_properties(backlog.cap_0089.ac04_studio_overrun_view PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_NO_LIVE_CALLS=1")
    # MG-4735: every paid page of a window follows the same limits and draws on one count per window and way
    # (tests/gui/test_mg4735_one_count.cpp, offscreen, invented keys, MOCK adapter and a stand-in on 127.0.0.1).
    foreach(_oc "resume_request_limit;resumeRequestLimit" "resume_page_request_limit;resumePageRequestLimit" "resume_page_token_limit;resumePageTokenLimit"
                "resume_cost_limit;resumeCostLimit" "resume_in_new_window;resumeInNewWindow" "ordinary_run;ordinaryRun" "run_then_plan;runThenPlan"
                "smaller_limit_holds;smallerLimitHolds" "local_model_own_count;localModelOwnCount" "count_goes_on;countGoesOn"
                "page_change_reaches_kept;pageChangeReachesKept" "page_lost_after_flow;pageLostAfterFlow"
                "compose_follows_page;composeFollowsPage" "same_time_requests;sameTimeRequests" "same_time_cost;sameTimeCost" "no_limit_both_send;noLimitBothSend"
                "other_pages_refused;otherPagesRefused" "other_pages_same_time;otherPagesSameTime" "batch_counts;batchCounts" "lost_limit_refuses;lostLimitRefuses"
                "failure_not_repeated;failureNotRepeated" "offline_roles_told;offlineRolesTold"
                "offline_roles_after_restart;offlineRolesAfterRestart" "offline_roles_after_cancel;offlineRolesAfterCancel"
                "offline_roles_after_kill;offlineRolesAfterKill"
                "models_panel_limit_told;modelsPanelLimitTold" "parameters_page_unreadable;parametersPageUnreadable"
                "going_run_keeps_limits;goingRunKeepsLimits" "batch_exact_room;batchExactRoom" "pages_say_what_counts;pagesSayWhatCounts")
        list(GET _oc 0 _oc_name)
        list(GET _oc 1 _oc_slot)
        add_test(NAME backlog.mg_4735.${_oc_name} COMMAND mg_studio_tests test_mg4735_one_count ${_oc_slot})
        set_tests_properties(backlog.mg_4735.${_oc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4735_one_count)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4735_one_count PROPERTIES TIMEOUT 900)
    endif()
    # MG-4650: the person's limits hold against what the song used in all its studio windows since the newest renewal
    # (tests/gui/test_mg4650_song_limits.cpp, offscreen, invented keys, MOCK adapter behind Claude at a paid address).
    # kill_and_restart is the part's user path (cycle-time rule 2(d)): its child studio process is killed after its second request.
    foreach(_sl "restart_refused;restartRefused" "own_period_rows;ownPeriodRows" "renewal_counts_after;renewalCountsAfter"
                "local_own_count;localOwnCount" "unreadable_between_sends;unreadableBetweenSends" "free_request_goes;freeRequestGoes"
                "rows_name_profile;rowsNameProfile" "old_song_first_request_goes;oldSongFirstRequestGoes" "new_count_button;newCountButton"
                "damaged_count_refused;damagedCountRefused" "clock_behind_refused;clockBehindRefused" "scope_words;scopeWords"
                "lower_limit_no_room;lowerLimitNoRoom" "same_limit_no_room;sameLimitNoRoom" "raise_limit_room;raiseLimitRoom"
                "new_count_this_song_only;newCountThisSongOnly" "kill_and_restart;killAndRestart"
                "params_new_count;paramsNewCount" "new_count_no_song;newCountNoSong"
                "read_only_nothing_paid;readOnlyNothingPaid" "read_only_free_goes;readOnlyFreeGoes" "read_only_after_no_song_verbs;readOnlyAfterNoSongVerbs" "read_only_held_connection;readOnlyHeldConnection" "read_only_new_count_words;readOnlyNewCountWords" "scope_date_of_selected_way;scopeDateOfSelectedWay"
                "rows_profile_fallback;rowsProfileFallback")
        list(GET _sl 0 _sl_name)
        list(GET _sl 1 _sl_slot)
        add_test(NAME backlog.mg_4650.window_${_sl_name} COMMAND mg_studio_tests test_mg4650_song_limits ${_sl_slot})
        set_tests_properties(backlog.mg_4650.window_${_sl_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4650_song_limits)
        set_tests_properties(test_mg4650_song_limits PROPERTIES TIMEOUT 900)
    endif()

    # MG-5309: Compose with Claude for a song without a song folder keeps a record of its requests (tests/gui/test_mg5309_compose_record.cpp,
    # offscreen, invented keys, MOCK adapter at a paid address). killedStudioNamesTheRequest is the user path with a killed child studio.
    foreach(_slot "enteredBeforeTheSend" "repairIsItsOwnRow" "useNotEnteredNoRepair" "finishedIsNotNamed" "neverSentIsNotNamed" "noTextInTheRecord"
                "killedStudioNamesTheRequest" "cutOffRequestCountsFully" "namedOnce" "namedAgainWhenNotClosed" "tenLinesThenANumber"
                "startsSendNothing" "unattendedStartKeepsTheNotice" "usedLimitHoldsAfterRestart" "songFolderCountsAlone" "folderLaterCopiesNothing"
                "scopeTextNamesTheSharedCount" "unwritableRecordSendsNothing" "busyRecordSendsNothing" "missingRecordSendsNothing"
                "goneWhileOpenSendsNothing" "damagedRecordSendsNothing" "emptiedRecordSendsNothing" "newerRecordSendsNothing"
                "startNamesTheUnusableRecord" "firstRequestEverGoes" "localModelGoesOn" "olderRecordGoesOn" "emptyFileWithoutTheSignIsTheFirstTime"
                "unreadableForAMomentIsKept" "newCountReplacesADamagedRecord" "newCountRefusedChangesNothing" "newCountLeavesANewerRecord"
                "newCountLeavesABusyRecord" "newCountFailuresAreSaid" "questionNamesTheCutOffRequest" "questionSaysWhatItCannotRead"
                "runningStudioIsLeftAlone" "answerAfterAWindowClosed" "lastRequestGoesOnce" "twoStudiosReplaceOnce" "yesWaitsForAnotherReplacement" "newCountWithoutAFolder"
                "newCountOfASongFolderOnly" "requestsReadInPartMakeNoRoom" "songOpensWithADamagedList" "activityNamesTheUnreadablePeriod")
        string(TOLOWER ${_slot} _name)
        add_test(NAME backlog.mg_5309.${_name} COMMAND mg_studio_tests test_mg5309_compose_record ${_slot})
        set_tests_properties(backlog.mg_5309.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4878: requests to a model on this computer from a song without a song folder (tests/gui/test_mg4878_local_requests.cpp).
    foreach(_slot "endedWithAnUndecidedAnswer" "endedDuringTheRequest" "decidedAnswersAreNotNamed" "noNoticeAfterANormalEnd" "claudeHasItsOwnNotice"
                "oneRowPerRequest" "goesOnWithoutARecord" "aFolderKeepsItsOwnRecord" "privatePartsNameTheLastOne" "closingAsks"
                "freeRowsCountNowhere" "deletedFolderWithoutAPaidRequest" "firstPaidRequestWritesTheSign" "noSignNoPaidRequest"
                "paidRowsBringTheSignBack" "twoWindowsAtOnce")
        string(TOLOWER ${_slot} _name)
        add_test(NAME backlog.mg_4878.${_name} COMMAND mg_studio_tests test_mg4878_local_requests ${_slot})
        set_tests_properties(backlog.mg_4878.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4878_local_requests)
        set_tests_properties(test_mg4878_local_requests PROPERTIES TIMEOUT 900)
    endif()
    if(TEST test_mg5309_compose_record)
        set_tests_properties(test_mg5309_compose_record PROPERTIES TIMEOUT 1800)
    endif()
    # MG-5313: nothing that costs money is sent while the song's records can be read only in part (tests/gui/test_mg5313_*.cpp, offscreen,
    # made-up songs, MOCK model). resumeSendsNothing is the user path with a killed studio.
    foreach(_case "records_whole:resumeSendsNothing" "records_whole:readableAgainGoesOn" "records_whole:nothingIsTriedByItself"
                "records_whole:newRunSendsNothing" "records_whole:runningRunSendsNothing" "records_whole:arrivedAnswerIsUsed"
                "records_whole:freeModelSendsNothing" "records_whole:wholeRecordsAsBefore" "records_whole:offlineRunGoesOn"
                "rules:pauseIsNotMissed" "rules:cancelIsNotMissed" "rules:limitIsNotMissed" "rules:permissionHoldsTheChange"
                "rules:campaignSendsNothing" "rules:variantIsNotSentAgain" "rules:retryIsNotSentTwice" "rules:refusedRulesStay"
                "rules:runControlsNameTheReason" "rules:aStopIsNeverRefused" "rules:viewsStayUsable"
                "reader:readerSaysWhole" "reader:reasonHoldsNoText" "plans:planSendsNothing" "plans:retryPlanSendsNothing" "plans:approvedPlanIsNotApprovedAgain" "plans:startedPlanIsNotStartedAgain"
                "plans:startButtonNamesTheReason" "plans:looksBeforeItAsks" "plans:ownConnectionIsNotAsked" "plans:sentenceSongSendsNothing"
                "plans:repairLineNamesTheReason" "plans:aSendCanBeClosed" "plans:cliNamesTheReason" "plans:pausedRunStaysPaused" "plans:offlineWorkGoesOn" "plans:songStaysUsable")
        string(REPLACE ":" ";" _case ${_case})
        list(GET _case 0 _file)
        list(GET _case 1 _slot)
        string(TOLOWER ${_slot} _name)
        add_test(NAME backlog.mg_5313.${_name} COMMAND mg_studio_tests test_mg5313_${_file} ${_slot})
        set_tests_properties(backlog.mg_5313.${_name} PROPERTIES TIMEOUT 600 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    foreach(_file records_whole rules plans reader)
        target_link_libraries(test_mg5313_${_file} PRIVATE mg_workspace_qt Qt6::Sql)
        if(TEST test_mg5313_${_file})
            set_tests_properties(test_mg5313_${_file} PROPERTIES TIMEOUT 1800)
        endif()
    endforeach()
    target_link_libraries(test_mg5313_plans PRIVATE mg_ws_cli mg_studio_cli)
    # MG-5287: the status bar settles when it is narrow (tests/gui/test_status_bar_settles.cpp, offscreen, no provider).
    add_test(NAME backlog.mg_5287.settles COMMAND mg_studio_tests test_status_bar_settles)
    set_tests_properties(backlog.mg_5287.settles PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_tests_properties(test_status_bar_settles PROPERTIES TIMEOUT 300)
    # Group 19 (studio window) journey: Check status booked, the studio killed, the song reopened (nothing sent or booked twice),
    # the Cost and tokens note, an oversized view refused (tests/gui/test_group19_studio_journey.cpp; gate tier).
    if(TEST test_group19_studio_journey)
        set_tests_properties(test_group19_studio_journey PROPERTIES TIMEOUT 600)
    endif()
    # MG-4049: the studio does not save into a damaged song folder (tests/gui/test_mg4049_damaged_song_guard.cpp, offscreen;
    # the test damages its own song folder in a temporary directory).
    target_link_libraries(test_mg4049_damaged_song_guard PRIVATE mg_workspace_qt Qt6::Sql)
    foreach(_dmg "backlog.mg4049.ac01_damaged_older_version;damagedOlderVersion"
                 "backlog.mg4049.ac02_damaged_newest_read_only;damagedNewestReadOnly"
                 "backlog.mg4049.ac03_intact_song_saves;intactSongSaves"
                 "backlog.mg4049.ac04_older_song_upgraded;olderSongUpgraded" "backlog.mg4049.ac05_empty_file_refused;emptyFileRefused"
                 "backlog.mg4049.ac06_old_and_damaged_refused;oldAndDamagedRefused"
                 "backlog.mg_4947.ac02_studio_refuses_altered_steps;oldWithAlteredStepsRefused"
                 "backlog.mg_4909.ac10_studio_busy_not_damaged;oldAndBusyNotDamaged"
                 "backlog.mg4049.ac07_recent_song_shows_notice;recentSongShowsNotice"
                 "backlog.mg4049.ac08_check_shows_progress;checkShowsProgress"
                 "backlog.mg4049.ac09_new_song_way_busy;newSongWayBusy"
                 "backlog.mg4049.ac10_upgrade_not_cancelled;upgradeNotCancelled")
        list(GET _dmg 0 _dmg_name)
        list(GET _dmg 1 _dmg_slot)
        add_test(NAME ${_dmg_name} COMMAND mg_studio_tests test_mg4049_damaged_song_guard ${_dmg_slot})
        set_tests_properties(${_dmg_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # The progress window appears after 500 ms: these two depend on time and run alone.
    set_tests_properties(backlog.mg4049.ac08_check_shows_progress test_mg4049_damaged_song_guard PROPERTIES RUN_SERIAL TRUE)
    # MG-5385: salvage restore in the window (tests/gui/test_mg5385_salvage_window.cpp, offscreen; it damages its own copy of a song).
    target_link_libraries(test_mg5385_salvage_window PRIVATE mg_workspace_qt Qt6::Sql)
    foreach(_sv "refused_restore_offers_salvage;refusedRestoreOffersSalvage" "report_names_what_was_lost;reportNamesWhatWasLost"
                "refused_salvage_leaves_nothing;refusedSalvageLeavesNothing" "report_by_keyboard;reportByKeyboard"
                "missing_versions_are_named;missingVersionsAreNamedAsFarAsKnown" "every_line_of_the_report;everyLineOfTheReport")
        list(GET _sv 0 _sv_name)
        list(GET _sv 1 _sv_slot)
        add_test(NAME backlog.mg_5385.${_sv_name} COMMAND mg_studio_tests test_mg5385_salvage_window ${_sv_slot})
        set_tests_properties(backlog.mg_5385.${_sv_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4856: opening never creates a song (tests/gui/test_mg4856_opening_is_safe.cpp, offscreen; folders in a temporary directory).
    target_link_libraries(test_mg4856_opening_is_safe PRIVATE mg_workspace_qt Qt6::Sql)
    foreach(_op "ac01_recent_song_refused;recentSongRefused" "ac02_start_with_folder_refused;startWithFolderRefused"
                "ac03_unfinished_file_refused;unfinishedFileRefused" "ac04_new_song_still_creates;newSongStillCreates"
                "ac05_song_opens_when_it_arrives;opensWhenItArrives" "ac06_song_after_crash_opens;songAfterCrashOpens"
                "ac07_big_unfinished_file_not_filled;bigUnfinishedFileIsNotFilled")
        list(GET _op 0 _op_name)
        list(GET _op 1 _op_slot)
        add_test(NAME backlog.mg4856.${_op_name} COMMAND mg_studio_tests test_mg4856_opening_is_safe ${_op_slot})
        set_tests_properties(backlog.mg4856.${_op_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4859: a song file that another program holds (tests/gui/test_mg4859_held_files.cpp, offscreen).
    target_link_libraries(test_mg4859_held_files PRIVATE mg_workspace_qt)
    foreach(_held "ac06_studio_waits;heldForAMoment" "ac07_studio_held_not_damaged;heldForLonger" "ac08_studio_only_online;onlyOnline"
                  "ac09_studio_save_gives_up;aSaveThatGivesUpLosesNothing")
        list(GET _held 0 _held_name)
        list(GET _held 1 _held_slot)
        add_test(NAME backlog.mg_4859.${_held_name} COMMAND mg_studio_tests test_mg4859_held_files ${_held_slot})
        set_tests_properties(backlog.mg_4859.${_held_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4350: the recovery question and the after-open steps from every door (tests/gui/test_mg4350_recovery_every_door.cpp,
    # offscreen; song folders in a temporary directory; the question answered by a timer with Open read-only or Escape).
    foreach(_door "backlog.mg4350.ac01_start_with_song_asked;startupWorkspace"
                  "backlog.mg4350.ac02_recent_song_asked;startScreenRecent"
                  "backlog.mg4350.ac03_second_song_refused;secondSongInWindow"
                  "backlog.mg4350.ac04_new_song_after_open_steps;newSongWay"
                  "backlog.mg4350.ac05_draft_branch_close_normal;draftBranchClose"
                  "backlog.mg4350.ac06_outside_checkpoint_stays_main;outsideCheckpointStaysMain"
                  "backlog.mg4350.ac07_stop_on_draft_asked;crashOnDraft"
                  "backlog.mg4350.ac08_recover_recent_song;recoverThroughRecent"
                  "backlog.mg4350.ac09_plan_text_after_recover;planTextAfterRecover"
                  "backlog.mg4350.ac10_outside_version_same_branch;outsideVersionSameBranch"
                  "backlog.mg4350.ac11_export_not_written;exportNotWritten"
                  "backlog.mg4350.ac12_updated_song_draft_close;updatedSongDraftClose"
                  "backlog.mg4350.ac13_updated_song_real_stop;updatedSongRealStop"
                  "backlog.mg4350.ac14_unsaved_song_first;unsavedSongFirst" "backlog.mg4350.ac15_session_and_storage_warning;sessionAndStorageWarning")
        list(GET _door 0 _door_name)
        list(GET _door 1 _door_slot)
        add_test(NAME ${_door_name} COMMAND mg_studio_tests test_mg4350_recovery_every_door ${_door_slot})
        set_tests_properties(${_door_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4370: edits that could not be saved are offered after the end of the session or a crash
    # (tests/gui/test_mg4370_unsaved_edit_survives.cpp, offscreen; song folders in a temporary directory; boxes answered by a timer).
    foreach(_ke "ac01_refused_edit_kept;refusedEditKept" "ac01_waiting_edit_kept;waitingEditKept" "ac01_failed_save_kept;failedSaveKept"
                "ac01_crash_kept;crashKept" "ac02_offer_every_door;offerEveryDoor" "ac02_newer_version_untouched;newerVersionUntouched"
                "ac02_choices;choices" "ac03_normal_close;normalClose")
        list(GET _ke 0 _ke_name)
        list(GET _ke 1 _ke_slot)
        add_test(NAME backlog.mg4370.${_ke_name} COMMAND mg_studio_tests test_mg4370_unsaved_edit_survives ${_ke_slot})
        set_tests_properties(backlog.mg4370.${_ke_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4053: a detached plan stays detached after a kept candidate is applied (tests/gui/test_mg4053_apply_detaches_plan.cpp,
    # offscreen; the song workspace lives in a temporary folder; no provider).
    foreach(_pd "backlog.mg4053.ac01_apply_detaches_plan;applyDetachesPlan"
                "backlog.mg4053.ac01_same_music_stays_attached;sameMusicStaysAttached"
                "backlog.mg4053.ac02_undo_brings_plan_back;undoBringsPlanBack")
        list(GET _pd 0 _pd_name)
        list(GET _pd 1 _pd_slot)
        add_test(NAME ${_pd_name} COMMAND mg_studio_tests test_mg4053_apply_detaches_plan ${_pd_slot})
        set_tests_properties(${_pd_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4112: a new part is accepted while the song still has its plan (tests/gui/test_mg4112_part_accepted_with_plan.cpp:
    # the command line in process and the studio window offscreen; song folders in a temporary directory; no provider).
    foreach(_pa "backlog.mg4112.ac01_accept_on_command_line;acceptOnCommandLine"
                "backlog.mg4112.ac01_branch_merge;branchMerge"
                "backlog.mg4112.ac01_accept_in_studio;acceptInStudio"
                "backlog.mg4112.ac04_record_not_written_told;recordNotWrittenTold")
        list(GET _pa 0 _pa_name)
        list(GET _pa 1 _pa_slot)
        add_test(NAME ${_pa_name} COMMAND mg_studio_tests test_mg4112_part_accepted_with_plan ${_pa_slot})
        set_tests_properties(${_pa_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4888: a rejected proposal is refused at every door (tests/gui/test_mg4888_rejected_everywhere.cpp: the command lines and
    # the MCP server in process, the studio window offscreen; song folders in a temporary directory; no provider).
    foreach(_rj "ac01_rejected_by_command;rejectedByCommand" "ac01_older_record;olderRecord" "ac02_rejected_in_window;rejectedInWindow"
                "ac03_withdrawn;withdrawn" "ac04_damaged_record;damagedRecord" "mg2900_accepted_after_restore;acceptedAfterRestore")
        list(GET _rj 0 _rj_name)
        list(GET _rj 1 _rj_slot)
        add_test(NAME backlog.mg_4888.${_rj_name} COMMAND mg_studio_tests test_mg4888_rejected_everywhere ${_rj_slot})
        set_tests_properties(backlog.mg_4888.${_rj_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4396: a typed limit is stored when the typing is finished (tests/gui/test_mg4396_typed_limits.cpp, offscreen, invented keys,
    # a MOCK adapter; no network).
    foreach(_tl "cost_typed_key_by_key;costTypedKeyByKey" "other_window_does_not_end_cost;otherWindowDoesNotEndCost"
                "request_while_typing_uses_stored_cost;requestWhileTypingUsesStoredCost" "every_field_waits;everyFieldWaits"
                "button_takes_typed_limit;buttonTakesTypedLimit" "empty_field_keeps_limit;emptyFieldKeepsLimit"
                "step_is_stored_at_once;stepIsStoredAtOnce")
        list(GET _tl 0 _tl_name)
        list(GET _tl 1 _tl_slot)
        add_test(NAME backlog.mg_4396.${_tl_name} COMMAND mg_studio_tests test_mg4396_typed_limits ${_tl_slot})
        set_tests_properties(backlog.mg_4396.${_tl_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4396_typed_limits)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4396_typed_limits PROPERTIES TIMEOUT 900)
    endif()
    # MG-4692: a half-typed limit is never stored as "no limit" (tests/gui/test_mg4692_half_typed_limit.cpp, offscreen, invented keys,
    # a MOCK adapter; no network).
    foreach(_hl "half_typed_never_stored;halfTypedNeverStored" "only_plain_zero_is_no_limit;onlyPlainZeroIsNoLimit"
                "button_refused_while_unfinished;buttonRefusedWhileUnfinished" "refusal_is_named;refusalIsNamed"
                "every_no_limit_field_refuses;everyNoLimitFieldRefuses" "own_display_is_not_typed;ownDisplayIsNotTyped"
                "panel_button_click;panelButtonClick" "refused_text_leaves_no_trace;refusedTextLeavesNoTrace"
                "comma_language;commaLanguage")
        list(GET _hl 0 _hl_name)
        list(GET _hl 1 _hl_slot)
        add_test(NAME backlog.mg_4692.${_hl_name} COMMAND mg_studio_tests test_mg4692_half_typed_limit ${_hl_slot})
        set_tests_properties(backlog.mg_4692.${_hl_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4692_half_typed_limit)
        set_tests_properties(test_mg4692_half_typed_limit PROPERTIES TIMEOUT 900)
    endif()
    # MG-5250: one setting says where new songs are saved (tests/gui/test_new_song_folder.cpp, offscreen, a stand-in for the AI).
    foreach(_nf "ac01_all_three_ways;allThreeWaysUseTheSetting" "ac02_default_stays;defaultStays" "synced_is_named;syncedFolderIsNamed"
                "own_profile_names_nothing;ownProfileNamesNothingOfThePerson"
                "unusable_folder;unusableFolderCostsNothing" "kept_draft_follows;keptDraftFollows"
                "ac03_change_elsewhere_seen;changeByAnotherProgramIsSeen" "ac03_other_reason_no_save;otherReasonOffersNoSave")
        list(GET _nf 0 _nf_name)
        list(GET _nf 1 _nf_slot)
        add_test(NAME backlog.mg5250.${_nf_name} COMMAND mg_studio_tests test_new_song_folder ${_nf_slot})
        set_tests_properties(backlog.mg5250.${_nf_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5279: a take is kept on the track it was played for (tests/gui/test_midi_recording.cpp, offscreen, mock MIDI input).
    foreach(_tk "kept_after_disarm;keptAfterDisarm" "kept_after_arming_another;keptAfterArmingAnother" "waits_when_gone_or_locked;waitsWhenGoneOrLocked"
                "same_number_is_no_track_of_it;newTrackWithTheSameNumber" "kept_in_another_song;keptInAnotherSong" "beats_of_another_song;keptWithTheBeatsOfAnotherSong")
        list(GET _tk 0 _tk_name)
        list(GET _tk 1 _tk_slot)
        add_test(NAME backlog.mg5279.ac01_${_tk_name} COMMAND mg_studio_tests test_midi_recording ${_tk_slot})
        set_tests_properties(backlog.mg5279.ac01_${_tk_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4461: closing asks about a recorded take (tests/gui/test_close_asks_about_a_take.cpp, offscreen, mock MIDI input).
    foreach(_ct "ac01_no_take_goes_unasked;waitingTakeIsAskedAbout;runningRecordingIsStoppedAndAskedAbout"
                "ac02_kept_notes_in_the_reopened_song;keepPutsTheNotesInTheSong;saveFailsAfterKeep"
                "ac03_go_back_keeps_the_take;goBackKeepsTheTake;refusedKeepStaysOpen"
                "ac04_no_take_no_question;noTakeNoQuestion;emptyRecordingAsksNothing")
        list(POP_FRONT _ct _ct_name)
        add_test(NAME backlog.mg_4461.${_ct_name} COMMAND mg_studio_tests test_close_asks_about_a_take ${_ct})
        set_tests_properties(backlog.mg_4461.${_ct_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4499: another song is opened only after the recording is decided about (tests/gui/test_recording_belongs_to_song.cpp, offscreen, MOCK).
    foreach(_rs "ac01_every_way_asks;everyWayAsksAboutTheTake;keptTakeThenSongQuestion;theQuestionNamesNotesAndTrack;goBackOpensNothing;refusedKeepOpensNothing;keptThenCancelDoesntSayUnchanged;runningTakeStopsThenAsks;emptyTakeAsksNothing;noQuestionWhenNothingCanOpen"
                "ac02_no_track_is_armed_by_itself;otherSongEndsTheArm;undoToAnotherSongEndsTheArm;branchWithAnotherSongEndsTheArm;sameSongKeepsTheArm"
                "ac03_keep_stays_in_its_song;keepNeverWritesIntoAnotherSong;versionOfAnEarlierSessionIsAnotherSong;notesFollowTheirOwnTempo;whatIsHeardKeepsItsTempo;tempoEditOfTheSameSongCounts"
                "ac04_composed_song_waits;composedSongWaitsForTheTake;secondComposeWhileOneIsMade;twoUnderWayAreBothKept;lockedTrackStillSaysWhereTheSongIs;folderThatCantBeWrittenSaysSo"
                "ac05_without_a_recording_as_before;noTakeAsksAsBefore")
        list(POP_FRONT _rs _rs_name)
        add_test(NAME backlog.mg_4499.${_rs_name} COMMAND mg_studio_tests test_recording_belongs_to_song ${_rs})
        set_tests_properties(backlog.mg_4499.${_rs_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4883: Compose with an AI looks at the locks before it asks (tests/gui/test_mg4883_compose_asks_locks.cpp, offscreen, MOCK).
    foreach(_cl "ac01_locked_song;lockedSongSendsNothing" "ac02_before_the_request;lockBeforeTheRequest" "ac03_before_the_repair;lockBeforeTheRepair"
                "ac04_another_song;anotherSongsLockDoesNotStopIt" "ac05_closed_window;closedWindowIsNotAsked"
                "ac06_private_mark;privateMarkBeforeTheRequest" "ac07_undo_keeps_the_question;undoDoesNotSkipTheLock")
        list(GET _cl 0 _cl_name)
        list(GET _cl 1 _cl_slot)
        add_test(NAME backlog.mg4883.${_cl_name} COMMAND mg_studio_tests test_mg4883_compose_asks_locks ${_cl_slot})
        set_tests_properties(backlog.mg4883.${_cl_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4318: a settings page changes only what the person changed there
    # (tests/gui/test_mg4318_settings_keep_newer.cpp, offscreen, invented keys, a second program played by writing the settings file).
    foreach(_kn "ai_settings_keep_newer;aiSettingsKeepNewer" "local_save_changed_field_only;localSaveChangedFieldOnly" "detected_limit_must_fit;detectedLimitMustFit"
                "models_panel_keeps_newer;modelsPanelKeepsNewer" "host_lists_keep_newer;hostListsKeepNewer" "model_for_the_provider_shown;modelForTheProviderShown"
                "newer_account_used;newerAccountUsed" "local_values_survive_typing;localValuesSurviveTyping" "parameters_shown_in_models_panel;parametersShownInModelsPanel"
                "parameters_keep_newer;parametersKeepNewer" "reset_sets_all_limits;resetSetsAllLimits" "parameters_of_another_provider;parametersOfAnotherProvider" "provider_studio_keeps_newer;providerStudioKeepsNewer"
                "last_press_wins;lastPressWins" "other_press_keeps_retention;otherPressKeepsRetention" "applied_prices_as_a_whole;appliedPricesAsAWhole"
                "typed_prices_stay;typedPricesStay" "detect_asks_first;detectAsksFirst" "receiver_follows_the_provider;receiverFollowsTheProvider"
                "typed_model_then_replace_key;typedModelThenReplaceKey" "local_address_follows;localAddressFollows"
                "provider_chosen_again;providerChosenAgain" "typed_again_is_stored;typedAgainIsStored" "passing_through_stores_nothing;passingThroughStoresNothing"
                "parameters_typed_again;parametersTypedAgain")
        list(GET _kn 0 _kn_name)
        list(GET _kn 1 _kn_slot)
        add_test(NAME backlog.mg_4318.${_kn_name} COMMAND mg_studio_tests test_mg4318_settings_keep_newer ${_kn_slot})
        set_tests_properties(backlog.mg_4318.${_kn_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4430: an output limit that does not fit the local context changes the limit only
    # (tests/gui/test_mg4430_limit_keeps_connection.cpp, offscreen, a stand-in server on 127.0.0.1 that gets no request).
    foreach(_lk "limit_keeps_values;limitKeepsValues" "panel_names_both;panelNamesBoth" "other_fields_saved;otherFieldsSaved" "apply_keeps_limit;applyKeepsLimit")
        list(GET _lk 0 _lk_name)
        list(GET _lk 1 _lk_slot)
        add_test(NAME backlog.mg4430.${_lk_name} COMMAND mg_studio_tests test_mg4430_limit_keeps_connection ${_lk_slot})
        set_tests_properties(backlog.mg4430.${_lk_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4318_settings_keep_newer)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg4318_settings_keep_newer PROPERTIES TIMEOUT 900)
    endif()
    # MG-2582: steering of a regeneration, and one session for contextual edits.
    foreach(_ctx "backlog.r8_309.ac01;steering" "backlog.r8_309.ac02;oneSelectionEditsSession")
        list(GET _ctx 0 _ctx_name)
        list(GET _ctx 1 _ctx_slot)
        add_test(NAME ${_ctx_name} COMMAND mg_studio_tests test_context_ai_actions ${_ctx_slot})
        set_tests_properties(${_ctx_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4103: a tools-off composer run stores each answer's proposals before the next request
    # (tests/gui/test_mg4103_composer_keeps_each.cpp, offscreen, scripted MOCK provider; no network).
    target_link_libraries(test_mg4103_composer_keeps_each PRIVATE Qt6::Sql)  # the storing-fails slot locks the song file itself
    foreach(_ke "backlog.mg4103.ac01_kept_as_they_arrive;keptAsTheyArrive" "backlog.mg4103.ac02_reopen_after_crash;reopenAfterCrash"
                "backlog.mg4103.ac03_storing_fails;storingFails"
                "backlog.mg4103.ac04_decisions_keep_their_status;decisionsKeepTheirStatus"
                "backlog.mg4103.ac05_cancel_keeps_stored;cancelKeepsStored" "backlog.mg4103.ac06_edit_during_run;editDuringRun"
                "backlog.mg4103.ac07_branch_change_stops;branchChangeStops" "backlog.mg4103.ac08_brief_plan_once;briefPlanOnce")
        list(GET _ke 0 _ke_name)
        list(GET _ke 1 _ke_slot)
        add_test(NAME ${_ke_name} COMMAND mg_studio_tests test_mg4103_composer_keeps_each ${_ke_slot})
        set_tests_properties(${_ke_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4399: an answer that could not be stored is tried again at every save, and closing asks before it is lost
    # (tests/gui/test_unsaved_answer_kept.cpp, offscreen, scripted stand-in model; no network).
    target_link_libraries(test_unsaved_answer_kept PRIVATE Qt6::Sql)  # the test locks the song file itself
    target_link_libraries(test_mg5402_close_held_song PRIVATE Qt6::Sql)  # MG-5402: the test is the other program that holds the song
    # The two parts wait for the locked song many times, up to 5 s or more each. macos-ci 52902340679 and 52925483357: all slots together
    # pass there in about 670 s.
    set_tests_properties(test_unsaved_answer_kept test_unsaved_answer_kept_2 PROPERTIES TIMEOUT 600)
    foreach(_ua "backlog.mg4399.ac01_saved_with_the_song;savedWithTheSong" "backlog.mg4399.ac02_saved_after_an_edit;savedAfterAnEdit"
                "backlog.mg4399.ac03_nothing_to_list;nothingToList" "backlog.mg4399.ac04_closing_asks;closingAsks"
                "backlog.mg4399.ac05_closing_saves_first;closingSavesFirst"
                "backlog.mg4399.ac06_closing_asks_without_a_place;closingAsksWithoutAPlaceToSave"
                "backlog.mg4399.ac07_start_keeps_the_answer;startKeepsTheAnswer"
                "backlog.mg4399.ac08_closing_during_a_run;closingDuringARun"
                "backlog.mg4399.ac09_closing_during_a_paid_request;closingDuringAPaidRequest"
                "backlog.mg4399.ac10_stopping_keeps_what_arrived;stoppingKeepsWhatArrived"
                "backlog.mg4399.ac11_decided_plan_is_not_unsaved;decidedPlanIsNotUnsaved"
                "backlog.mg4399.ac12_other_song_keeps_its_own;otherSongKeepsItsOwn"
                "backlog.mg2900.unstored_rejection_asks;unstoredRejectionAsks" "backlog.mg2900.unstored_rejection_said;unstoredRejectionSaidAfterLeaving"
                "backlog.mg2900.start_with_a_rejection;startWithAWaitingRejection" "backlog.mg2900.unsaved_answer_refuses;unsavedAnswerStillRefuses")
        list(GET _ua 0 _ua_name)
        list(GET _ua 1 _ua_slot)
        add_test(NAME ${_ua_name} COMMAND mg_studio_tests test_unsaved_answer_kept ${_ua_slot})
        set_tests_properties(${_ua_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4400: a later answer that can't be stored doesn't hide the earlier ones (tests/gui/test_mg4400_earlier_answers_listed.cpp,
    # offscreen, MOCK models list and MOCK adapter behind the real chain; no network).
    target_link_libraries(test_mg4400_earlier_answers_listed PRIVATE Qt6::Sql)  # the test is the other program that locks the song
    foreach(_el "backlog.mg4400.ac01_later_store_fails;laterStoreFails" "backlog.mg4400.ac02_hand_over_fails;handOverFails"
                "backlog.mg4400.ac03_end_not_recorded;endNotRecorded"
                "backlog.mg4400.only_refused_end_not_recorded;onlyRefusedEndNotRecorded"
                "backlog.mg4400.refused_before_unstored;refusedBeforeUnstored"
                "backlog.mg4998.ac01_first_store_fails;firstStoreFails" "backlog.mg4998.ac01_no_answer;noAnswerStoreFails"
                "backlog.mg4998.ac02_offline_unchanged;offlineStoreFails")
        list(GET _el 0 _el_name)
        list(GET _el 1 _el_slot)
        add_test(NAME ${_el_name} COMMAND mg_studio_tests test_mg4400_earlier_answers_listed ${_el_slot})
        set_tests_properties(${_el_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4448: an action's answer that the song can't take stays in the window (tests/gui/test_unstored_action_answer.cpp, as above).
    target_link_libraries(test_unstored_action_answer PRIVATE Qt6::Sql)
    foreach(_un "backlog.mg_4448.ac01;onlyAnswerStaysAndIsStoredLater refusedAnswerStaysToo cutReplyShowsItsOwnText replyWithoutTextSaysSo refusedAnswerEndNotRecorded noOtherFile keyLikeTextIsNotWritten anotherSongMeanwhile" "backlog.mg_4448.ac02;thirdOfThreeStaysAndJoins"
                "backlog.mg_4448.ac03;closingTheWindowAsks closingTheWindowStoresFirst closingTheStudioAsks endOfTheWindowsSession closingAsksActionBeforePlan" "backlog.mg_4448.ac04;noNewRequestMeanwhile")
        list(GET _un 0 _un_name)
        list(GET _un 1 _un_slots)
        separate_arguments(_un_slots)
        add_test(NAME ${_un_name} COMMAND mg_studio_tests test_unstored_action_answer ${_un_slots})
        set_tests_properties(${_un_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5292: an answer of an AI session or of Compose with AI that the song can't take (tests/gui/test_unstored_paid_answer.cpp, as above).
    target_link_libraries(test_unstored_paid_answer PRIVATE Qt6::Sql)
    foreach(_up sessionAnswerShown sessionUsedAnswerNotShown sessionUsedAnswerAllRefused sessionOtherModelAnswerShown sessionNoTextSaysSo
                sessionResumedAnswerShown sessionOfflineChangesDontCount sessionDecidedOnce sessionDeletedStaysDeleted sessionLeftSong
                planAnswerShown planRepairNotRecorded planCancelledAnswerShown planPausedRepairShown planWithoutMglShown planDeletedMessage
                planFailureWithoutText closeAsksSession closeAsksPlan closeAsksBothOnce closeBeforeTheEndIsToldAsks closeDuringTheRunAsks
                endOfWindowsSessionAsksNothing freeModelQuestion
                nextSessionAsks resumeAsks nextPlanAsks retryAsks offlineStartLeavesTheBox refusedConsentLeavesTheBox approvedPlanGoBack
                otherSongLeavesTheBox textIsInNoFile)
        add_test(NAME backlog.mg5292.${_up} COMMAND mg_studio_tests test_unstored_paid_answer ${_up})
        set_tests_properties(backlog.mg5292.${_up} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5292 with MG-5313: such an answer while the song's records can be read only in part (tests/gui/test_answer_part_read.cpp, as above).
    target_link_libraries(test_answer_part_read PRIVATE mg_workspace_qt Qt6::Sql)
    foreach(_ap planAnswerStays sessionAnswerStays planOnItsWayIsStored roleAnswerOnItsWayIsShown)
        add_test(NAME backlog.mg5292.partRead.${_ap} COMMAND mg_studio_tests test_answer_part_read ${_ap})
        set_tests_properties(backlog.mg5292.partRead.${_ap} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5293: an answer of an AI session or of Compose with AI that can't be used (tests/gui/test_cut_answer_kept.cpp, as above).
    target_link_libraries(test_cut_answer_kept PRIVATE Qt6::Sql)
    foreach(_ck planCutOpens planStreamBrokeOpens planDeclinedOpens planFailedRepairOpensFirst planSecondWithoutMglKeepsFirst
                planWithoutMglOpens planTooLongBox planReopened planCompletedByHand planFailedWithoutTextAsToday planLockedKeepsText
                planRepairRateLimited roleCutShown roleContentRefusedShown roleTwoShown roleUsedNoBox roleResumedBrokeOffShown roleHeldInSong
                roleUnrecordedOnce roleNextSessionAsks roleCloseAsks roleWordsNotWritten deniedPlanOnlyInBox brokenPartRefusedByCheck deniedRoleOnlyInBox
                deniedRawReplyOnlyInBox deniedReasoningNotShown)
        add_test(NAME backlog.mg5293.${_ck} COMMAND mg_studio_tests test_cut_answer_kept ${_ck})
        set_tests_properties(backlog.mg5293.${_ck} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4441, amendment 001: closing the studio while a plan request of Compose with AI runs (tests/gui/test_close_asks_plan_request.cpp, as above).
    target_link_libraries(test_close_asks_plan_request PRIVATE Qt6::Sql)
    foreach(_cp closingDuringThePlanRequest keptOpenThePlanComes waitingPlanRequestNotAsked pauseEndsWhileClosingAsks waitingRepairKeepsFirstPlan
                stoppedPlanStaysBooked stoppedPlanNotStored otherSongKeepsThePlanRequest standInIsNotWaitedFor)
        add_test(NAME backlog.mg4441.${_cp} COMMAND mg_studio_tests test_close_asks_plan_request ${_cp})
        set_tests_properties(backlog.mg4441.${_cp} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4443: the AI actions on a selection reach the connected model with the window's thread named as main() does
    # (tests/gui/test_mg4443_actions_reach_the_model.cpp, offscreen, stand-in server on 127.0.0.1 behind the real transport).
    target_link_libraries(test_mg4443_actions_reach_the_model PRIVATE Qt6::Sql)  # tests/support/studio_accounts.h
    foreach(_ar "backlog.mg4443.ac01_actions_reach_the_model;actionsReachTheModel"
                "backlog.mg4443.ac02_same_way_without_the_thread;sameWayWithoutTheThread"
                "backlog.mg4443.ac03_compose_reaches_the_model;composeReachesTheModel"
                "backlog.mg4443.ac04_one_request_per_press;oneRequestPerPress"
                "backlog.mg4443.ac05_cancel_stops_the_rest;cancelStopsTheRest"
                "backlog.mg4443.ac06_one_action_asks;oneActionAsks"
                "backlog.mg4443.ac07_compose_with_ai_keeps_its_request;composeWithAiKeepsItsRequest"
                "backlog.mg4443.ac08_closing_the_window_asks;closingTheWindowAsks"
                "backlog.mg4443.ac09_closing_the_studio_asks;closingTheStudioAsks"
                "backlog.mg4443.ac10_stand_in_closes_without_question;standInClosesWithoutQuestion"
                "backlog.mg4443.ac11_unstored_answer_keeps_it_open;unstoredAnswerKeepsItOpen"
                "backlog.mg4443.ac12_no_send_without_consent_or_network;noSendWithoutConsentOrNetwork"
                "backlog.mg4443.ac13_marked_song_is_never_sent;markedSongIsNeverSent"
                "backlog.mg4443.ac14_second_close_asks_nothing;aSecondCloseAsksNothing"
                "backlog.mg4443.ac15_close_after_cancel_asks_nothing;aCloseAfterCancelAsksNothing")
        list(GET _ar 0 _ar_name)
        list(GET _ar 1 _ar_slot)
        add_test(NAME ${_ar_name} COMMAND mg_studio_tests test_mg4443_actions_reach_the_model ${_ar_slot})
        set_tests_properties(${_ar_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4844: a window sends only to the model it names (offscreen; stand-ins answer, nothing leaves the computer).
    foreach(_nm "backlog.mg4844.ac01_action_window;test_mg4443_actions_reach_the_model;namedModelIsAsked"
                "backlog.mg4844.ac02_window_states;test_context_ai_actions;changedModelIsShownFirst"
                "backlog.mg4844.ac03_connection;test_ai_connection_e2e;actionGoesOnlyToItsModel"
                "backlog.mg4844.ac04_write_panel;test_proof_e_gui;sendsOnlyToTheNamedAi"
                "backlog.mg4844.ac05_compose_with_ai;test_ai_song_flow;rolesAskOnlyTheNamedAi"
                "backlog.mg4844.ac06_models_panel;test_mg4443_actions_reach_the_model;modelsPanelRenamesTheRoute"
                "backlog.mg4844.ac07_claude_code_search;test_verb_api_route_follows_limits;searchForClaudeCodeSendsNothingToTheApi"
                "backlog.mg4844.ac08_paid_route;test_mg4443_actions_reach_the_model;paidRouteIsNamed"
                "backlog.mg4844.ac09_switched_off;test_mg4443_actions_reach_the_model;switchedOffAsksNoMore"
                "backlog.mg4844.ac10_start_generation;test_ai_song_flow;startGenerationNamesItsAi"
                "backlog.mg4844.ac11_start_after_restart;test_mg4443_actions_reach_the_model;startGenerationAfterARestart"
                "backlog.mg4844.ac12_older_approval;test_ai_song_flow;olderApprovalNamesThePlansModel"
                "backlog.mg4844.ac13_session_tab;test_composer_session;sessionNamesItsAi"
                "backlog.mg4844.ac14_plan_request;test_ai_song_flow;planRequestNamesItsAi")
        list(GET _nm 0 _nm_name)
        list(GET _nm 1 _nm_test)
        list(GET _nm 2 _nm_slot)
        add_test(NAME ${_nm_name} COMMAND mg_studio_tests ${_nm_test} ${_nm_slot})
        set_tests_properties(${_nm_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5429: another account or key of the same AI is named and asks before it pays (offscreen; invented keys, a MOCK behind the real chain).
    foreach(_oa "ac01_plan_request;planAsksForAnotherAccount" "ac01_start_generation;startGenerationAsksForAnotherAccount" "ac02_older_approval;olderApprovalAsks"
                "ac01_session_tab;sessionAsksForAnotherAccount" "ac03_run_and_resume;runStopsAtAnotherAccount" "ac03_offline_run;offlineRunAsksAboutNoAccount" "ac01_region_actions;regionActionAsksForAnotherAccount"
                "ac01_region_window;regionWindowNamesTheAccountThatPays" "ac01_approve;approveAsksForAnotherAccount" "ac01_retry;retryAsksForAnotherAccount" "ac01_failed_start;yesOutlivesAFailedStart" "ac03_plan_repair;repairIsNotPaidByAnotherAccount" "ac01_unknown_account;approvalOfAnUnknownAccount" "ac01_coming_back;comingBackIsNoYes" "ac03_compared_key;onlyTheComparedKeyIsSent" "ac01_region_record;regionQuestionComesBeforeTheRecord"
                "ac01_region_replaced_key;regionAsksForAReplacedKey" "ac01_page_replaced_key;pageAsksForAReplacedKey" "ac04_region_no_key;regionWithoutAKeyTellsWhy" "ac04_roles_no_key;rolesWithoutAKeyWaitForTheNextPress")
        list(GET _oa 0 _oa_name)
        list(GET _oa 1 _oa_slot)
        add_test(NAME backlog.mg5429.${_oa_name} COMMAND mg_studio_tests test_mg5429_other_account ${_oa_slot})
        set_tests_properties(backlog.mg5429.${_oa_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg5429_other_account)  # the glob's whole-program test opens every window of the file in one run
        set_tests_properties(test_mg5429_other_account PROPERTIES TIMEOUT 900)
    endif()
    # MG-4842: the cost that is shown and booked is the true one (offscreen; stand-ins and a loopback mock server only).
    foreach(_tc "backlog.mg4842.ac02_plan_step_amount;test_mg4280_compose_limits;planStepShowsWhatIsSetAside"
                "backlog.mg4842.ac02_plan_step_unknown;test_mg4280_compose_limits;planStepWithoutAKnownCost")
        list(GET _tc 0 _tc_name)
        list(GET _tc 1 _tc_test)
        list(GET _tc 2 _tc_slot)
        add_test(NAME ${_tc_name} COMMAND mg_studio_tests ${_tc_test} ${_tc_slot})
        set_tests_properties(${_tc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4740: a request whose every answer the locks refuse is not sent, in the four places of the studio that ask for a change
    # (offscreen; stand-ins answer, nothing leaves the computer).
    foreach(_lk "backlog.mg4740.ac01_write;test_proof_e_gui;lockedSongIsNotPaidFor"
                "backlog.mg4740.ac09_claude_code;test_cli_send_preview;aLockRightBeforeTheStartStartsNothing"
                "backlog.mg4740.ac02_verbs;test_ai_verbs_gui;lockedMusicIsNotPaidFor"
                "backlog.mg4740.ac03_selection;test_mg4443_actions_reach_the_model;lockedBarsAreNotPaidFor"
                "backlog.mg4740.ac04_plan_repair;test_ai_song_flow;lockSetBeforeTheRepair"
                "backlog.mg_4441.cancel_stops_the_repair;test_ai_song_flow;cancelStopsTheRepair"
                "backlog.mg_4784.verb_page;test_mg4805_last_look;cancelNamesTheCharge"
                "backlog.mg_4784.sentence_window;test_proof_e_gui;stopNamesTheCharge"
                "backlog.mg_4784.plan_request;test_ai_song_flow;cancelNamesTheCharge"
                "backlog.mg4740.ac09_lock_question_alone;test_ai_verbs_gui;lockQuestionAloneHoldsTheSend"
                "backlog.mg4740.ac10_vary_same_bytes;test_mg4443_actions_reach_the_model;lockElsewhereSameBytesOfVary"
                "backlog.mg4740.ac05_last_question_of_write;test_proof_e_gui;lockAtTheLastQuestion"
                "backlog.mg4740.ac06_waiting_plan;test_ai_song_flow;lockWhileARequestWaits"
                "backlog.mg4740.ac07_waiting_action;test_mg4443_actions_reach_the_model;lockWhileItWaitsForItsTurn"
                "backlog.mg4740.ac08_unreadable_locks;test_run_controls_stop_sends;unreadableLocksStopTheNextRequest"
                "backlog.mg_4843.compose_ends_during_a_run;test_run_controls_stop_sends;composeEndsDuringARun")
        list(GET _lk 0 _lk_name)
        list(GET _lk 1 _lk_test)
        list(GET _lk 2 _lk_slot)
        add_test(NAME ${_lk_name} COMMAND mg_studio_tests ${_lk_test} ${_lk_slot})
        set_tests_properties(${_lk_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4351: a plan applied in the window keeps what the song says about rights, and none of it is sent (offscreen; the AI is scripted).
    foreach(_kr "backlog.mg_4351.ac01_window;test_mgl_workspace;aPlanKeepsTheRights" "backlog.mg_4351.ac02_not_sent;test_ai_song_flow;rightsAreNotSent")
        list(GET _kr 0 _kr_name)
        list(GET _kr 1 _kr_program)
        list(GET _kr 2 _kr_slot)
        add_test(NAME ${_kr_name} COMMAND mg_studio_tests ${_kr_program} ${_kr_slot})
        set_tests_properties(${_kr_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4469: the MGL editor shows the plan text of the song and branch in the window (tests/gui/test_mgl_follows_branch.cpp,
    # offscreen; song folders in a temporary directory; no model, no network).
    foreach(_mb "ac01_each_branch_its_text;eachBranchItsText" "ac02_showing_writes_nothing;showingWritesNothing"
                "ac03_text_before_the_change;textBeforeTheChange" "ac04_apply_needs_a_new_check;applyNeedsANewCheck"
                "ac05_same_branch_not_refilled;sameBranchNotRefilled" "ac06_text_without_a_place;textWithoutASong" "ac06_waiting_text_stays;waitingTextStays"
                "ac07_session_takes_this_branch;sessionTakesThisBranch")
        list(GET _mb 0 _mb_name)
        list(GET _mb 1 _mb_slot)
        add_test(NAME backlog.mg_4469.${_mb_name} COMMAND mg_studio_tests test_mgl_follows_branch ${_mb_slot})
        set_tests_properties(backlog.mg_4469.${_mb_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4378: the answers of the person's AI steps in a song that an AI wrote wait for the person
    # (tests/gui/test_ai_answer_in_ai_song.cpp, offscreen; stand-ins in the program and on 127.0.0.1).
    target_link_libraries(test_ai_answer_in_ai_song PRIVATE Qt6::Sql)  # tests/support/studio_accounts.h
    add_test(NAME backlog.mg_4378.ac01 COMMAND mg_studio_tests test_ai_answer_in_ai_song rolesOfAPlan session)
    add_test(NAME backlog.mg_4378.ac03 COMMAND mg_studio_tests test_ai_answer_in_ai_song actions varyPanel)
    set_tests_properties(test_ai_answer_in_ai_song PROPERTIES TIMEOUT 900)
    set_tests_properties(backlog.mg_4378.ac01 backlog.mg_4378.ac03 PROPERTIES TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4416: the AI song page doesn't offer a stored plan that can't be read (tests/gui/test_ai_song_flow.cpp, offscreen).
    target_link_libraries(test_ai_song_flow PRIVATE Qt6::Sql)
    add_test(NAME backlog.mg_4416.ac04 COMMAND mg_studio_tests test_ai_song_flow damagedPlan)
    set_tests_properties(backlog.mg_4416.ac04 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4405: Save & close in Run controls closes the studio, and only a real close is recorded as one
    # (tests/gui/test_save_and_close_closes.cpp, offscreen; no model, no network).
    target_link_libraries(test_save_and_close_closes PRIVATE Qt6::Sql)  # the test is the other program that holds the song
    foreach(_sc "backlog.mg4405.ac01_closes_the_studio;closesTheStudio" "backlog.mg4405.ac02_stays_open;staysOpen"
                "backlog.mg4405.ac03_not_saved;notSaved"
                # MG-4387: what was typed survives a stop after Pause or Save & close.
                "backlog.mg_4387.ac01_pause_then_killed;pausedThenStopped"
                "backlog.mg_4387.ac01_pause_other_branch_and_back;pausedOtherBranchAndBack"
                "backlog.mg_4387.ac01_late_pause;pausedLate" "backlog.mg_4387.ac02_paused_then_save_close;pausedThenSaveClose"
                "backlog.mg_4387.ac01_typed_just_before;typedJustBefore" "backlog.mg_4387.ac01_text_not_stored;typedNotStored"
                "backlog.mg_4387.ac03_normal_close;pausedThenClosed" "backlog.mg_4387.ac01_nothing_sent;nothingSent")
        list(GET _sc 0 _sc_name)
        list(GET _sc 1 _sc_slot)
        add_test(NAME ${_sc_name} COMMAND mg_studio_tests test_save_and_close_closes ${_sc_slot})
        set_tests_properties(${_sc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5220: the text of a session's branch after a stop, an applied text, an older text that comes back.
    foreach(_sd "ac04_other_branch_in_front;stageWithAnotherBranchInFront" "ac05_applied_window;appliedPlanIsNoDraft"
                "older_text_named;olderTextIsNamed")
        list(GET _sd 0 _sd_name)
        list(GET _sd 1 _sd_slot)
        add_test(NAME backlog.mg_5220.${_sd_name} COMMAND mg_studio_tests test_branch_switch_song_text ${_sd_slot})
        set_tests_properties(backlog.mg_5220.${_sd_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4743: a song with a draft that can't be read opens at its accepted version and names the draft (offscreen; real song files that
    # the test damages in a temporary folder).
    target_link_libraries(test_damaged_draft_opens PRIVATE mg_workspace_qt Qt6::Sql)
    foreach(_dd "ac01_damaged_draft_opens;damagedNewestDraftOpens" "ac02_other_branch;damagedDraftOnAnotherBranch"
                "many_under_newer_records;manyUnderNewerRecords" "no_draft_opens_writable;noDraftAtAllOpensWritable"
                "whole_newest_draft;songWithoutDamageSaysNothing" "text_not_checked;opensWhenTextCannotBeChecked"
                "text_not_checked_at_switch;switchesWhenTextCannotBeChecked" "nothing_on_an_older_text;nothingBuiltOnAnOlderText"
                "text_not_checked_recovery;recoveryCheckSaysWhatWasNotChecked")
        list(GET _dd 0 _dd_name)
        list(GET _dd 1 _dd_slot)
        add_test(NAME backlog.mg_4743.${_dd_name} COMMAND mg_studio_tests test_damaged_draft_opens ${_dd_slot})
        set_tests_properties(backlog.mg_4743.${_dd_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5308: Promote draft names a main that changed after the window last showed it, and asks first (offscreen; no model).
    foreach(_cm "names_the_change;namesTheChangeAndMerges" "no_keeps_main;noKeepsMain" "window_on_the_draft;windowOnTheDraft"
                "main_changes_while_asked;mainChangesWhileAsked" "main_changes_during_the_places;mainChangesDuringThePlaces"
                "same_content_asks_nothing;sameContentAsksNothing" "long_list_and_no_name;longListAndNoName" "places_in_words;placesInWords")
        list(GET _cm 0 _cm_name)
        list(GET _cm 1 _cm_slot)
        add_test(NAME backlog.mg_5308.${_cm_name} COMMAND mg_studio_tests test_mg5308_changed_main ${_cm_slot})
        set_tests_properties(backlog.mg_5308.${_cm_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5350: Merge from branch and Promote candidate do the same for the active branch (offscreen; no model).
    foreach(_cb "merge_names_the_change;mergeNamesTheChange" "merge_no_keeps_the_branch;mergeNoKeepsTheBranch" "merge_asks_again;mergeAsksAgain"
                "merge_after_prepare;mergeAfterPrepare" "merge_shows_new_rows;mergeShowsNewRows" "merge_shows_new_values;mergeShowsNewValues"
                "merge_names_a_followed_change;mergeNamesAFollowedChange" "merge_asks_nothing;mergeAsksNothing"
                "candidate_names_the_change;candidateNamesTheChange" "candidate_no_keeps_the_branch;candidateNoKeepsTheBranch"
                "candidate_asks_again;candidateAsksAgain" "candidate_asks_nothing;candidateAsksNothing" "own_edit_is_stored_first;ownEditIsStoredFirst")
        list(GET _cb 0 _cb_name)
        list(GET _cb 1 _cb_slot)
        add_test(NAME backlog.mg_5350.${_cb_name} COMMAND mg_studio_tests test_mg5350_changed_branch ${_cb_slot})
        set_tests_properties(backlog.mg_5350.${_cb_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5379: Promote candidate shows the changed notes and the conflicts before the choice (offscreen; no model).
    foreach(_pw "list_before_the_choice;listBeforeTheChoice" "whole_draft_is_listed;wholeDraftIsListed" "conflicts_are_those_of_staging;conflictsAreThoseOfStaging"
                "unchecked_conflicts_are_said;uncheckedConflictsAreSaid" "enter_and_esc_choose_nothing;enterAndEscChooseNothing"
                "branch_moves_on;branchMovesOn" "long_list_by_keyboard;longListByKeyboard"
                "incomplete_list_is_said;incompleteListIsSaid" "own_edits_are_said;ownEditsAreSaid")
        list(GET _pw 0 _pw_name)
        list(GET _pw 1 _pw_slot)
        add_test(NAME backlog.mg_5379.${_pw_name} COMMAND mg_studio_tests test_mg5379_promote_window ${_pw_slot})
        set_tests_properties(backlog.mg_5379.${_pw_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5370: Accept the candidate (A/B page) and Accept part (candidate decisions) do the same (offscreen; no model).
    foreach(_ca "accept_names_the_change;acceptNamesTheChange" "accept_no_keeps_the_branch;acceptNoKeepsTheBranch" "accept_asks_again;acceptAsksAgain"
                "accept_asks_nothing_more;acceptAsksNothingMore" "part_names_the_change;partNamesTheChange" "part_no_keeps_the_branch;partNoKeepsTheBranch"
                "part_asks_again;partAsksAgain" "part_after_preview;partAfterPreview" "part_preview_made_again;partPreviewMadeAgain"
                "part_asks_nothing_more;partAsksNothingMore" "part_taken_during_the_question;partTakenDuringTheQuestion" "part_question_interrupted;partQuestionInterrupted" "own_edit_is_never_named;ownEditIsNeverNamed")
        list(GET _ca 0 _ca_name)
        list(GET _ca 1 _ca_slot)
        add_test(NAME backlog.mg_5370.${_ca_name} COMMAND mg_studio_tests test_mg5370_accepts_changed_branch ${_ca_slot})
        set_tests_properties(backlog.mg_5370.${_ca_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2370: the Session tab's log says that the melody score is a model estimate (offscreen; no model).
    add_test(NAME backlog.mg_2370.window_score_basis COMMAND mg_studio_tests test_composer_session melodyScoreSaysWhatItIs)
    set_tests_properties(backlog.mg_2370.window_score_basis PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3022, MG-3359: the report of an accept in Develop an idea, and parts of several candidates accepted together in the
    # candidate decisions window (tests/gui/test_window_accepts.cpp, offscreen; no model).
    foreach(_wa "mg_3022.window_edit_report;developEditReport" "mg_3022.window_refused_report;refusedAcceptReport"
                "mg_3359.window_combined_acceptance;combinedAcceptance" "mg_3359.window_another_writer;combinedAfterAnotherWriter")
        list(GET _wa 0 _wa_name)
        list(GET _wa 1 _wa_slot)
        add_test(NAME backlog.${_wa_name} COMMAND mg_studio_tests test_window_accepts ${_wa_slot})
        set_tests_properties(backlog.${_wa_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4749: Cancel run, Pause and Save & close stop the AI run that is sending; the saved session is checked before each
    # request (tests/gui/test_run_controls_stop_sends.cpp, offscreen; scripted mock, no network).
    target_link_libraries(test_run_controls_stop_sends PRIVATE Qt6::Sql)  # the test is another program that holds the song
    foreach(_sc "cancel_in_request;cancelInTheFirstRequest" "cancel_between_roles;cancelBetweenTwoRoles" "cancel_in_tool_loop;cancelInAToolLoop"
                "stored_status_alone;storedStatusAlone" "unreadable_session;unreadableSession" "pause_and_resume;pauseAndResume"
                "save_and_close;saveAndClose" "paused_after_restart;pausedRunAfterARestart" "tab_built_before;tabBuiltBefore"
                "run_without_session;runWithoutASession" "cancel_not_stored;cancelNotStored" "other_song;otherSong"
                "no_plan_repair_after_cancel;noPlanRepairAfterCancel" "pause_while_another_request_runs;pauseWhileAnotherRequestRuns"
                "resume_after_an_edit;resumeAfterAnEdit" "save_and_close_paid;saveAndCloseDuringAPaidRequest"
                "no_answer_paid_twice;noAnswerIsPaidTwice" "opened_again;openedAgain" "late_answer_kept;lateAnswerIsKept"
                "reject_in_another_song;rejectThePlanInAnotherSong" "resume_on_another_branch;resumeOnAnotherBranch"
                "another_branch;anotherBranch" "song_asked_alone;songAskedAlone" "window_busy;windowBusy" "change_under_way;changeUnderWay"
                "every_paid_answer_has_a_place;everyPaidAnswerHasAPlace" "switched_off_work_has_a_place;switchedOffWorkHasAPlace"
                "plan_stays_approved;planStaysApproved" "older_run_asks;olderRunAsksBeforeItPaysAgain"
                "last_check_next_to_the_connection;lastCheckNextToTheConnection" "no_place_no_paid_request;noPlaceNoPaidRequest"
                "lock_after_the_run_started;lockAfterTheRunStarted"
                "last_check_after_the_turn;lastCheckAfterTheTurn"
                "version_from_before_the_restart;versionFromBeforeTheRestart"
                "plan_waits_on_another_branch;planWaitsOnAnotherBranch" "reject_the_plan_after_a_lock;rejectThePlanAfterALock"
                "lock_during_a_run;lockDuringARun" "lock_that_cannot_be_stored;lockThatCannotBeStored" "ended_by_force_after_a_lock;endedByForceAfterALock"
                "song_opened_over_an_older_version;songOpenedOverAnOlderVersion" "answer_not_recorded;answerNotRecorded")
        list(GET _sc 0 _sc_name)
        list(GET _sc 1 _sc_slot)
        add_test(NAME backlog.mg4749.${_sc_name} COMMAND mg_studio_tests test_run_controls_stop_sends ${_sc_slot})
        set_tests_properties(backlog.mg4749.${_sc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4387: a text typed right before Pause or Save & close is stored by the press, also while the composer works (same file).
    add_test(NAME backlog.mg_4387.ac01_typed_during_a_run COMMAND mg_studio_tests test_run_controls_stop_sends typedDuringARun)
    set_tests_properties(backlog.mg_4387.ac01_typed_during_a_run PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-5022: a resumed run that ends early keeps the changes of the roles it had not reached (same file).
    foreach(_case "earlier_changes_stay;resumedRunKeepsEarlierChanges" "no_model_no_change;resumeWithoutItsModelChangesNothing"
            "lead_composer_not_offered;leadComposerRunIsNotOffered" "saved_before_resume;changesOnlyInMemoryAreSavedFirst"
            "waiting_rejection_refuses_no_resume;unstoredRejectionRefusesNoResume"
            "offline_work_stays_apart;offlineWorkDoesNotReplaceAnEarlierChange" "storing_fails;earlierChangesStayWhenStoringFails"
            "approved_stays_until_given_again;approvedChangeStaysUntilGivenAgain")
        list(GET _case 0 _name)
        list(GET _case 1 _slot)
        add_test(NAME backlog.mg5022.${_name} COMMAND mg_studio_tests test_run_controls_stop_sends ${_slot})
        set_tests_properties(backlog.mg5022.${_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4783: after a crash the Session tab says what the interrupted AI run sent, from the run's own send records
    # (tests/gui/test_mg4783_crash_says_sent.cpp, offscreen; a second studio process with a mock is killed, no network).
    target_link_libraries(test_mg4783_crash_says_sent PRIVATE mg_workspace_qt Qt6::Sql)
    foreach(_said "ac01_before_the_first_request;beforeTheFirstRequest" "ac02_request_on_its_way;requestOnItsWay"
                  "ac03_after_an_answer;afterAnAnswer" "ac04_restored_session;restoredSession"
                  "ac05_song_changed_since;songChangedSince" "ac06_started_from_a_brief;startedFromABrief"
                  "ac07_records_unreadable;recordsUnreadable" "ac08_earlier_version;earlierVersion"
                  "ac09_saved_session_unreadable;savedSessionUnreadable"
                  "ac10_older_program_reads_the_record;olderProgramReadsTheRecord"
                  "ac11_after_the_plan_decision;afterThePlanDecision" "ac12_another_kind_of_model;anotherKindOfModel"
                  "ac13_start_not_stored;startNotStored" "ac14_going_on_not_stored;goingOnNotStored"
                  "ac15_claude_answers_are_charged;claudeAnswersAreCharged" "ac16_run_record_unreadable;runRecordUnreadable"
                  "ac17_resume_without_connection;resumeWithoutConnection" "ac18_free_run_of_the_session_tab;freeRunOfTheSessionTab"
                  "ac19_brief_before_the_first_request;briefBeforeTheFirstRequest"
                  "ac20_damaged_record_kept;damagedRecordKept" "ac21_free_resume_not_stored;freeResumeNotStored"
                  "ac22_send_records_unreadable_at_start;sendRecordsUnreadableAtStart")
        list(GET _said 0 _said_name)
        list(GET _said 1 _said_slot)
        add_test(NAME backlog.mg_4783.${_said_name} COMMAND mg_studio_tests test_mg4783_crash_says_sent ${_said_slot})
        set_tests_properties(backlog.mg_4783.${_said_name} PROPERTIES TIMEOUT 600 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4765: a resumed run asks before it goes on with another model (tests/gui/test_mg4765_resume_model.cpp, offscreen, invented
    # keys, MOCK adapter).
    foreach(_rm "another_model_is_asked;anotherModelIsAsked" "same_name_other_kind;sameNameOtherKind" "window_that_cannot_ask;windowThatCannotAsk"
                "same_model_is_not_asked;sameModelIsNotAsked" "flow_names_its_model;flowNamesItsModel" "local_model_has_its_name;localModelHasItsName"
                "no_ai_is_not_resumed;noAiIsNotResumed" "consent_refused;consentRefused" "older_record_is_asked;olderRecordIsAsked"
                "model_without_a_name_is_asked;modelWithoutANameIsAsked" "model_changed_while_asked;modelChangedWhileAsked"
                "lost_request_asks_too;lostRequestAsksToo" "unusable_answer_asks;unusableAnswerAsks"
                "decisions_stored_together;decisionsStoredTogether"
                "no_calls_left_is_not_resumed;noCallsLeftIsNotResumed"
                "tools_switched_off_asks;toolsSwitchedOffAsks" "saved_input_limit_holds_after_resume;savedInputLimitHoldsAfterResume" "other_abilities_ask;otherAbilitiesAsk"
                "tools_off_keeps_answers_and_plan;toolsOffKeepsAnswersAndPlan" "model_gone_keeps_the_run;modelGoneKeepsTheRun"
                "decision_stored_after_consent;decisionStoredAfterConsent" "no_price_is_not_resumed;noPriceIsNotResumed"
                "limit_keeps_the_run;limitKeepsTheRun" "going_back_to_the_settings_asks;goingBackToTheSettingsAsks"
                "run_limit_stops_by_name;runLimitStopsByName" "no_run_calls_left_is_not_resumed;noRunCallsLeftIsNotResumed"
                "fewer_calls_than_roles_is_said;fewerCallsThanRolesIsSaid"
                "lost_answer_without_calls_has_no_retry;lostAnswerWithoutCallsHasNoRetry" "plan_not_asked_over_a_damaged_record;planNotAskedOverADamagedRecord"
                "waiting_plan_keeps_its_connection;waitingPlanKeepsItsConnection"
                "cancelled_plan_allows_resume;cancelledPlanAllowsResume" "refused_resume_keeps_the_ended_run;refusedResumeKeepsTheEndedRun")
        list(GET _rm 0 _rm_name)
        list(GET _rm 1 _rm_slot)
        add_test(NAME backlog.mg_4765.${_rm_name} COMMAND mg_studio_tests test_mg4765_resume_model ${_rm_slot})
        set_tests_properties(backlog.mg_4765.${_rm_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4649: a resumed run whose role loop used up its time stops at that role, says so, sends nothing on reopening, and Resume gives a
    # new time budget (tests/gui/test_mg4649_loop_time.cpp, offscreen, invented keys, MOCK adapter, a test clock for the roles).
    # kill_and_restart is the part's user path (cycle-time rule 2(d)): its child studio process is killed after the run stopped by time.
    foreach(_lt "resumed_stops_by_time;resumedStopsByTime" "reopen_sends_nothing;reopenSendsNothing" "resume_gives_new_time;resumeGivesNewTime"
                "free_model_words;freeModelWords" "kill_and_restart;killAndRestart"
                "first_run_offline_named;firstRunOfflineNamed" "time_stop_no_calls_left;timeStopNoCallsLeft")
        list(GET _lt 0 _lt_name)
        list(GET _lt 1 _lt_slot)
        add_test(NAME backlog.mg_4649.window_${_lt_name} COMMAND mg_studio_tests test_mg4649_loop_time ${_lt_slot})
        set_tests_properties(backlog.mg_4649.window_${_lt_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    if(TEST test_mg4649_loop_time)
        set_tests_properties(test_mg4649_loop_time PROPERTIES TIMEOUT 900)
    endif()
    if(TEST test_mg4765_resume_model)
        set_tests_properties(test_mg4765_resume_model PROPERTIES TIMEOUT 900)
    endif()
    if(TEST test_mg4783_crash_says_sent)
        set_tests_properties(test_mg4783_crash_says_sent PROPERTIES TIMEOUT 1500)
    endif()
    if(TEST test_finding_audition)  # the glob's whole-program test drives the same transport
    endif()
    # MG-3050: the merge window names the parts that need another look. MG-3038: the inspector shows the album's id.
    add_test(NAME gui.merge.stale_parts_shown COMMAND mg_studio_tests test_studio_merge stalePartsShown)
    # MG-4159: the window's whole song brings chords, sections and settings; a track or bar range names what it leaves out.
    add_test(NAME backlog.mg4159.ac02_window COMMAND mg_studio_tests test_studio_merge wholeSongBringsAndNames)
    # MG-4159: every conflict answered "keep current" is a decision: the window writes the merge, as the command line does.
    add_test(NAME backlog.mg4159.ac03_window COMMAND mg_studio_tests test_studio_merge keepCurrentIsADecision)
    # MG-4263: "Active track only" names what stays in the draft before Merge, and the whole song brings it afterwards.
    add_test(NAME backlog.mg4263.ac01_window COMMAND mg_studio_tests test_studio_merge limitedThenWhole)
    # MG-4263: an item an older merge left behind can be left out again; a draft with a rest is removed only with its own yes.
    add_test(NAME backlog.mg4263.ac05_window COMMAND mg_studio_tests test_studio_merge leftBehindCanBeLeftAgain)
    # MG-4263: two limited merges in the window, the second undone: the whole song brings its note again.
    add_test(NAME backlog.mg4263.ac07_window COMMAND mg_studio_tests test_studio_merge undoneLimitedMergeComesBack)
    add_test(NAME backlog.mg4263.ac06_window COMMAND mg_studio_tests test_studio_storage leftOverChangesAskAgain)
    add_test(NAME gui.album.inspector_album_id COMMAND mg_studio_tests test_context_inspector albumIdShown)
    set_tests_properties(gui.merge.stale_parts_shown backlog.mg4159.ac02_window backlog.mg4159.ac03_window backlog.mg4263.ac01_window backlog.mg4263.ac05_window backlog.mg4263.ac06_window backlog.mg4263.ac07_window gui.album.inspector_album_id PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1385 section values in the Compare metrics panel: one ctest for the acceptance slot.
    add_test(NAME gui.compare_metrics.section_trajectory_unmeasured COMMAND mg_studio_tests test_compare_metrics_panel sectionTrajectoryUnmeasured)
    set_tests_properties(gui.compare_metrics.section_trajectory_unmeasured PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1414: the album panel's export writes the same bundle as `studio album export` (offscreen, scratch project).
    add_test(NAME gui.album_panel.export_matches_cli COMMAND mg_studio_tests test_album_panel exportMatchesCli)
    set_tests_properties(gui.album_panel.export_matches_cli PROPERTIES TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4154 (reading b): the panel and `midigenesis_ws album show` give a song's own values and name a difference from the plan.
    add_test(NAME gui.album_panel.song_values COMMAND mg_studio_tests test_album_panel songValues)
    set_tests_properties(gui.album_panel.song_values PROPERTIES TIMEOUT 600 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1420: the boundary cadence panel (select and jump) and the punch join view (both joins, empty scope undefined).
    foreach(_bc "gui.boundary_cadence.select_jumps;selectJumps" "gui.punch_join.boundary_leap;boundaryLeap")
        list(GET _bc 0 _bc_name)
        list(GET _bc 1 _bc_slot)
        add_test(NAME ${_bc_name} COMMAND mg_studio_tests test_boundary_cadence_panels ${_bc_slot})
        set_tests_properties(${_bc_name} PROPERTIES TIMEOUT 300 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-1386 beat and time axis of the timeline comparison: one ctest for the acceptance slot.
    add_test(NAME gui.timeline_compare.beat_and_time_views COMMAND mg_studio_tests test_timeline_compare_panel beatAndTimeViews)
    set_tests_properties(gui.timeline_compare.beat_and_time_views PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
