# the platform plan mg_evidence tests (MG-906 onward; tools/evidence). Included from tests/CMakeLists.txt. CTest names start
# with `evidence.` (label evidence) or `governance.` (label governance). Planted fixtures only; never the holdout.

# MG-906: skeleton (help, version, envelope, exit codes, canonical forms) and the Qt/network guard proof.
add_test(NAME evidence.r7_skeleton
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/skeleton"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_skeleton" -P "${CMAKE_CURRENT_LIST_DIR}/skeleton/skeleton.cmake")
set_tests_properties(evidence.r7_skeleton PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_skeleton: OK")
add_test(NAME governance.r7_evidence_no_qt
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_evidence_no_qt"
                 -P "${CMAKE_CURRENT_LIST_DIR}/no_qt.cmake")
set_tests_properties(governance.r7_evidence_no_qt PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_evidence_no_qt: OK")

# MG-907: equiv compare/export/report on planted pairs, the condition 9 real-shaped E35 pair and a planted git
# repository; equiv run refusals (all before any process starts) and old-vs-new runs with a stand-in runner.
add_test(NAME evidence.r7_equiv_compare
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/equiv"
                 "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_equiv_compare"
                 -P "${CMAKE_CURRENT_LIST_DIR}/equiv/compare.cmake")
set_tests_properties(evidence.r7_equiv_compare PROPERTIES LABELS evidence TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_equiv_compare: OK")
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_equiv_refuses_registered
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_equiv_refuses_registered"
                     -P "${CMAKE_CURRENT_LIST_DIR}/equiv/refuses.cmake")
    set_tests_properties(evidence.r7_equiv_refuses_registered PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_equiv_refuses_registered: OK")
    # MG-4730: a worktree of the evidence tools stays when a song would be lost with it. mg_repo_check answers that.
    add_test(NAME evidence.temporary_worktree_songs
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/temporary_worktree_songs"
                     -P "${CMAKE_CURRENT_LIST_DIR}/worktree_songs/worktree_songs.cmake")
    set_tests_properties(evidence.temporary_worktree_songs PROPERTIES LABELS evidence RUN_SERIAL TRUE TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "temporary_worktree_songs: OK")
    # MG-3810: `equiv run` and a prereg run refuse sealed entries before anything starts. Planted roots, stand-in
    # programs; the exit code of the script is the verdict.
    add_test(NAME evidence.sealed_equiv_run_refused
             COMMAND ${CMAKE_COMMAND} -DMODE=sealed "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/sealed_equiv_run_refused"
                     -P "${CMAKE_CURRENT_LIST_DIR}/equiv/refuses.cmake")
    foreach(_mg_sp entry script)
        add_test(NAME evidence.sealed_prereg_${_mg_sp}_refused
                 COMMAND ${CMAKE_COMMAND} -DMODE=${_mg_sp} "-DEXE=$<TARGET_FILE:mg_evidence>"
                         "-DPYTHON=${Python3_EXECUTABLE}"
                         "-DWORK=${CMAKE_BINARY_DIR}/evidence/sealed_prereg_${_mg_sp}_refused"
                         -P "${CMAKE_CURRENT_LIST_DIR}/sealed_prereg/sealed_prereg.cmake")
    endforeach()
    set_tests_properties(evidence.sealed_equiv_run_refused evidence.sealed_prereg_entry_refused
                         evidence.sealed_prereg_script_refused PROPERTIES LABELS evidence TIMEOUT 300)
endif()

# MG-908: registry check/write/order/reuse-key, selfcheck and transcript verify against the Python oracle
# (tests/evidence/registry/oracle.py over evidence.py and studio.py) on the repository's registry, planted registry
# defects, the MG-790 planted root and its eight defects, the slot binaries in development mode, the real E35 dev run
# folder and a session recorded against the real studio host; secret-like arguments refused. Logs: rows O1, O4, O6.
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_registry
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_registry"
                     -P "${CMAKE_CURRENT_LIST_DIR}/registry/registry.cmake")
    set_tests_properties(evidence.r7_registry PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_registry: OK")
endif()
# The refusal of a key-like word alone, also by `op` (MG-956): no Python, no studio program, so the gate can run it.
add_test(NAME evidence.key_like_word_refused
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/key_like_word_refused"
                 -P "${CMAKE_CURRENT_LIST_DIR}/registry/key_refusal.cmake")
set_tests_properties(evidence.key_like_word_refused PROPERTIES LABELS evidence TIMEOUT 300)
# selfcheck and transcript start the studio CLI (midigenesis_ws, a Qt target), so the Qt-free core build skips them.
if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis AND TARGET mg_repo_check
   AND TARGET midigenesis_ws)
    add_test(NAME evidence.r7_selfcheck
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DOBSERVER=$<TARGET_FILE:mg_repo_check>"
                     "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_selfcheck"
                     -P "${CMAKE_CURRENT_LIST_DIR}/registry/selfcheck.cmake")
    set_tests_properties(evidence.r7_selfcheck PROPERTIES LABELS evidence TIMEOUT 1800 PROCESSORS 2
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_selfcheck: OK")
    add_test(NAME evidence.r7_transcript
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_transcript"
                     -P "${CMAKE_CURRENT_LIST_DIR}/registry/transcript.cmake")
    set_tests_properties(evidence.r7_transcript PROPERTIES LABELS evidence TIMEOUT 900
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_transcript: OK")
endif()

# MG-914: freeze check|write|result-p on planted roots of a synthetic fixture (tests/evidence/freeze), pinned once from
# freeze.py (evidence.r7_freeze, no Python), and live against freeze.py on the same roots plus the repository (read-only
# check) and a copy of its freeze files (write) when Python is found (governance.r7_freeze_parity).
add_test(NAME evidence.r7_freeze
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/freeze"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_freeze" -P "${CMAKE_CURRENT_LIST_DIR}/freeze/freeze.cmake")
set_tests_properties(evidence.r7_freeze PROPERTIES LABELS evidence TIMEOUT 600 PASS_REGULAR_EXPRESSION "r7_freeze: OK")

# MG-915: preflight, result check|wording and deviations on a planted dev repository, planted results, result.md
# texts and run folders (tests/evidence/runner/plant), pinned once from run_experiment.py and evidence.py, plus the live
# oracle when Python is found (MODE live); the stand-in CLI answers `--version --json` from a planted version.json in
# temporary --bin-root/--dev-bin folders under the test's own work folder (research checklist 5.1). The E15 poller
# self-test starts its own loopback listener and bound-only socket children.
find_package(Git QUIET)
add_executable(mg_evidence_standin_cli "${CMAKE_CURRENT_LIST_DIR}/runner/standin_cli.cpp")
mg_apply_flags(mg_evidence_standin_cli)
# The 19 preflight cases plant a git repository each, so they run in five parts (-DSHARD=K/5) that the gate can hold.
foreach(_mg_r7 "evidence.r7_preflight|preflight|1/5" "evidence.r7_preflight.part2|preflight|2/5"
               "evidence.r7_preflight.part3|preflight|3/5" "evidence.r7_preflight.part4|preflight|4/5"
               "evidence.r7_preflight.part5|preflight|5/5" "evidence.r7_result_check|result,deviations|1/1")
    string(REPLACE "|" ";" _mg_r7 "${_mg_r7}")
    list(GET _mg_r7 0 _mg_r7_name)
    list(GET _mg_r7 1 _mg_r7_cases)
    list(GET _mg_r7 2 _mg_r7_shard)
    add_test(NAME ${_mg_r7_name}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTANDIN=$<TARGET_FILE:mg_evidence_standin_cli>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/runner" "-DCASES=${_mg_r7_cases}" "-DSHARD=${_mg_r7_shard}" "-DGIT=${GIT_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/${_mg_r7_name}" -P "${CMAKE_CURRENT_LIST_DIR}/runner/runner.cmake")
    set_tests_properties(${_mg_r7_name} PROPERTIES LABELS evidence TIMEOUT 600 PASS_REGULAR_EXPRESSION "r7_runner: OK")
endforeach()

# Owner decision 97 (phase 2 wave 0): self-tests of the one registered-run preflight (`mg_evidence run-preflight`,
# tools/evidence/run_preflight.h) for start, retry and resume on planted roots, profiles, cells, run-all journals and spend
# journals (no spend). tests/evidence/run_preflight/kept-checks.tsv maps each kept run check of the phase 2 list to the
# case that covers it. Label evidence: a tooling test, never a product gate step (the evidence. names are out of the gate).
add_test(NAME evidence.run_preflight_selftest
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTANDIN=$<TARGET_FILE:mg_evidence_standin_cli>"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}/run_preflight" "-DPLANT=${CMAKE_CURRENT_LIST_DIR}/runner/plant"
                 "-DGIT=${GIT_EXECUTABLE}" "-DPYTHON=${Python3_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/run_preflight_selftest"
                 -P "${CMAKE_CURRENT_LIST_DIR}/run_preflight/run_preflight.cmake")
# passes on its exit code: the script ends with FATAL_ERROR (exit 1) when any case fails
set_tests_properties(evidence.run_preflight_selftest PROPERTIES LABELS evidence TIMEOUT 900)
# MG-1743 (CAP-0272 AC-3): a registered start from a future freeze's record kept outside the root (bin_root from the
# record, no second worktree, the root left clean, refusals); the same script's freeze-record cases only, stand-in CLI.
add_test(NAME backlog.cap_0272.ac03_run_from_freeze_record
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTANDIN=$<TARGET_FILE:mg_evidence_standin_cli>"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}/run_preflight" "-DPLANT=${CMAKE_CURRENT_LIST_DIR}/runner/plant"
                 "-DGIT=${GIT_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/run_from_freeze_record" -DCASES=freeze_record
                 -P "${CMAKE_CURRENT_LIST_DIR}/run_preflight/run_preflight.cmake")
# passes on its exit code (FATAL_ERROR when any case fails), like evidence.run_preflight_selftest
set_tests_properties(backlog.cap_0272.ac03_run_from_freeze_record PROPERTIES LABELS evidence TIMEOUT 900)
# MG-1335 (CAP-0049 AC-1): the run command refuses a paid run on a wrong or dirty build before an entry starts; the same script's
# paid_run_build cases only (stand-in CLI, planted profile, journal and runner; nothing is sent).
add_test(NAME backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTANDIN=$<TARGET_FILE:mg_evidence_standin_cli>"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}/run_preflight" "-DPLANT=${CMAKE_CURRENT_LIST_DIR}/runner/plant"
                 "-DGIT=${GIT_EXECUTABLE}" "-DPYTHON=${Python3_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap0049_paid_run_build"
                 -DCASES=paid_run_build -P "${CMAKE_CURRENT_LIST_DIR}/run_preflight/run_preflight.cmake")
set_tests_properties(backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build PROPERTIES LABELS evidence TIMEOUT 900)
# MG-963 T015: the old Python runner for the parity tests is run_experiment.py of the oracle export (scripts/experiments at the revision in
# tests/r6/runner/slim/old_rev.txt, main before MG-963); the repository's run_experiment.py forwards to
# mg_evidence and is only the new side's analysis-step host.
file(STRINGS "${PROJECT_SOURCE_DIR}/tests/r6/runner/slim/old_rev.txt" MG_R7_ORACLE_RUNNER_REV LIMIT_COUNT 1)
set(MG_R7_ORACLE_RUNNER "${CMAKE_BINARY_DIR}/evidence/r7-oracle/runner")
add_test(NAME evidence.r7_oracle_runner
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_RUNNER_REV}
                 "-DOUT=${MG_R7_ORACLE_RUNNER}" -DPATH=scripts/experiments "-DREPO=${PROJECT_SOURCE_DIR}"
                 -DNAME=r7_oracle_runner -P "${CMAKE_CURRENT_LIST_DIR}/entries/oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_runner PROPERTIES LABELS evidence TIMEOUT 300 FIXTURES_SETUP r7_oracle_runner
                     PASS_REGULAR_EXPRESSION "r7_oracle_runner: OK")
if(Python3_EXECUTABLE)
    # MG-769 amendment 001 (FZ-01 F1-F5, FZ-02 safeguard 5): registered runs take only the frozen mg_evidence and
    # poller; the freeze records them and refuses a foreign make program; planted inputs only.
    add_test(NAME evidence.r6_fz01_freeze_tools
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTANDIN=$<TARGET_FILE:mg_evidence_standin_cli>"
                     "-DOBSERVER=$<TARGET_FILE:mg_repo_check>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/runner" "-DREPO=${PROJECT_SOURCE_DIR}" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DGIT=${GIT_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r6_fz01_freeze_tools"
                     -P "${CMAKE_CURRENT_LIST_DIR}/freeze_tools/freeze_tools.cmake")
    # MG-4181: not RUN_SERIAL. Its check-only verdict reads git status of the source tree, but the check accepts either
    # outcome, so a file of another test cannot fail it; everything else is in its own work folder.
    set_tests_properties(evidence.r6_fz01_freeze_tools PROPERTIES LABELS evidence TIMEOUT 900
                         PASS_REGULAR_EXPRESSION "fz01_freeze_tools: OK")
    # MG-769 amendment 001 (research certificate B): `mg_evidence freeze-env` on a planted root under TEMP.
    add_test(NAME evidence.r6_freeze_env
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DGIT=${GIT_EXECUTABLE}" -P "${CMAKE_CURRENT_LIST_DIR}/freeze_env/freeze_env.cmake")
    set_tests_properties(evidence.r6_freeze_env PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "r6_freeze_env: OK")
endif()
# sha256 and lane-files (tools/evidence/hash_commands.cpp, the study400 scripts' hashing and pinned listing): raw git
# blob hashes under core.autocrlf=true, and a planted holdout folder never listed, read or hashed.
if(GIT_EXECUTABLE)
    add_test(NAME evidence.r7_sha256_lane_files
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DGIT=${GIT_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_sha256_lane_files" -P "${CMAKE_CURRENT_LIST_DIR}/hash/hash.cmake")
    set_tests_properties(evidence.r7_sha256_lane_files PROPERTIES LABELS evidence TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "r7_sha256_lane_files: OK")
    # MG-1329 (CAP-0043 AC-3, AC-4): `mg_evidence secret-sweep` on planted repositories: its count against git's own list
    # of names, a key in a binary-named file, skips that make the result incomplete, and no path that names a holdout.
    foreach(_mg1329_case count one_command)
        set(_mg1329_name backlog.cap_0043.ac03_run_final_secret_sweep_file_count)
        if(_mg1329_case STREQUAL one_command)
            set(_mg1329_name backlog.cap_0043.ac04_run_final_secret_sweep_one_command)
        endif()
        add_test(NAME ${_mg1329_name}
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DGIT=${GIT_EXECUTABLE}" "-DCASE=${_mg1329_case}"
                         "-DWORK=${CMAKE_BINARY_DIR}/evidence/secret_sweep_${_mg1329_case}" -P "${CMAKE_CURRENT_LIST_DIR}/secret_sweep/secret_sweep.cmake")
        set_tests_properties(${_mg1329_name} PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "secret_sweep: OK ${_mg1329_case}")
    endforeach()
endif()
# MG-1198 (FR-009): RUN_SERIAL kept. The self-test shares no file, port or key (its children listen on ephemeral
# loopback ports and it reads the connection tables only for its own child process ids), but it samples those tables
# on a timer: in the 2026-12-16 proof at -j 24 beside a running gate, repetition 7 of 20 missed the bound-only socket
# ("did not see a bound endpoint, 24 samples, 2 bound sweeps"). Running alone keeps its sampling window.
add_test(NAME evidence.r7_endpoint_poller COMMAND mg_evidence_poll self-test)
set_tests_properties(evidence.r7_endpoint_poller PROPERTIES LABELS evidence TIMEOUT 600 RUN_SERIAL TRUE
                     PASS_REGULAR_EXPRESSION "\"outcome\": \"(passed|not_supported)\"")

# MG-916: build check|freeze --check-only against evidence.py on planted git repositories, and the cli.md generator.
# mg_core_tests (the runner holding r6_studio_catalog_check) is created after this file, by mg_finalize_test_runners.
set(_mg916_cli "-DCLI=ON" "-DTESTS_EXE=$<TARGET_FILE:mg_core_tests>")
if(TARGET midigenesis_ws)
    list(APPEND _mg916_cli "-DWS_EXE=$<TARGET_FILE:midigenesis_ws>")
endif()
add_test(NAME evidence.r7_build_record
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/build_record"
                 "-DGIT=${GIT_EXECUTABLE}" ${_mg916_cli} "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_build_record"
                 -P "${CMAKE_CURRENT_LIST_DIR}/build_record/build_record.cmake")
set_tests_properties(evidence.r7_build_record PROPERTIES LABELS evidence TIMEOUT 600 PASS_REGULAR_EXPRESSION "r7_build_record: OK")

# MG-3586: E43's validity_levels.json new version is pinned beside the kept old hash, the old hash names the real
# previous file, and only MG-1253's three changes differ (read-only; judged by exit code). The planted test proves four
# faults are refused.
foreach(_mg3586_mode check planted)
    set(_mg3586_name evidence.mg3586_e43_fixture)
    if(_mg3586_mode STREQUAL "planted")
        set(_mg3586_name evidence.mg3586_e43_fixture_planted)
    endif()
    add_test(NAME ${_mg3586_name}
             COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DGIT=${GIT_EXECUTABLE}" "-DMODE=${_mg3586_mode}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/mg3586_${_mg3586_mode}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/mg3586_e43_fixture/mg3586_e43_fixture.cmake")
    set_tests_properties(${_mg3586_name} PROPERTIES LABELS evidence TIMEOUT 120)
endforeach()

# MG-3585: the evidence-build record for build inputs changed after EBR-007 matches its build, and the frozen MG-769
# record is byte-unchanged (read-only; judged by exit code). The planted test proves four faults are refused.
foreach(_mg3585_mode check planted)
    set(_mg3585_name evidence.mg3585_record)
    if(_mg3585_mode STREQUAL "planted")
        set(_mg3585_name evidence.mg3585_record_planted)
    endif()
    add_test(NAME ${_mg3585_name}
             COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DGIT=${GIT_EXECUTABLE}" "-DMODE=${_mg3585_mode}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/mg3585_${_mg3585_mode}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/mg3585_record/mg3585_record.cmake")
    set_tests_properties(${_mg3585_name} PROPERTIES LABELS evidence TIMEOUT 120)
endforeach()

# MG-951/952: `mg_evidence run --entry` against run_experiment.py (the oracle) on planted roots: every Context route,
# the planted fixture entries, preflight and result faults, the prereg form; byte-equal run folders (tests/r6/r7).
# MG-1083c2 (Round 8): evidence.r7_run_entry, evidence.r7_run_rendering and research.r7_runner_context
# (tests/r6/experiments.cmake) converted from tests/r6/r7/run_entry_check.py, run_rendering_check.py and
# test_runner_context.py to the C++ program r7_run_harness (same names, labels, timeouts, RUN_SERIAL, environment,
# fixture and pass/fail lines; assertion maps in specs/1083c2-mg-1083c2-run-entry-family-d-tests-converted/evidence/).
# The oracle export stays the old side; the planted analyses (run_routes_analysis.py, the stand-in texts) stay Python.
if(Python3_EXECUTABLE)
    mg_r7_converted_test(
        NAME evidence.r7_run_*
        PROGRAM r7_run_harness RUNNER mg_core_tests
        SOURCES "${PROJECT_SOURCE_DIR}/tests/r6/r7/run_harness.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${PROJECT_SOURCE_DIR}/tests/r6/runner/fixtures" "${PROJECT_SOURCE_DIR}/tests/r6/r7/run_routes_analysis.py"
        OLD_HARNESS tests/r6/r7/run_entry_check.py
        SUBPROCESS_SCRIPTS scripts/experiments/freeze.py scripts/experiments/run_experiment.py)
endif()
if(Python3_EXECUTABLE AND TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp AND TARGET midigenesis_studio_core
   AND TARGET midigenesis)
    add_test(NAME evidence.r7_run_entry
             COMMAND mg_core_tests r7_run_harness --case run_entry
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     --standin "$<TARGET_FILE:mg_evidence_standin_cli>"
                     --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${GIT_EXECUTABLE}")
    # MG-4181: not RUN_SERIAL. Since 3d549f6a99 git status is read only in a planted folder that is its own repository,
    # never in the source tree (the cause of the failure behind 1b7dc3fdc).
    set_tests_properties(evidence.r7_run_entry PROPERTIES LABELS evidence TIMEOUT 1800
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen;MG_R7_ORACLE_RUNNER=${MG_R7_ORACLE_RUNNER}"
                         FIXTURES_REQUIRED r7_oracle_runner PASS_REGULAR_EXPRESSION "r7_run_entry: OK")
    # MG-3154 T011: the kept-songs checks of the two runners alone, in the gate (two songs of one name, a second run at the
    # same time, the arm, unit, seed and model columns).
    add_test(NAME backlog.mg_3154.ac01_runner_keeps_first_songs
             COMMAND mg_core_tests r7_run_harness --case kept_songs
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${GIT_EXECUTABLE}")
    set_tests_properties(backlog.mg_3154.ac01_runner_keeps_first_songs PROPERTIES LABELS evidence TIMEOUT 600
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen;MG_R7_ORACLE_RUNNER=${MG_R7_ORACLE_RUNNER}"
                         FIXTURES_REQUIRED r7_oracle_runner PASS_REGULAR_EXPRESSION "r7_kept_songs: OK"
                         FAIL_REGULAR_EXPRESSION "r7_kept_songs: FAILED")
    # MG-5372: a song that can't be entered in the index, or can't be copied, ends the run and is named.
    add_test(NAME backlog.mg_5372.ac01_evidence_names_song
             COMMAND mg_core_tests r7_run_harness --case index_failure
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${GIT_EXECUTABLE}")
    set_tests_properties(backlog.mg_5372.ac01_evidence_names_song PROPERTIES LABELS evidence TIMEOUT 600
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen;MG_R7_ORACLE_RUNNER=${MG_R7_ORACLE_RUNNER}"
                         FIXTURES_REQUIRED r7_oracle_runner PASS_REGULAR_EXPRESSION "r7_index_failure: OK"
                         FAIL_REGULAR_EXPRESSION "r7_index_failure: FAILED")
    add_test(NAME evidence.r7_run_rendering
             COMMAND mg_core_tests r7_run_harness --case run_rendering
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${GIT_EXECUTABLE}")
    set_tests_properties(evidence.r7_run_rendering PROPERTIES LABELS evidence TIMEOUT 1800 FIXTURES_REQUIRED r7_oracle_runner
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen;MG_R7_ORACLE_RUNNER=${MG_R7_ORACLE_RUNNER}"
                         PASS_REGULAR_EXPRESSION "r7_run_rendering: OK"
                         FAIL_REGULAR_EXPRESSION "r7_run_rendering: FAIL")
    # MG-953: `mg_evidence cleanroom` against evidence.py cleanroom (compare pairs, dev clean rooms, planted failures)
    # MG-1083c5: evidence.r7_cleanroom and evidence.r7_run_all converted to `mg_core_tests r7_pipeline_harness` (declared
    # in tests/r6/experiments.cmake; assertion maps in specs/1083c5-mg-1083c5-cleanroom-run-all-family-d-tests-converted/).
    add_test(NAME evidence.r7_cleanroom
             COMMAND mg_core_tests r7_pipeline_harness --case cleanroom
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --midigenesis "$<TARGET_FILE:midigenesis>"
                     --studio-core "$<TARGET_FILE:midigenesis_studio_core>" --python "${Python3_EXECUTABLE}"
                     --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(evidence.r7_cleanroom PROPERTIES LABELS evidence TIMEOUT 900
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_cleanroom: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL ")
    # MG-954: `mg_evidence reproduce` against evidence.py reproduce on MG-823's planted root (reports byte for byte,
    # the run-of-record guard, committed hashes unchanged, planted failures)
    # MG-1083c3: converted to `mg_core_tests r7_repro_harness` (declared in tests/r6/experiments.cmake beside
    # r6_reproduce; assertion maps in specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/).
    add_test(NAME evidence.r7_reproduce
             COMMAND mg_core_tests r7_repro_harness --case reproduce
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --midigenesis "$<TARGET_FILE:midigenesis>"
                     --studio-core "$<TARGET_FILE:midigenesis_studio_core>" --python "${Python3_EXECUTABLE}"
                     --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(evidence.r7_reproduce PROPERTIES LABELS evidence TIMEOUT 900
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_reproduce: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL ")
    # MG-954 Part 2: `mg_evidence reproduce --track A|B|C [--causes FILE]` against reproduction-rules.md on the same
    # planted root (six planted track cases, the report unchanged by --track, refusals, one planted failing verdict)
    add_test(NAME evidence.r7_reproduce_tracks
             COMMAND mg_core_tests r7_repro_harness --case tracks
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --midigenesis "$<TARGET_FILE:midigenesis>"
                     --studio-core "$<TARGET_FILE:midigenesis_studio_core>" --python "${Python3_EXECUTABLE}"
                     --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(evidence.r7_reproduce_tracks PROPERTIES LABELS evidence TIMEOUT 900
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_reproduce_tracks: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL ")
    # MG-1162: `mg_evidence reproduce label` on planted legs (every origin and outcome label, the patched and claim
    # refusals, the conflict flag, byte-compared records, two runs each)
    add_test(NAME evidence.reproduce_labels
             COMMAND ${CMAKE_COMMAND} "-DMG_EVIDENCE=$<TARGET_FILE:mg_evidence>"
                     "-DCASES=${CMAKE_CURRENT_LIST_DIR}/reproduce_labels" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DSCRATCH=${CMAKE_BINARY_DIR}/test-temp/evidence.reproduce_labels"
                     -P "${CMAKE_CURRENT_LIST_DIR}/reproduce_labels.cmake")
    set_tests_properties(evidence.reproduce_labels PROPERTIES LABELS evidence TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "reproduce_labels.cmake: all cases ok")
    # MG-955: `mg_evidence release assemble|check` against evidence.py release on MG-826's planted root (manifest,
    # README and outputs byte for byte, planted assemble failures and check cases, refs unchanged)
    add_test(NAME evidence.r7_release
             COMMAND mg_core_tests r7_repro_harness --case release
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --midigenesis "$<TARGET_FILE:midigenesis>"
                     --studio-core "$<TARGET_FILE:midigenesis_studio_core>" --python "${Python3_EXECUTABLE}"
                     --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(evidence.r7_release PROPERTIES LABELS evidence TIMEOUT 900
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_release: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL ")
    # MG-950: `mg_evidence run-all` against evidence.py run-all (dry-run plan of the registry, planted pipeline root,
    # journal cases); a run stopped at every point is evidence.run_all_stopped_* in tests/r6/experiments.cmake.
    add_test(NAME evidence.r7_run_all
             COMMAND mg_core_tests r7_pipeline_harness --case run_all
                     --mg-evidence "$<TARGET_FILE:mg_evidence>" --midigenesis "$<TARGET_FILE:midigenesis>"
                     --studio-core "$<TARGET_FILE:midigenesis_studio_core>" --python "${Python3_EXECUTABLE}"
                     --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(evidence.r7_run_all PROPERTIES LABELS evidence TIMEOUT 1800
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_run_all: OK")
endif()

# MG-912: results write/check and cards fold/check against evidence.py on planted roots (oracle.py per folder).
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_results
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_results" -P "${CMAKE_CURRENT_LIST_DIR}/results/results.cmake")
    set_tests_properties(evidence.r7_results PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_results: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_results: FAILED")
endif()
if(Python3_EXECUTABLE AND TARGET midigenesis_ws)
    add_test(NAME evidence.r7_cards
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTUDIO=$<TARGET_FILE:midigenesis_ws>"
                     "-DPYTHON=${Python3_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_cards"
                     -P "${CMAKE_CURRENT_LIST_DIR}/cards/cards.cmake")
    set_tests_properties(evidence.r7_cards PROPERTIES LABELS evidence TIMEOUT 3600
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_cards: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_cards: FAILED")
endif()

# MG-910: bundle write/verify/compare and lineage write/query/check against evidence.py (bundle/oracle.py).
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_bundle
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_bundle" -P "${CMAKE_CURRENT_LIST_DIR}/bundle/bundle.cmake")
    set_tests_properties(evidence.r7_bundle PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_bundle: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_bundle: FAILED")
endif()

# MG-911: claims holm/table and tables render/drift against evidence.py (claims/oracle.py).
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_claims
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_claims" -P "${CMAKE_CURRENT_LIST_DIR}/claims/claims.cmake")
    set_tests_properties(evidence.r7_claims PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_claims: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_claims: FAILED")
endif()

# the platform plan M1 entry migrations (MG-930..934): oracle exports, equivalence and entry-command tests.
include("${CMAKE_CURRENT_LIST_DIR}/entries/CMakeLists.txt")

# MG-956..959 (the platform plan OC): `mg_evidence op` against `studio.py op` (the oracle; since MG-963 the studio.py of the
# evidence.r7_oracle_runner export, the repository's forwards to mg_evidence) on development inputs; the two tools
# run the same steps one after the other at the same paths. plan, transcript and replay start the studio hosts (Qt
# targets), so the Qt-free core build skips them; new-experiment needs Python only.
# MG-1083c1 (Round 8): converted from tests/r6/r7/op_check.py to the C++ program r7_op_harness (same names, labels,
# timeouts, environment, fixture and pass/fail lines; assertion map in
# specs/1083c1-mg-1083c1-op-family-d-tests-converted/evidence/). The oracle export stays the old side.
if(Python3_EXECUTABLE)
    mg_r7_converted_test(
        NAME evidence.r7_op_*
        PROGRAM r7_op_harness RUNNER mg_core_tests
        SOURCES "${PROJECT_SOURCE_DIR}/tests/r6/r7/op_harness.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${PROJECT_SOURCE_DIR}/tests/r6/runner/fixtures"
        OLD_HARNESS tests/r6/r7/op_check.py
        SUBPROCESS_SCRIPTS scripts/experiments/freeze.py)
endif()
if(Python3_EXECUTABLE AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mg_op plan transcript replay)
        add_test(NAME evidence.r7_op_${_mg_op}
                 COMMAND mg_core_tests r7_op_harness --case ${_mg_op}
                         --evidence "$<TARGET_FILE:mg_evidence>" --bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
                         --work "${CMAKE_BINARY_DIR}/evidence/r7_op_${_mg_op}"
                         --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}")
        set_tests_properties(evidence.r7_op_${_mg_op} PROPERTIES LABELS evidence TIMEOUT 1800
                             FIXTURES_REQUIRED r7_oracle_runner
                             ENVIRONMENT "QT_QPA_PLATFORM=offscreen;MG_R7_ORACLE_RUNNER=${MG_R7_ORACLE_RUNNER}"
                             PASS_REGULAR_EXPRESSION "r7_op_${_mg_op}: OK"
                             FAIL_REGULAR_EXPRESSION "FAIL |r7_op_${_mg_op}: FAILED")
    endforeach()
endif()
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_op_new_experiment
             COMMAND mg_core_tests r7_op_harness --case new-experiment
                     --evidence "$<TARGET_FILE:mg_evidence>" --work "${CMAKE_BINARY_DIR}/evidence/r7_op_new_experiment"
                     --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}")
    set_tests_properties(evidence.r7_op_new_experiment PROPERTIES LABELS evidence TIMEOUT 600
                         FIXTURES_REQUIRED r7_oracle_runner ENVIRONMENT "MG_R7_ORACLE_RUNNER=${MG_R7_ORACLE_RUNNER}"
                         PASS_REGULAR_EXPRESSION "r7_op_new_experiment: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_op_new_experiment: FAILED")
endif()
# MG-1110: the brief overlap audit (mg_evidence audit measure | overlap | fingerprint) on dev fixtures: rules file by
# sha256, research goldens (text and motif), counts-only report, keyed hashes with no key leak, corpus forms.
foreach(_mg_audit rules text motif report key corpus)
    add_test(NAME evidence.r8_audit_${_mg_audit}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/audit"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_audit_${_mg_audit}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DPY=${Python3_EXECUTABLE}" -DMODE=${_mg_audit} -P "${CMAKE_CURRENT_LIST_DIR}/audit/audit.cmake")
    set_tests_properties(evidence.r8_audit_${_mg_audit} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()
# MG-1042: typed kit definitions (mg_evidence kit validate | migrate | map | scaffold) on dev fixtures; each test passes
# on its exit status.
foreach(_mg_kit valid invalid version migrate map nodocs scaffold)
    add_test(NAME evidence.r8_kit_def_${_mg_kit}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_def_${_mg_kit}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     -DMODE=${_mg_kit} -P "${CMAKE_CURRENT_LIST_DIR}/kit/kit.cmake")
    set_tests_properties(evidence.r8_kit_def_${_mg_kit} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()
# MG-1043: kit operation registry, plan, run, parity, overhead (mg_evidence kit operations | plan | run | parity |
# overhead) on dev fixtures, with the planted child mg_kit_fake_child; each test passes on its exit status.
add_executable(mg_kit_fake_child "${CMAKE_CURRENT_LIST_DIR}/kit/fake_child/fake_child.cpp")
mg_apply_flags(mg_kit_fake_child)
foreach(_mg_kit plan modes env generate child parity cancel overhead catalog)
    add_test(NAME evidence.r8_kit_ops_${_mg_kit}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DCHILD=$<TARGET_FILE:mg_kit_fake_child>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_ops_${_mg_kit}"
                     -DMODE=${_mg_kit} -P "${CMAKE_CURRENT_LIST_DIR}/kit/run.cmake")
    set_tests_properties(evidence.r8_kit_ops_${_mg_kit} PROPERTIES LABELS evidence TIMEOUT 600)
endforeach()
# MG-1044: kit attempt records (mg_evidence kit lineage | verify | sanitize | recover | curate | replay | fidelity) on
# planted records (tests/evidence/kit/records/, hand-written expected verdicts) and dev runs; exit status only.
foreach(_mg_rec lineage verify sanitize recover curate replay fidelity_s8 fidelity_s9 seed_request refusal)
    add_test(NAME evidence.r8_kit_rec_${_mg_rec}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_rec_${_mg_rec}" -DMODE=${_mg_rec}
                     -P "${CMAKE_CURRENT_LIST_DIR}/kit/records.cmake")
    set_tests_properties(evidence.r8_kit_rec_${_mg_rec} PROPERTIES LABELS evidence TIMEOUT 600)
endforeach()
# MG-1045: kit paired checks and the blind listening packet (mg_evidence kit check | compare | paired | packet) on
# planted SMF listings (tests/evidence/kit/verify/, hand tables of rev10 S-1/S-2) turned into bytes by the test helper
# mg_kit_hex2bin (no product code writes the goldens); exit status only.
add_executable(mg_kit_hex2bin "${CMAKE_CURRENT_LIST_DIR}/kit/hex2bin/hex2bin.cpp")
mg_apply_flags(mg_kit_hex2bin)
foreach(_mg_ver check roundtrip compare paired faults packet boundary)
    add_test(NAME evidence.r8_kit_ver_${_mg_ver}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DHEX2BIN=$<TARGET_FILE:mg_kit_hex2bin>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_ver_${_mg_ver}"
                     -DMODE=${_mg_ver} -P "${CMAKE_CURRENT_LIST_DIR}/kit/verify.cmake")
    set_tests_properties(evidence.r8_kit_ver_${_mg_ver} PROPERTIES LABELS evidence TIMEOUT 600)
endforeach()
# MG-1103: the 0 USD negative and positive controls (mg_evidence kit controls generate | compare). The product leg is
# mg_evidence; the oracle leg is MG-1102's mg_oracle_lock, run as a separate process on the generated files (the
# generator links no oracle code, evidence.r8_kit_ctl_boundary). n1n3, n2n4, p1p2 and expect need research's fixtures
# (tests/evidence/kit/controls/briefs, briefs/p2, expect) and print "SKIPPED:" until they are committed: CTest then
# lists them as not run, never as passed. Exit status otherwise.
foreach(_mg_ctl n1n3 n2n4 p1p2 expect boundary dev)
    add_test(NAME evidence.r8_kit_ctl_${_mg_ctl}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DORACLE=$<TARGET_FILE:mg_oracle_lock>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_ctl_${_mg_ctl}"
                     -DMODE=${_mg_ctl} -P "${CMAKE_CURRENT_LIST_DIR}/kit/controls.cmake")
    set_tests_properties(evidence.r8_kit_ctl_${_mg_ctl} PROPERTIES LABELS evidence TIMEOUT 600 SKIP_REGULAR_EXPRESSION "SKIPPED:")
endforeach()
# MG-1046: kit dev corpus, regress, promotion record and grouped report on the shipped dev corpus kit-dev v1, a planted
# v2 and planted records; the test executable mg_evidence_kit_planted adds the test-only operation planted_boundary/1
# (never in the shipped catalog). Exit status only.
add_executable(mg_evidence_kit_planted "${CMAKE_CURRENT_LIST_DIR}/kit/promote/planted_main.cpp")
target_link_libraries(mg_evidence_kit_planted PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_kit_planted)
foreach(_mg_prom corpus determinism regress record drift)
    add_test(NAME evidence.r8_kit_prom_${_mg_prom}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPLANTED=$<TARGET_FILE:mg_evidence_kit_planted>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit" "-DRES=${PROJECT_SOURCE_DIR}/resources/kit"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_prom_${_mg_prom}" -DMODE=${_mg_prom}
                     -P "${CMAKE_CURRENT_LIST_DIR}/kit/promote.cmake")
    set_tests_properties(evidence.r8_kit_prom_${_mg_prom} PROPERTIES LABELS evidence TIMEOUT 600)
endforeach()

# MG-1017 (the refactor plan F36): mg_evidence sources check (keys, recount, cache, claims, privacy, equivalence with
# citations.py, caller dispositions, no network library).
include("${CMAKE_CURRENT_LIST_DIR}/sources/CMakeLists.txt")
include("${CMAKE_CURRENT_LIST_DIR}/drift_markers/CMakeLists.txt")  # MG-1933
# MG-1069: recipe lifecycle decisions (mg_evidence kit recipe-decide | recipe-callers, midigenesis recipes status) on run
# folders composed by the test from the built-in recipes; every composed file is also checked by mg_oracle_recipe;
# exit status only.
if(TARGET midigenesis)
    foreach(_mg_rcp promote refusals status pair retire)
        add_test(NAME evidence.r8_kit_recipe_${_mg_rcp}
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DMG=$<TARGET_FILE:midigenesis>"
                         "-DORACLE=$<TARGET_FILE:mg_oracle_recipe>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit"
                         "-DEXPECT=${PROJECT_SOURCE_DIR}/tests/fixtures/recipes/first-sketch-expect.json"
                         "-DCUSTOM=${PROJECT_SOURCE_DIR}/tests/fixtures/recipes/custom_valid.json"
                         "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_recipe_${_mg_rcp}" -DMODE=${_mg_rcp}
                         -P "${CMAKE_CURRENT_LIST_DIR}/kit/recipes.cmake")
        set_tests_properties(evidence.r8_kit_recipe_${_mg_rcp} PROPERTIES LABELS evidence TIMEOUT 600)
    endforeach()
endif()

# MG-1150: NE6' pair driver (label ne6).
include("${CMAKE_CURRENT_LIST_DIR}/ne6/ne6.cmake")

# MG-1153: token-bound --check on planted fixtures (outcomes and hand-computed margins; input refusals).
foreach(_tb check refusals)
    if(_tb STREQUAL "check")
        set(_tb_name evidence.r8_token_bound)
        set(_tb_pass "r8_token_bound: OK")
    else()
        set(_tb_name evidence.r8_token_bound_refusals)
        set(_tb_pass "r8_token_bound_refusals: OK")
    endif()
    add_test(NAME ${_tb_name}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/token_bound"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_token_bound_${_tb}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/token_bound/${_tb}.cmake")
    set_tests_properties(${_tb_name} PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "${_tb_pass}")
endforeach()

# MG-1330 (CAP-0044, AC-4): the study writer's rows keep the cache-write tokens; a file or row without them is refused.
add_test(NAME backlog.cap_0044.ac04_study_logs_cache_write_tokens_per_re
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWRITER=$<TARGET_FILE:mg_core_tests>"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}/token_bound" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0044_cache_write"
                 -P "${CMAKE_CURRENT_LIST_DIR}/token_bound/cache_write.cmake")
set_tests_properties(backlog.cap_0044.ac04_study_logs_cache_write_tokens_per_re PROPERTIES LABELS evidence TIMEOUT 300)

# MG-1274: role-passk on planted records (hand-computed per-role report; input refusals).
foreach(_rp check refusals)
    if(_rp STREQUAL "check")
        set(_rp_name evidence.role_passk)
        set(_rp_pass "role_passk: OK")
    else()
        set(_rp_name evidence.role_passk_refusals)
        set(_rp_pass "role_passk_refusals: OK")
    endif()
    add_test(NAME ${_rp_name}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/role_passk"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/role_passk_${_rp}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/role_passk/${_rp}.cmake")
    set_tests_properties(${_rp_name} PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "${_rp_pass}")
endforeach()

# MG-1220..1224: Claude Code CLI experiment backend, group D (lane switch, backend fields and check, runbook).
include("${CMAKE_CURRENT_LIST_DIR}/cli_backend/cli_backend.cmake")

# MG-1062: the basic and context arms of selective regeneration as kit operations in a paired dev run, a planted
# register conflict recorded as failures, the basic arm's parameter refusal, and the anonymous listening pair.
# Registered again here: merges 7108f919b and 3b3b2ae87 dropped the registration of 2ddb610dc.
add_test(NAME evidence.kit_regen_arms
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/kit_regen_arms" -P "${CMAKE_CURRENT_LIST_DIR}/kit/regen_arms.cmake")
set_tests_properties(evidence.kit_regen_arms PROPERTIES LABELS evidence TIMEOUT 600)

# MG-1506: kit verify on split bundles, SHA256SUMS lists and sealed names; mg_kit_plant_bundle writes the planted bundle
# folders.
add_executable(mg_kit_plant_bundle "${CMAKE_CURRENT_LIST_DIR}/kit/records/plant_bundle.cpp")
target_link_libraries(mg_kit_plant_bundle PRIVATE mg_evidence_lib)
mg_apply_flags(mg_kit_plant_bundle)
foreach(_mg_rec bundle_parts sha256sums sealed_names)
    add_test(NAME evidence.kit_records_${_mg_rec}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPLANT=$<TARGET_FILE:mg_kit_plant_bundle>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/kit_records_${_mg_rec}"
                     -DMODE=${_mg_rec} -P "${CMAKE_CURRENT_LIST_DIR}/kit/records.cmake")
    set_tests_properties(evidence.kit_records_${_mg_rec} PROPERTIES LABELS evidence TIMEOUT 600)
endforeach()

# MG-2008: the file names in the manifests of a run (records by path, bundle manifest) have forward slashes, also when the
# folder is given with the separators of the system.
add_executable(mg_evidence_manifest_keys_test "${CMAKE_CURRENT_LIST_DIR}/manifest_keys/test_manifest_keys.cpp")
target_link_libraries(mg_evidence_manifest_keys_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_manifest_keys_test)
add_test(NAME evidence.manifest_forward_slashes
         COMMAND mg_evidence_manifest_keys_test "${CMAKE_BINARY_DIR}/evidence/manifest_keys")
set_tests_properties(evidence.manifest_forward_slashes PROPERTIES LABELS evidence TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "manifest_keys: OK")

# MG-1510: harmonise-compare on a planted eight-bar melody: several families of chord methods, and the refusal when only
# one family is left.
add_executable(mg_evidence_harmonise_test "${CMAKE_CURRENT_LIST_DIR}/harmonise/test_harmonise.cpp")
target_link_libraries(mg_evidence_harmonise_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_harmonise_test)
foreach(_mg_harm families one_family_refused)
    add_test(NAME evidence.harmonise_${_mg_harm}
             COMMAND mg_evidence_harmonise_test ${_mg_harm} "${CMAKE_BINARY_DIR}/evidence/harmonise_${_mg_harm}")
    set_tests_properties(evidence.harmonise_${_mg_harm} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()

# MG-3713: the translation fidelity comparator and runner on planted synthetic MIDI (16 loss categories, 7
# normalisations), member lists and a stubbed product binary (the test executable itself). Never reads a dataset.
add_executable(mg_evidence_fidelity_test "${CMAKE_CURRENT_LIST_DIR}/fidelity/test_fidelity.cpp")
target_link_libraries(mg_evidence_fidelity_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_fidelity_test)
# MG-3720: fidelity-run starts the product through mg_evidence_poll, passed as the third argument.
add_dependencies(mg_evidence_fidelity_test mg_evidence_poll)
foreach(_mg_fid compare members run)
    add_test(NAME evidence.fidelity_${_mg_fid} COMMAND mg_evidence_fidelity_test ${_mg_fid}
             "${PROJECT_SOURCE_DIR}/tests/fixtures/ai_verbs/funk-small.mgchart" "$<TARGET_FILE:mg_evidence_poll>")
    set_tests_properties(evidence.fidelity_${_mg_fid} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()
# MG-3727: every option a specs contract names for mg_evidence exists in the tool (planted folder; the repository's specs).
add_executable(mg_evidence_contract_options_test "${CMAKE_CURRENT_LIST_DIR}/contract_options/test_contract_options.cpp")
target_link_libraries(mg_evidence_contract_options_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_contract_options_test)
add_test(NAME evidence.contract_options_planted COMMAND mg_evidence_contract_options_test planted)
add_test(NAME evidence.contract_options_tree COMMAND mg_evidence_contract_options_test tree
         "${PROJECT_SOURCE_DIR}/specs" "${PROJECT_SOURCE_DIR}/tools/evidence/contract_options_known.txt")
set_tests_properties(evidence.contract_options_planted evidence.contract_options_tree PROPERTIES LABELS evidence TIMEOUT 120)
# MG-3708: groove-reference list|stats on a synthetic info.csv, synthetic kit songs and planted part-mode tables.
add_executable(mg_evidence_groove_reference_test "${CMAKE_CURRENT_LIST_DIR}/groove_reference/test_groove_reference.cpp")
target_link_libraries(mg_evidence_groove_reference_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_groove_reference_test)
add_test(NAME evidence.groove_reference
         COMMAND mg_evidence_groove_reference_test "${CMAKE_BINARY_DIR}/evidence/groove_reference")
set_tests_properties(evidence.groove_reference PROPERTIES LABELS evidence TIMEOUT 300)

# MG-3587: the new validity cards and summary version (2f8f8241e) held read-only: the fold index lists exactly the
# card-results files on disk with their digests; the committed metric cards equal the shipped renderer's output from
# those files; previous-untested-1488/ equals its content at 2f8f8241e; the summary's rows, E41 standing and version
# trace to the cards by string comparison. The planted run refuses one fault per hold. Needs the studio CLI (Qt).
if(TARGET midigenesis_ws)
    foreach(_mg3587_mode check planted)
        set(_mg3587_name evidence.mg3587_validity_cards)
        if(_mg3587_mode STREQUAL "planted")
            set(_mg3587_name evidence.mg3587_validity_cards_planted)
        endif()
        add_test(NAME ${_mg3587_name}
                 COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DGIT=${GIT_EXECUTABLE}"
                         "-DSTUDIO=$<TARGET_FILE:midigenesis_ws>" "-DMODE=${_mg3587_mode}"
                         "-DWORK=${CMAKE_BINARY_DIR}/evidence/mg3587_${_mg3587_mode}"
                         -P "${CMAKE_CURRENT_LIST_DIR}/mg3587_validity_cards/mg3587_validity_cards.cmake")
        set_tests_properties(${_mg3587_name} PROPERTIES LABELS evidence TIMEOUT 300)
    endforeach()
endif()

# MG-3704: lakh-select and lakh-summary on a synthetic Lakh-shaped folder in a temporary folder outside every
# repository (the selection refuses an output folder inside a Git working tree). Never reads the real dataset.
add_executable(mg_evidence_lakh_test "${CMAKE_CURRENT_LIST_DIR}/lakh/test_lakh.cpp")
target_link_libraries(mg_evidence_lakh_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_lakh_test)
foreach(_mg_lakh select refusals summary)
    add_test(NAME evidence.lakh_${_mg_lakh} COMMAND mg_evidence_lakh_test ${_mg_lakh})
    set_tests_properties(evidence.lakh_${_mg_lakh} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()

# MG-3709: giga-select on a synthetic GigaMIDI-shaped folder and a synthetic Lakh folder in a temporary folder outside
# every repository (giga-select refuses an output folder inside a Git working tree). Never reads either real dataset.
add_executable(mg_evidence_giga_test "${CMAKE_CURRENT_LIST_DIR}/giga/test_giga.cpp")
target_link_libraries(mg_evidence_giga_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_giga_test)
foreach(_mg_giga select hash dedup refusals determinism)
    add_test(NAME evidence.giga_${_mg_giga} COMMAND mg_evidence_giga_test ${_mg_giga})
    set_tests_properties(evidence.giga_${_mg_giga} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()

# MG-3705: lakh-stats on synthetic inputs generated by the test (made-up ids, artists and values); never reads the Lakh
# dataset or MidiGenesis-tmp.
add_executable(mg_evidence_lakh_stats_test "${CMAKE_CURRENT_LIST_DIR}/lakh_stats/test_lakh_stats.cpp")
target_link_libraries(mg_evidence_lakh_stats_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_lakh_stats_test)
foreach(_mg_lakh_stats rules determinism no_per_song refusals)
    add_test(NAME evidence.lakh_stats_${_mg_lakh_stats} COMMAND mg_evidence_lakh_stats_test ${_mg_lakh_stats})
    set_tests_properties(evidence.lakh_stats_${_mg_lakh_stats} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()

# G004 (MG-1511, MG-1512, MG-1514, MG-1515, MG-1516): the musician commands of mg_evidence on planted factory song
# folders and charts (tests/evidence/musician/test_musician.cpp), one CTest per acceptance test name.
add_executable(mg_evidence_musician_test "${CMAKE_CURRENT_LIST_DIR}/musician/test_musician.cpp")
target_link_libraries(mg_evidence_musician_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_musician_test)
foreach(_mg_mus
        "backlog.cap_0169.ac03_export_batch_counts|export_batch_counts"
        "backlog.cap_0170.ac01_issue_report_keeps_excerpt|issue_report_keeps_excerpt"
        "backlog.cap_0171.ac01_section_source_and_deltas|section_source_and_deltas"
        "backlog.cap_0171.ac02_failed_run_cause_class|failed_run_cause_class"
        "backlog.cap_0171.ac04_cleanup_reports_space_keeps_reuse|cleanup_reports_space_keeps_reuse")
    string(REPLACE "|" ";" _mg_mus_pair "${_mg_mus}")
    list(GET _mg_mus_pair 0 _mg_mus_test)
    list(GET _mg_mus_pair 1 _mg_mus_case)
    add_test(NAME ${_mg_mus_test}
             COMMAND mg_evidence_musician_test ${_mg_mus_case} "${CMAKE_BINARY_DIR}/evidence/musician_${_mg_mus_case}")
    set_tests_properties(${_mg_mus_test} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()

# G005 (MG-1900, MG-2092): composite-rank on planted pools and the append-only attempt ledger with the lane switch.
add_test(NAME evidence.composite_resists_hack
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/g005/composite"
                 -P "${CMAKE_CURRENT_LIST_DIR}/g005/composite.cmake")
set_tests_properties(evidence.composite_resists_hack PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "composite_resists_hack: OK")
add_test(NAME backlog.cap_0488.ac01_append_attempt_attempt_ledger
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>"
                 "-DLANE=${CMAKE_CURRENT_LIST_DIR}/cli_backend/fixtures/lane"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/g005_attempt_ledger" -P "${CMAKE_CURRENT_LIST_DIR}/g005/ledger.cmake")
set_tests_properties(backlog.cap_0488.ac01_append_attempt_attempt_ledger PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "attempt ledger: OK")
# MG-1325 (CAP-0039): the no-network claim is labelled observed (capture) or declared; a double provider halt is reported
# and gets no third attempt.
add_test(NAME backlog.cap_0039.ac01_back_no_network_claim_egress_capture
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0039_network"
                 -P "${CMAKE_CURRENT_LIST_DIR}/g005/network_claim.cmake")
set_tests_properties(backlog.cap_0039.ac01_back_no_network_claim_egress_capture PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "network claim: OK")
add_test(NAME backlog.cap_0039.ac02_rerun_provider_halt_same_cell
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0039_halt"
                 -P "${CMAKE_CURRENT_LIST_DIR}/g005/double_halt.cmake")
set_tests_properties(backlog.cap_0039.ac02_rerun_provider_halt_same_cell PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "double halt: OK")
# MG-3800 (CAP-0039): a capture backs only the attempt it names, and only one attempt.
add_test(NAME backlog.cap_0039.ac03_capture_names_its_attempt
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0039_names"
                 -P "${CMAKE_CURRENT_LIST_DIR}/g005/capture_names.cmake")
set_tests_properties(backlog.cap_0039.ac03_capture_names_its_attempt PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "capture names: OK")
add_test(NAME backlog.cap_0039.ac04_capture_used_once
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0039_once"
                 -P "${CMAKE_CURRENT_LIST_DIR}/g005/capture_once.cmake")
set_tests_properties(backlog.cap_0039.ac04_capture_used_once PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "capture used once: OK")
# MG-1764: fresh private folder and cache per kit cell, and replay refusing another cell's receipt; the test executable
# mg_evidence_g005 adds the test-only operation cell_peek/1 (never in the shipped catalog).
add_executable(mg_evidence_g005 "${CMAKE_CURRENT_LIST_DIR}/g005/g005_main.cpp")
target_link_libraries(mg_evidence_g005 PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_g005)
add_test(NAME backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence_g005>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/g005"
                 "-DKIT=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/g005_cells"
                 -P "${CMAKE_CURRENT_LIST_DIR}/g005/cells.cmake")
set_tests_properties(backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "fresh isolated workspace: OK")
# MG-2084: run-all refuses a closure with a sealed or paid entry and run refuses a sealed or paid entry, reading only the
# status records, before anything is written (planted roots in the work folder; exit code is the verdict).
add_executable(mg_evidence_status_guard_test "${CMAKE_CURRENT_LIST_DIR}/status_guard/test_status_guard.cpp")
target_link_libraries(mg_evidence_status_guard_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_status_guard_test)
foreach(_mg_sg sealed paid single malformed)
    add_test(NAME evidence.status_guard_${_mg_sg}
             COMMAND mg_evidence_status_guard_test ${_mg_sg} "${CMAKE_BINARY_DIR}/evidence/status_guard_${_mg_sg}")
    set_tests_properties(evidence.status_guard_${_mg_sg} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()
# the dated sealed list (research ruling 2026-12-20): a planted copy of the committed file refuses E43/E63 and
# allows a normal entry; a missing or unreadable list refuses (fails closed)
add_test(NAME evidence.status_guard_list
         COMMAND mg_evidence_status_guard_test list "${CMAKE_BINARY_DIR}/evidence/status_guard_list"
                 "${PROJECT_SOURCE_DIR}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json")
set_tests_properties(evidence.status_guard_list PROPERTIES LABELS evidence TIMEOUT 300)

# MG-2082: history verify catches a body edit of any stored revision (in place or renamed to its new digest) through
# the whole ancestry, and history prov exports a verified title as PROV-JSON (planted store; exit code is the verdict).
add_executable(mg_evidence_history_test "${CMAKE_CURRENT_LIST_DIR}/history/test_history.cpp")
target_link_libraries(mg_evidence_history_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_history_test)
add_test(NAME backlog.cap_0484a.ac01_revision_history_tamper_evident
         COMMAND mg_evidence_history_test tamper "${CMAKE_BINARY_DIR}/evidence/history_tamper")
add_test(NAME evidence.history_prov COMMAND mg_evidence_history_test prov "${CMAKE_BINARY_DIR}/evidence/history_prov")
# MG-4168: --title also checks the revisions the title's pointer and trusted files name (planted: the present filter).
add_test(NAME evidence.history_title COMMAND mg_evidence_history_test title "${CMAKE_BINARY_DIR}/evidence/history_title")
set_tests_properties(backlog.cap_0484a.ac01_revision_history_tamper_evident evidence.history_prov evidence.history_title
                     PROPERTIES LABELS evidence TIMEOUT 300)

# MG-1807: copy-only backup into a private checkout, with stand-in keys, tokens, a large file and sealed, key and .git
# folders left out, listed and never entered.
add_test(NAME backlog.cap_0310.ac01_backup_copy_only_listed_exclusions
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/mg1807_backup"
                 -P "${CMAKE_CURRENT_LIST_DIR}/backup/backup.cmake")
set_tests_properties(backlog.cap_0310.ac01_backup_copy_only_listed_exclusions PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "backup check: OK")
# MG-1873: the base plan feasibility check (`kit base-check`) on synthetic scoped briefs: one compile at seed 0, codes
# only; one planted brief per code and the refusals. Exit status only.
add_test(NAME evidence.kit_base_check
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/kit_base_check" -P "${CMAKE_CURRENT_LIST_DIR}/kit/base_check.cmake")
set_tests_properties(evidence.kit_base_check PROPERTIES LABELS evidence TIMEOUT 600)
# MG-1874: `brief generate` / `brief check` against the F16 brief grammar v3 (test vector, determinism, refusals, one
# planted brief per rule V1-V8). Exit status only.
add_test(NAME evidence.brief_grammar
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/brief_grammar"
                 -P "${CMAKE_CURRENT_LIST_DIR}/brief/brief_grammar.cmake")
set_tests_properties(evidence.brief_grammar PROPERTIES LABELS evidence TIMEOUT 600)
# MG-1109: the scoped paid route as kit operations (scoped_s, scoped_w, scoped_s_nolock) on two synthetic dev briefs in
# the no-send modes dry_run and mock only (the transport spy; no test runs mode paid or reaches mg_real_run). The nolock
# mode compares D_lock with the MG-1102 oracle mg_oracle_lock. Exit status only.
foreach(_mg_sc dryrun pair nolock refusal repair records safety)
    add_test(NAME evidence.r8_kit_scoped_${_mg_sc}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DORACLE=$<TARGET_FILE:mg_oracle_lock>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/kit" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_kit_scoped_${_mg_sc}" -DMODE=${_mg_sc}
                     -P "${CMAKE_CURRENT_LIST_DIR}/kit/scoped.cmake")
    set_tests_properties(evidence.r8_kit_scoped_${_mg_sc} PROPERTIES LABELS evidence TIMEOUT 600)
endforeach()
# MG-1352 (CAP-0066): a content refusal is counted only from the provider's stop reason; HTTP failures and timeouts are
# provider failures; one outcome per song; a dispatch after a refusal is refused. Planted wire logs only.
add_test(NAME backlog.cap_0066.ac01_classify_content_refusal_api_stop_re
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0066_refusal"
                 -P "${CMAKE_CURRENT_LIST_DIR}/refusal_classes/refusal_classes.cmake")
set_tests_properties(backlog.cap_0066.ac01_classify_content_refusal_api_stop_re PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "refusal classes: OK")
# MG-1340 (CAP-0054): a paid one-shot arm's dry run is checked against its registration (arm, model, k plans per brief,
# seeds, no repair turn, a real no-send dry run, worst and cap in micro-dollars) before any send. Planted pairs only.
add_test(NAME backlog.cap_0054.ac01_check_paid_arm_d_registration
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/arm_registration"
                 "-DTOOLSRC=${PROJECT_SOURCE_DIR}/tools/evidence" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0054_arm_d"
                 -P "${CMAKE_CURRENT_LIST_DIR}/arm_registration/check.cmake")
set_tests_properties(backlog.cap_0054.ac01_check_paid_arm_d_registration PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "arm registration: OK")
# MG-1322 (CAP-0036): a mock campaign interrupted and resumed with kit run --resume --rerun-interrupted, checked with
# kit campaign-check (one result per cell, no finished cell run again, no cap passed, a planted full restart caught).
foreach(mode_test IN ITEMS "resume;ac01_resume_without_replay" "caps;ac02_campaign_caps" "restart;ac03_planted_full_restart")
    list(GET mode_test 0 mode)
    list(GET mode_test 1 name)
    add_test(NAME backlog.cap_0036.${name}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/campaign"
                     "-DKIT=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0036_${mode}" "-DMODE=${mode}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/campaign/campaign.cmake")
    set_tests_properties(backlog.cap_0036.${name} PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "campaign: OK")
endforeach()
# MG-1322: after a resume every cell has its own seed's output; a rerun cell whose preparation failed is not started.
# Exit status only.
foreach(mode_test IN ITEMS "seeds;campaign_seeds" "prepare;campaign_rerun_prepare")
    list(GET mode_test 0 mode)
    list(GET mode_test 1 name)
    add_test(NAME evidence.${name}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/campaign"
                     "-DKIT=${CMAKE_CURRENT_LIST_DIR}/kit" "-DWORK=${CMAKE_BINARY_DIR}/evidence/campaign_${mode}" "-DMODE=${mode}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/campaign/campaign.cmake")
    set_tests_properties(evidence.${name} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()

# MG-1324 (CAP-0038): record-scan finds keys, request ids, absolute paths and personal strings before a record leaves the
# private repository, naming only file, line and kind.
add_test(NAME backlog.cap_0038.ac01_scan_record_before_leaving_private_r
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0038_scan"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}/record_scan" -P "${CMAKE_CURRENT_LIST_DIR}/record_scan/record_scan.cmake")
set_tests_properties(backlog.cap_0038.ac01_scan_record_before_leaving_private_r PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "record scan: OK")
# MG-1324: what record-scan could not read completely is never reported as clean, and the leak forms its first version missed.
# Exit status only.
foreach(mode IN ITEMS unreadable personal_list utf16 compressed paths secrets names links colours length_bytes accented)
    add_test(NAME evidence.record_scan_${mode}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DHEX2BIN=$<TARGET_FILE:mg_kit_hex2bin>"
                     "-DSRC=${CMAKE_CURRENT_LIST_DIR}/record_scan" "-DWORK=${CMAKE_BINARY_DIR}/evidence/record_scan_${mode}"
                     -DMODE=${mode} -P "${CMAKE_CURRENT_LIST_DIR}/record_scan/not_clean.cmake")
    set_tests_properties(evidence.record_scan_${mode} PROPERTIES LABELS evidence TIMEOUT 300)
endforeach()
set_tests_properties(evidence.record_scan_unreadable PROPERTIES SKIP_REGULAR_EXPRESSION "SKIPPED:")

# MG-1354 (CAP-0068): bench-present marks endpoint model names as unverified claims and leaves replayed cells out of
# the total, on planted bench folders.
foreach(_mg_bp IN ITEMS "ac01;ac01_mark_compatible_endpoint_model_unver" "ac02;ac02_mark_replayed_cell_bench_record")
    list(GET _mg_bp 0 _mg_case)
    list(GET _mg_bp 1 _mg_name)
    add_test(NAME backlog.cap_0068.${_mg_name}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/bench_present"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0068_${_mg_case}" "-DCASE=${_mg_case}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/bench_present/bench_present.cmake")
    set_tests_properties(backlog.cap_0068.${_mg_name} PROPERTIES LABELS evidence TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "bench present ${_mg_case}: OK")
endforeach()

# MG-1350 (CAP-0064): cap-prefix checks that a capped run sent the uncapped run's requests unchanged up to its cap point.
add_test(NAME backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0064_prefix"
                 -P "${CMAKE_CURRENT_LIST_DIR}/cap_prefix/cap_prefix.cmake")
set_tests_properties(backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "cap prefix: OK")

# MG-1833 (CAP-0328 part 2): provenance-check compares a run's calls with its frozen plan and its models, effort and
# timeout with the registration, on synthetic fixtures; any drift is not_run provenance_mismatch.
add_test(NAME evidence.provenance_check
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/provenance"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/provenance_check" -P "${CMAKE_CURRENT_LIST_DIR}/provenance/provenance.cmake")
set_tests_properties(evidence.provenance_check PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "provenance_check: OK")

# MG-1326 (CAP-0040): job timing keeps queue, provider and write time apart (injected clock); job-timing check, record and
# show refuse provider time copied from the job total (planted records only, no provider).
add_executable(mg_evidence_job_timing_test "${CMAKE_CURRENT_LIST_DIR}/job_timing/test_job_timing.cpp")
target_link_libraries(mg_evidence_job_timing_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_job_timing_test)
add_test(NAME backlog.cap_0040.ac01_job_interval_contains_provider COMMAND mg_evidence_job_timing_test ac01)
add_test(NAME backlog.cap_0040.ac02_provider_source_distinct_when_unavailable COMMAND mg_evidence_job_timing_test ac02)
add_test(NAME backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0040"
                 -P "${CMAKE_CURRENT_LIST_DIR}/job_timing/check.cmake")
set_tests_properties(backlog.cap_0040.ac01_job_interval_contains_provider
                     backlog.cap_0040.ac02_provider_source_distinct_when_unavailable
                     backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider
                     PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "job timing: OK")

# MG-1334 (CAP-0048 AC-1): one spend stream per paid lane on planted streams, profiles and the stand-in CLI; passes on its
# exit code.
add_test(NAME backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTANDIN=$<TARGET_FILE:mg_evidence_standin_cli>"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}/spend_stream" "-DPLANT=${CMAKE_CURRENT_LIST_DIR}/runner/plant"
                 "-DGIT=${GIT_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/spend_stream"
                 -P "${CMAKE_CURRENT_LIST_DIR}/spend_stream/spend_stream.cmake")
set_tests_properties(backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg PROPERTIES LABELS evidence TIMEOUT 900)

# MG-1336 (CAP-0050): spend-reconcile on planted lanes against the test's own answer key; five planted reconcilers caught.
add_executable(mg_evidence_spend_reconcile_test "${CMAKE_CURRENT_LIST_DIR}/spend_reconcile/test_spend_reconcile.cpp")
target_link_libraries(mg_evidence_spend_reconcile_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_spend_reconcile_test)
foreach(_mg_sr ac01_cache_batch_billing_vs_tariff ac02_reconcile_billed_booked_held ac03_unanswered_apart_replay_neutral
               ac04_per_lane_sets_subtotals)
    string(SUBSTRING "${_mg_sr}" 0 4 _mg_sr_case)
    add_test(NAME backlog.cap_0050.${_mg_sr}
             COMMAND mg_evidence_spend_reconcile_test ${_mg_sr_case} "${CMAKE_BINARY_DIR}/evidence/cap_0050_${_mg_sr_case}")
    set_tests_properties(backlog.cap_0050.${_mg_sr} PROPERTIES LABELS evidence TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "spend_reconcile_test ${_mg_sr_case}: OK")
endforeach()
add_test(NAME evidence.spend_reconcile_cli
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/spend_reconcile"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/spend_reconcile_cli" -P "${CMAKE_CURRENT_LIST_DIR}/spend_reconcile/cli.cmake")
set_tests_properties(evidence.spend_reconcile_cli PROPERTIES LABELS evidence TIMEOUT 300)

# MG-4089, MG-5003, MG-5004: no bundle, hash, record or check from a part of a folder; each named file has its own hash in
# its lineage record. The faults come from a test hook; listing_denied takes away the right to list a folder of its own.
add_executable(mg_evidence_listing_test "${CMAKE_CURRENT_LIST_DIR}/listing/test_listing.cpp")
target_link_libraries(mg_evidence_listing_test PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence_listing_test)
foreach(_mg_list walks bundle lineage zip64)
    add_test(NAME evidence.listing_${_mg_list} COMMAND mg_evidence_listing_test ${_mg_list}
             "${PROJECT_SOURCE_DIR}/tests/r6/paper/lineage/fixtures/run")
    set_tests_properties(evidence.listing_${_mg_list} PROPERTIES LABELS evidence TIMEOUT 120)
endforeach()
add_test(NAME evidence.listing_denied
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/listing_denied"
                 -P "${CMAKE_CURRENT_LIST_DIR}/listing/denied.cmake")
set_tests_properties(evidence.listing_denied PROPERTIES LABELS evidence TIMEOUT 120 PASS_REGULAR_EXPRESSION "listing_denied: OK"
                     FAIL_REGULAR_EXPRESSION "FAIL |listing_denied: FAILED")
