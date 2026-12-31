# Per-area test list: governance (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# The source census is a C++ program and needs no Python.
# MG-974 (the platform plan HC): test-only helper library of the converted corpus, taxonomy, holdout and E13 harnesses.
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/testkit.cmake")
# MG-664: source census regenerated from the committed evidence equals the committed census; X8 counts (CC-002) from
# the pinned copy tests/fixtures/r6_corpus_census/x8-results.md (MG-1119, sha256 guard, planted count, no docs/lab/paper
# input), checked before the missing-local-sources skip. Registered again for the pending MG-1119 after Phase 2 D3
# (cf1b87619f) retired it.
mg_r7_converted_test(
    NAME governance.r6_corpus_census
    PROGRAM corpus_census_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/corpus_census_check.cpp"
    SUBJECT_HEADERS midigenesis/analysis/corpus.h
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES r6_test_util.h
    ALLOW_LINKS mg_r6_testkit
    OLD_HARNESS tests/r6/corpus/test_corpus_census.py)
add_test(NAME governance.r6_corpus_census COMMAND mg_core_tests corpus_census_check "$<TARGET_FILE:midigenesis_studio_core>"
         "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_corpus_census")
set_tests_properties(governance.r6_corpus_census PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "corpus census: OK" TIMEOUT 300
    SKIP_REGULAR_EXPRESSION "corpus census: SKIPPED \\(local evidence not available")
# The same program on made-up runs: never skipped, so the gate checks the census too.
add_test(NAME governance.r6_corpus_census_planted COMMAND mg_core_tests corpus_census_check
         "$<TARGET_FILE:midigenesis_studio_core>" planted "${CMAKE_CURRENT_BINARY_DIR}/r6_corpus_census_planted")
set_tests_properties(governance.r6_corpus_census_planted PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "corpus census planted: OK")
# Governance tooling tests (MG-006 ledger validator, MG-133 SBOM). Python is a development
# tool here, never a product requirement; if absent these tests are reported as not run.
find_package(Python3 3.10 COMPONENTS Interpreter)
# MG-4111: the publishing check that a drop's programs name the folder's commit (cmake/drop_commit.cmake): its rule on
# planted values, and planted drop folders with copies of this build's midigenesis and mg_evidence.
add_test(NAME governance.drop_commit_selftest
         COMMAND ${CMAKE_COMMAND} -DSELFTEST=ON -P "${PROJECT_SOURCE_DIR}/cmake/drop_commit.cmake")
set_tests_properties(governance.drop_commit_selftest PROPERTIES LABELS governance TIMEOUT 60
                     PASS_REGULAR_EXPRESSION "drop commit self-test: OK")
if(TARGET mg_evidence)
    add_test(NAME governance.drop_commit
             COMMAND ${CMAKE_COMMAND} -DMIDIGENESIS=$<TARGET_FILE:midigenesis> -DMG_EVIDENCE=$<TARGET_FILE:mg_evidence>
                     "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/drop_commit"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/drop_commit_test.cmake")
    set_tests_properties(governance.drop_commit PROPERTIES LABELS governance TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "drop commit test: OK")
endif()
if(Python3_FOUND)
    # MG-725 (R6-176): frozen theory definitions (sha256 pinned in tests/r6/theory/fixtures/manifest.json, sources and
    # worked examples per rule, key examples recomputed) and the constructed theory fixtures (dev split hashes and
    # regeneration, test split and key set regenerated and matched against the group hashes, labels re-derived from
    # their construction, detector re-run, counts). Both only read files.
    add_test(NAME governance.r6_theory_definitions_frozen COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" theory check-definitions --self-test)
    set_tests_properties(governance.r6_theory_definitions_frozen PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "theory definitions frozen: OK" TIMEOUT 300)
    add_test(NAME governance.r6_theory_fixtures_manifest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" theory check --self-test)
    set_tests_properties(governance.r6_theory_fixtures_manifest PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "theory fixtures manifest: OK" TIMEOUT 900)
    # MG-874: version 2 definitions (delta on the frozen version 1) and the version 2 fixture set, byte for byte.
    add_test(NAME governance.r6_theory_definitions_v2 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" theory check-v2 --self-test)
    set_tests_properties(governance.r6_theory_definitions_v2 PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "theory definitions v2: OK" TIMEOUT 300)
    # MG-716: brief-perturbation robustness harness, comparison self-test (no binary): a planted parser defect
    # (template syn_tempo_words's tempo form ignored) must be reported as tempo flips on exactly the affected paraphrases,
    # a control run reports none, a broken comparator and an unlabelled mock row are caught.
    add_test(NAME governance.r6_brief_robustness_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" robustness self-test)
    set_tests_properties(governance.r6_brief_robustness_selftest PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "brief robustness self-test: OK" TIMEOUT 300)
    # MG-728: clean-room Python reference of the nine theory rules and the key procedure, written only from the
    # frozen theory-definitions.md: hand-worked examples (selftest), the 415 development passages (dev) and the frozen
    # sha256 list in contracts/theory-reference-protocol.md with the clean-room scan (frozen). All three only read files.
    add_test(NAME governance.r6_theory_reference_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/theory_reference/test_theory_reference.py" selftest)
    set_tests_properties(governance.r6_theory_reference_selftest PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "theory reference selftest: OK" TIMEOUT 300)
    add_test(NAME governance.r6_theory_reference COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/theory_reference/test_theory_reference.py" dev)
    set_tests_properties(governance.r6_theory_reference PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "theory reference: OK" TIMEOUT 300)
    add_test(NAME governance.r6_theory_reference_frozen COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/theory_reference/test_theory_reference.py" frozen)
    set_tests_properties(governance.r6_theory_reference_frozen PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "theory reference frozen: OK" TIMEOUT 300)
    # MG-739: MGL diagnostic taxonomy of the recorded attempts (corpus.py taxonomy) on a planted fixture root:
    # record counts, turns and removal, registry join, unregistered codes, determinism; canary refusal and report scan
    # MG-974 (the platform plan HC): converted from Python to C++; subject `studio corpus taxonomy` (MG-913) as a subprocess. Still
    # exit-code judged (no pass pattern, T2).
    mg_r7_converted_test(
        NAME governance.r6_mgl_mine_diagnostics
        PROGRAM mine_diagnostics_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/mgl/taxonomy/mine_diagnostics_check.cpp"
        SUBJECT_HEADERS midigenesis/analysis/corpus.h
        SUBJECT_LIBS mg_core
        ALLOW_INCLUDES r6_test_util.h taxonomy_fixture.h
        ALLOW_LINKS mg_r6_testkit
        FIXTURES "${CMAKE_CURRENT_SOURCE_DIR}/r6/mgl/taxonomy/taxonomy.json"
        OLD_HARNESS tests/r6/mgl/taxonomy/test_mine_diagnostics.py)
    mg_r7_converted_test(
        NAME governance.r6_mgl_mine_diagnostics_redaction
        PROGRAM mine_diagnostics_redaction_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/mgl/taxonomy/mine_diagnostics_redaction_check.cpp"
        SUBJECT_HEADERS midigenesis/analysis/corpus.h
        SUBJECT_LIBS mg_core
        ALLOW_INCLUDES r6_test_util.h taxonomy_fixture.h
        ALLOW_LINKS mg_r6_testkit
        OLD_HARNESS tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py)
    foreach(_mg739 IN ITEMS mine_diagnostics mine_diagnostics_redaction)
        add_test(NAME governance.r6_mgl_${_mg739} COMMAND mg_core_tests ${_mg739}_check "$<TARGET_FILE:midigenesis_studio_core>"
                 "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_${_mg739}")
        set_tests_properties(governance.r6_mgl_${_mg739} PROPERTIES LABELS governance TIMEOUT 300)
    endforeach()
    # MG-666: preregistered experiment runner (scripts/experiments/run_experiment.py) on planted roots: frozen entry hash,
    # manifest/attempt/deviation/result files, outcome wording, method gate, raw p only, evidence-build checks through
    # --version --json, frozen claim-table rules; statistics parity with paired_stats.h (program r6_stats_parity)
    # MG-972 (Round 7 HB): the eight runner tests converted from Python (tests/r6/runner/test_<script>.py) to one C++
    # program, one case per test (same names, labels, timeouts and pass lines); the runner and freeze.py stay retained
    # Python run as subprocesses (lead rule T4); assertion maps in specs/972-mg-972-convert-runner-process/evidence/.
    find_package(Git QUIET)
    if(GIT_EXECUTABLE)
        set(_mg_r6_git "${GIT_EXECUTABLE}")
    else()
        set(_mg_r6_git git)
    endif()
    mg_r7_converted_test(
        NAME governance.r6_{runner*,claim_table_rules_frozen,deviation_*}
        PROGRAM r6_runner_harness RUNNER mg_core_tests
        SOURCES "${PROJECT_SOURCE_DIR}/tests/r6/runner/runner_harness.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${PROJECT_SOURCE_DIR}/tests/r6/runner/fixtures" "${PROJECT_SOURCE_DIR}/tests/r6/runner/planted_deviations"
        OLD_HARNESS tests/r6/runner/test_runner.py
        SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
    set(_mg_r6_runner_bins --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
    foreach(_mg_r6_rt IN ITEMS runner_raw_p_only:raw_p_only runner_null_report:null_report)
        string(REPLACE ":" ";" _mg_r6_pair "${_mg_r6_rt}")
        list(GET _mg_r6_pair 0 _mg_r6_name)
        list(GET _mg_r6_pair 1 _mg_r6_case)
        add_test(NAME governance.r6_${_mg_r6_name} COMMAND mg_core_tests r6_runner_harness ${_mg_r6_case}
                 --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${_mg_r6_git}" ${_mg_r6_runner_bins})
        set_tests_properties(governance.r6_${_mg_r6_name} PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_${_mg_r6_name}: OK" TIMEOUT 600)
    endforeach()
    # MG-3154 T010: the runner's own case, not registered since 2026-12-15: a dry run of E93, its songs, and a second run at the
    # same time that changes none of them.
    add_test(NAME backlog.mg_3154.ac01_second_run_keeps_songs COMMAND mg_core_tests r6_runner_harness runner
             --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${_mg_r6_git}" ${_mg_r6_runner_bins})
    set_tests_properties(backlog.mg_3154.ac01_second_run_keeps_songs PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_runner: OK" TIMEOUT 600)
    # MG-975 (the platform plan HC): runner failure stand-ins, recorded-input no-peek, fixture regeneration, residual Python.
    include("${PROJECT_SOURCE_DIR}/tests/r6/runner/r7_runner_checks.cmake")
    # Round 6 experiment-pipeline tests (MG-786, MG-776, MG-777, MG-778, MG-779): tests/r6/experiments.cmake
    include("${CMAKE_CURRENT_SOURCE_DIR}/r6/experiments.cmake")
    add_test(NAME governance.r6_stats_parity COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/runner/test_stats_parity.py"
             --core-tests "$<TARGET_FILE:mg_core_tests>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
    # Chore C48-2: on a CPython other than the pins' (crt.json "python") the oracle parity is Not Run (skipped), never passed.
    set_tests_properties(governance.r6_stats_parity PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_stats_parity: OK" TIMEOUT 300
        SKIP_REGULAR_EXPRESSION "r6_stats_parity: Not Run")
    # MG-1048 (refactor group F33-AC06): three-way parity product / stats.py / native oracle mg_oracle_stats_methods on every case of
    # tests/oracles/stats_methods/parity/cases.json; the Python leg is Not Run on an unpinned CPython and the test still
    # fails on any product-versus-native difference. Judged by exit code; group logs in the build tree.
    add_test(NAME governance.r6_stats_parity_native COMMAND ${CMAKE_COMMAND}
             "-DSTUDIO=$<TARGET_FILE:midigenesis_studio_core>" "-DORACLE=$<TARGET_FILE:mg_oracle_stats_methods>"
             "-DROOT=${PROJECT_SOURCE_DIR}" "-DPYTHON=${Python3_EXECUTABLE}"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_stats_parity_native"
             "-DEVIDENCE=${CMAKE_CURRENT_BINARY_DIR}/r6_stats_parity_native_logs"
             -P "${PROJECT_SOURCE_DIR}/tests/oracles/stats_methods/parity/ThreeWayParity.cmake")
    set_tests_properties(governance.r6_stats_parity_native PROPERTIES LABELS governance TIMEOUT 900)
    # MG-898: the stats.py C++ port uses no standard-library distribution or engine (planted case included)
    add_test(NAME governance.r7_stats_no_std_distributions COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_no_std_distributions" -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/no_std_distributions.cmake")
    set_tests_properties(governance.r7_stats_no_std_distributions PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r7_stats_no_std_distributions: OK" TIMEOUT 120)
    # MG-706: automatic preregistration-deviation report in scripts/experiments/run_experiment.py; planted runs
    # for the Round 5 classes D1-D10 and the plan items X1-X6 (tests/r6/runner/planted_deviations), and the runner
    # integration (generated section, hand notes kept, round summary, exit codes) on a planted root
    # MG-1083b (Round 8): converted from tests/r6/runner/test_deviation.py to the r6_runner_harness cases
    # deviation_planted (subject `mg_evidence deviations`, the native report the runner forwards to) and deviation_report;
    # assertion maps in specs/1083b-mg-1083b-runner-family-d-tests-converted/evidence/.
    foreach(_mg_r6_dev IN ITEMS planted report)
        add_test(NAME governance.r6_deviation_${_mg_r6_dev} COMMAND mg_core_tests r6_runner_harness deviation_${_mg_r6_dev}
                 --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${_mg_r6_git}" ${_mg_r6_runner_bins})
        set_tests_properties(governance.r6_deviation_${_mg_r6_dev} PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_deviation_${_mg_r6_dev}: OK" TIMEOUT 600)
    endforeach()
    # MG-679: results registry (scripts/experiments/evidence.py): every E-NN entry listed once with weight, family,
    # status and the values of its result files; the committed registry.json/registry.md equal a fresh build; planted
    # missing rows, changed outcomes and file problems fail (self-test on a synthetic root, then the repository check).
    # MG-973: re-pointed to tests/r6/paper/verdicts/results_registry.cmake over `mg_evidence results check` (planted
    # failing inputs on a copy of the governed folders, then the repository).

    # MG-807: validity summary counts equal the counts on metric-cards/index.md (no binary needed).
    # MG-973: re-pointed to tests/r6/paper/verdicts/validity_summary.cmake over `mg_evidence cards check --summary-only`.

    # MG-705 (R6-121): power and MDE calculator in scripts/experiments/stats.py against tests/r6/stats/power_reference.json
    # (separate enumeration script), one definition per package test, the stats.py E-NN command and the freeze power gate.
    add_test(NAME governance.r6_stats_power COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_power.py"
             --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-705/power-selftest.json")
    # Chore C48-2: Not Run (skipped) off the pins' CPython or on a runtime whose pin set has no stats.py oracle files.
    set_tests_properties(governance.r6_stats_power PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_stats_power: OK" TIMEOUT 900
        SKIP_REGULAR_EXPRESSION "r6_stats_power: Not Run")
    # MG-710: effect sizes with percentile, cluster and BCa (sensitivity only) intervals in scripts/experiments/stats.py
    # against tests/r6/stats/effects_reference.json (published values) and hand computations.
    add_test(NAME governance.r6_stats_effects COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_effects.py"
             --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-710/effects-selftest.json")
    set_tests_properties(governance.r6_stats_effects PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_stats_effects: OK" TIMEOUT 600)
    # MG-708: equivalence tests (TOST) in scripts/experiments/stats.py and the result.md wording guard with
    # the freeze-time margin rule (run_experiment.wording_problems, evidence.py wording, freeze.py margin).
    add_test(NAME governance.r6_stats_tost COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_tost.py"
             --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-708/tost-selftest.json")
    set_tests_properties(governance.r6_stats_tost PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_stats_tost: OK" TIMEOUT 600)
    # MG-709: multiplicity registry with claim-reason families (scripts/experiments/freeze.py registry,
    # stats.bh and stats.adjust_families); the two checks share one evidence file, so they run one at a time.
    # MG-1198: that file (.autonomy/evidence/MG-709/multiplicity-selftest.json) is the only shared resource, so both
    # hold RESOURCE_LOCK mg709-multiplicity-evidence instead of RUN_SERIAL and the rest of the suite runs beside them.
    foreach(_mg_r6_mp IN ITEMS registry:registry unregistered_refused:unregistered)
        string(REPLACE ":" ";" _mg_r6_mp_pair "${_mg_r6_mp}")
        list(GET _mg_r6_mp_pair 0 _mg_r6_mp_name)
        list(GET _mg_r6_mp_pair 1 _mg_r6_mp_part)
        add_test(NAME governance.r6_multiplicity_${_mg_r6_mp_name} COMMAND ${Python3_EXECUTABLE} -I
                 "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_multiplicity.py" --part ${_mg_r6_mp_part}
                 --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-709/multiplicity-selftest.json")
        set_tests_properties(governance.r6_multiplicity_${_mg_r6_mp_name} PROPERTIES LABELS governance
                             RESOURCE_LOCK mg709-multiplicity-evidence
                             PASS_REGULAR_EXPRESSION "r6_multiplicity_${_mg_r6_mp_name}: OK" TIMEOUT 600)
    endforeach()
    # MG-721 (R6-127): statistics library validation: every VALIDATED_METHODS id against tests/r6/stats/reference/ (written
    # by the separate enumeration script stats_reference.py), the generated scripts/experiments/validated_methods.json,
    # the cluster-bootstrap coverage record (sampled re-run) and the runner's refusal of unvalidated methods and of
    # cluster bootstraps below the validated cluster count (planted root).
    foreach(_mg_r6_sv IN ITEMS reference:stats_reference_values:stats-validation
                    simulation:stats_cluster_bootstrap_sim:cluster-bootstrap-coverage)
        string(REPLACE ":" ";" _mg_r6_sv_pair "${_mg_r6_sv}")
        list(GET _mg_r6_sv_pair 0 _mg_r6_sv_part)
        list(GET _mg_r6_sv_pair 1 _mg_r6_sv_name)
        list(GET _mg_r6_sv_pair 2 _mg_r6_sv_evidence)
        add_test(NAME governance.r6_${_mg_r6_sv_name} COMMAND ${Python3_EXECUTABLE} -I
                 "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_validation.py" --part ${_mg_r6_sv_part}
                 --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-721/${_mg_r6_sv_evidence}.json")
        set_tests_properties(governance.r6_${_mg_r6_sv_name} PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_${_mg_r6_sv_name}: OK" TIMEOUT 900
                             SKIP_REGULAR_EXPRESSION "r6_${_mg_r6_sv_name}: Not Run")  # chore C48-2: test_power.py Not Run
    endforeach()
    # No CTest since 2026-12-15 (owner decision 96), run by hand with mg_repo_check: research-register (MG-140),
    # source-register (RP-174), evaluation-protocol (MG-315), round4-accessibility-gate (MG-608).
    # MG-303 ux.task_analysis(_negative): mg_repo_check task-analysis, tests/repo_check/batches/r6-270.cmake (MG-846).
    # MG-867 (R6-291): the MG-290 research backlog check is retired; last verdicts in docs/lab/engineering/rounds/round6/retired-checks.md.
    # MG-317 governance.workspace_adr(_negative): mg_repo_check workspace-adr, tests/repo_check/batches/r6-293.cmake (MG-869).
    # MG-319 governance.workspace_schema_oracle: converted to C++ on Qt's SQLite engine by MG-967 (D1), registered in
    # tests/qt/CMakeLists.txt.
    # MG-320: independent hash oracle over the envelope components dumped by the core check; MG-967 (the platform plan HA):
    # converted from Python to C++ with the test-only sha256 and JSON reader of tests/harness (T1).
    mg_r7_converted_test(
        NAME governance.workspace_envelope_oracle
        PROGRAM workspace_envelope_oracle RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_envelope.cpp"
        SUBJECT_HEADERS midigenesis/workspace/envelope.h midigenesis/workspace/content_hash.h midigenesis/core/project.h
                        midigenesis/core/json.h
        SUBJECT_LIBS mg_core
        ALLOW_INCLUDES
        ALLOW_LINKS
        OLD_HARNESS tests/scripts/test_workspace_envelope.py)
    add_test(NAME governance.workspace_envelope_oracle COMMAND mg_core_tests workspace_envelope_oracle
             $<TARGET_FILE:mg_core_tests> --program workspace_envelope_core_check "${CMAKE_CURRENT_BINARY_DIR}/workspace_envelope_oracle")
    set_tests_properties(governance.workspace_envelope_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_envelope_oracle: OK")
    # MG-322/323 governance.workspace_access(_negative, _negative_sql): mg_repo_check workspace-access, tests/repo_check/batches/r6-272.cmake (MG-848).

    # MG-540 governance.accessibility_review(_negative): mg_repo_check accessibility-review, tests/repo_check/batches/r6-271.cmake (MG-847).
    # MG-541 governance.accessibility_claims(_negative): mg_repo_check accessibility-claims, tests/repo_check/batches/r6-272.cmake (MG-848).
    # MG-495 governance.provider_privacy(_negative): mg_repo_check provider-privacy, tests/repo_check/batches/r6-272.cmake (MG-848).
    # MG-867 (R6-291): the final reconciliation (MG-301, MG-580, MG-610) is retired; last verdicts in docs/lab/engineering/rounds/round6/retired-checks.md.
    # MG-584: governance.ia_catalogue(_negative) moved to tests/repo_check/batches/r6-268.cmake (MG-844).
    # MG-571 governance.release_readiness(_negative): mg_repo_check release-readiness, tests/repo_check/batches/r6-282.cmake (MG-857).
    # RP-173 integrity (MG-643 FR-010, MG-619 FR-016): the remaining read-only reconciliation tools (release readiness
    # summary, the album plan handoff) run under a guard that refuses sockets, ref-writing git commands and writes outside temp; tags
    # and the ledger byte-identical afterwards; the plan lint sources use no file or network API.
    # MG-967 (the platform plan HA): converted from Python to C++ (the guard wrapped Python tools only; none since MG-867).
    mg_r7_converted_test(
        NAME governance.reconcile_no_side_effects
        PROGRAM reconcile_no_side_effects RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_reconcile_no_side_effects.cpp"
        SUBJECT_HEADERS midigenesis/mgl/lint.h
        SUBJECT_LIBS mg_core mg_repo_check
        ALLOW_INCLUDES
        ALLOW_LINKS
        OLD_HARNESS tests/scripts/test_reconcile_no_side_effects.py)
    add_test(NAME governance.reconcile_no_side_effects COMMAND mg_core_tests reconcile_no_side_effects)
    # MG-851: the Round 5 handoff check is `mg_repo_check round5-handoff` (binary path in MG_REPO_CHECK_EXE)
    set_tests_properties(governance.reconcile_no_side_effects PROPERTIES PASS_REGULAR_EXPRESSION "reconcile no side effects: OK" TIMEOUT 600
        ENVIRONMENT "MG_REPO_CHECK_EXE=$<TARGET_FILE:mg_repo_check>")
    # MG-581 governance.handoff(_negative): mg_repo_check handoff, tests/repo_check/batches/r6-275.cmake (MG-851).
    # MG-579: governance.release_docs and governance.release_docs_negative moved to tests/repo_check/batches/r6-277.cmake
    # (mg_repo_check release-docs, MG-853).

    # MG-304..MG-308 research.round3_*: mg_repo_check round3-research, tests/repo_check/batches/r6-274.cmake (MG-850).
    # MG-300, MG-149: docs.check, docs.check_negative, docs.mgl_grammar_complete and docs.mgl_grammar_complete_negative
    # moved to tests/repo_check/batches/r6-277.cmake (mg_repo_check docs-check and mgl-grammar-doc through the job driver,
    # MG-853).
    # No CTest since 2026-12-15 (owner decision 96), run by hand with mg_repo_check: round3-guides (MG-572..MG-574, MG-604),
    # round4-journeys (MG-606), round4-research and round5-research (MG-583, MG-613), journey-record-hygiene (MG-658).
    # MG-605 docs.panel_reference(_negative): mg_repo_check panel-reference, tests/repo_check/batches/r6-279.cmake (MG-855).
    # docs.audit_fields(_selftest) and docs.guide_audit_facts(_negative) moved to tests/repo_check/batches/r6-273.cmake
    # (mg_repo_check audit-fields and guide-audit-facts, MG-849).
    # MG-019: oracle.rng_reference moved to tests/oracles/stats/Register.cmake (C++ oracle, MG-863).
    # MG-870: governance.ledger_validator no longer writes .autonomy/evidence (its cases plant logs in scratch
    # folders), so it no longer takes the mg_autonomy_evidence lock that governance.baseline_negative holds.
    # MG-258+: oracle.metric_families moved to tests/oracles/CMakeLists.txt (C++ oracle, MG-843).
    # MG-273, MG-274, MG-285, MG-287: oracle.metric_calibration, oracle.multiobjective_ranking, oracle.study_statistics
    # and oracle.validity_statistics moved to tests/oracles/stats/Register.cmake (C++ oracle, MG-863).
    # Studio 2.0 UX/design document checks (MG-309..MG-313).
    include("${CMAKE_CURRENT_SOURCE_DIR}/ux_design_checks.cmake")
    # Studio 2.0 research review gate (MG-316) research.review_gate(_negative): mg_repo_check research-review,
    # tests/repo_check/batches/r6-278.cmake (MG-854).
    # Round 3 documentation guides (MG-575..MG-577): moved to tests/repo_check/batches/r6-273.cmake (mg_repo_check
    # guide-facts, MG-849).
    # MG-650 claims-code alignment checks (README, engines guide, MG-215 amendment): mg_repo_check claims-docs,
    # tests/repo_check/batches/mg-866-claims.cmake (MG-866).
    # MG-1116: pinned-source citations recount and the counting-rule parity (tests/r6/paper/citations/citations.cmake).
    include("${CMAKE_CURRENT_SOURCE_DIR}/r6/paper/citations/citations.cmake")
endif()

# MG-693 operator guide command check (`cmake -P`, no Python, no built binary).
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/guide/operator_guide.cmake")

# MG-729 operator wrapper checks (`cmake -P`, planted cases): the verb and template tables of
# scripts/experiments/studio.py against op-cli.md, catalog validation before any process starts, the one exit table.
# cli.r6_operator_wrapper_smoke is registered in tests/cli/CMakeLists.txt.
# MG-905 (the platform plan G7b): scripts/experiments/validated_methods.json equals a fresh `studio stats validate --out` from the
# repository root; every id validated, bound to a mg::xstats:: function and a studio stats command, one deviation each.
if(TARGET midigenesis_studio_core)
    add_test(NAME governance.r7_stats_binding
             COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_stats_binding" -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/binding.cmake")
    set_tests_properties(governance.r7_stats_binding PROPERTIES LABELS governance TIMEOUT 600
        PASS_REGULAR_EXPRESSION "r7_stats_binding: OK")
endif()
set(_mg729 "${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/wrapper")

# MG-737 operator transcript version 1: schema, hash chain, redaction (registered in the feature's own folder).
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/transcript/transcript.cmake")
# MG-740 agent-free operator replay: identity, planted mismatches and the alias form with the provider
# census (cli.r6_operator_replay is registered in the same feature file, label cli).
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/replay/replay.cmake")
# MG-752 Python studio client and experiment scaffold: catalog, schema, smoke, parity, scaffold, freeze,
# lint and authored replay (cli-labelled ones registered in the same feature file).
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/client/client.cmake")
# MG-810 operator skills: frontmatter and runbook hashes, command lines, offline-entry coverage.
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/skills/skills.cmake")
# MG-814 desktop-app walkthrough: both forms per step, existing commands and skills, no install or settings edit.
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/operator/walkthrough/walkthrough.cmake")

# MG-652: process tooling - pre-merge freshness, ledger lint, per-area test lists, generated files, merge order,
# spec freeze. Offline; planted repositories live in private temporary directories.
# MG-840: pre-merge freshness, merge order and spec freeze run on `mg_ledger premerge` (cmake -P drivers on
# scratch repositories, tests/r6/process/planted.cmake). MG-873: they compare with recorded fixtures
# (tests/r6/process/expected/) instead of the retired Python script and no longer need Python.
set(_mg652 "${CMAKE_CURRENT_SOURCE_DIR}/r6/process")
# Throughput rule 3 follow-up (gate AA known-flaky, 2026-12-04): the repository_slot_hook_args and
# repository_head_fast cases time a real pre-merge check against the 10 s hook limit (MG-842); under parallel ctest
# load it measured 10.2 s. It ran RUN_SERIAL until MG-1198. Chore C8 (2026-12-06) then scaled the budget by the
# measured machine load (tests/r6/process/planted.cmake: the 10 s limit times the slowdown of 10 git starts, best of 3)
# because RUN_SERIAL did not shield it from other processes on the machine. MG-1198: it writes only below its own
# SCRATCH folder and reads the checkout (mg_ledger premerge keeps no shared cache file), so no lock is needed and
# RUN_SERIAL is dropped.
# MG-972 (Round 7 HB): converted from the Python harness tests/r6/process/test_test_lists_per_area.py to cmake -P (same
# name, Python3_FOUND guard, default properties and exit-code pass condition).
if(Python3_FOUND)
    mg_r7_converted_test(
        NAME governance.r6_test_lists_per_area
        SCRIPT tests/r6/process/test_lists_per_area.cmake
        SUBJECT_HEADERS
        SUBJECT_LIBS
        ALLOW_INCLUDES
        ALLOW_LINKS
        OLD_HARNESS tests/r6/process/test_test_lists_per_area.py)
    add_test(NAME governance.r6_test_lists_per_area COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
             "-DWORK=${CMAKE_BINARY_DIR}/r6_process/test_lists_per_area"
             -P "${_mg652}/test_lists_per_area.cmake")
endif()

# MG-651 (R6-249) stable goldens governance.r6_*: structural MCP oracle, one update path, pin classes, re-pin causes and the
# model reference single source: mg_repo_check goldens|repin-cause|model-ref-single-source, tests/repo_check/batches/r6-284.cmake (MG-859).

# MG-661: frozen human-reference band file vs the paper lit records, the metric registry and the built-in table:
# mg_repo_check style-band-sources, tests/repo_check/batches/mg-866-claims.cmake (MG-866).

# MG-841: `gate` workflow preset and cmake/gate.cmake (portable gate runner). cmake -P drivers on private
# temporary repositories under the tests build directory; probe steps only, no product tree is configured or built.
add_test(NAME governance.r6_gate_workflow_manifest_equal
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_gate_workflow_manifest_equal"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/gate_workflow/manifest_equal_test.cmake")
set_tests_properties(governance.r6_gate_workflow_manifest_equal PROPERTIES TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r6_gate_workflow_manifest_equal: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
add_test(NAME governance.r6_gate_workflow_resume
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_gate_workflow_resume"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/gate_workflow/resume_test.cmake")
set_tests_properties(governance.r6_gate_workflow_resume PROPERTIES TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r6_gate_workflow_resume: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# Chore CR-01 (EBR-007 one-gate waiver): cmake/gate.cmake excludes exactly the one test of a committed waiver file and
# `mg_ledger record` re-checks it; planted refusals on a private repository and a compiler-free CTest project.
add_test(NAME governance.gate_waiver
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/gate_waiver"
                 "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" -P "${CMAKE_CURRENT_LIST_DIR}/gate_waiver_test.cmake")
set_tests_properties(governance.gate_waiver PROPERTIES TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "gate_waiver: OK [(]20 checks[)]" FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL ")
# Chore gate-unknown-option (lead decision 2026-12-11, PM ask): cmake/gate.cmake refuses an unsupported -DGATE_* option
# before any step, naming it; every listed and documented option is accepted. Configure-only, no build.
add_test(NAME governance.gate_unknown_option
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/gate_unknown_option"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/gate_workflow/unknown_option_test.cmake")
set_tests_properties(governance.gate_unknown_option PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "gate_unknown_option: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# MG-3465: cmake/gate.cmake refuses a run or prepare action while the quiet marker <token dir>/QUIET exists (path and
# first line named, nothing written, gate.lock not taken); step, commands, GATE_TOKEN_DIR=OFF and no marker go on as
# before. Private gate copy, repository and token folder; no build.
add_test(NAME governance.gate_quiet
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/gate_quiet"
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/gate_workflow/quiet_test.cmake")
set_tests_properties(governance.gate_quiet PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "gate_quiet: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# MG-1202 (gate on Ninja + sccache presets): the manifest names a non-default preset family, resume refuses a family
# change, a passing run writes pins-digest.txt; cmake/gate_family_parity.cmake compares a VS and a Ninja gate run of
# one commit (per-test results, pinned files, property-check and golden tests). Planted inputs only, no build.
foreach(_mg1202_t gate_preset_family_manifest gate_family_parity)
    add_test(NAME governance.${_mg1202_t}
             COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${_mg1202_t}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/${_mg1202_t}_test.cmake")
    set_tests_properties(governance.${_mg1202_t} PROPERTIES TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "${_mg1202_t}: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
endforeach()
# MG-3693: the gate manifest's "build" block (compiler banner, Qt version, preset, commit, clean tree, binary hashes;
# "unknown", never blank) and cmake/drop_match.cmake (match, differs, no gate, refused). Planted inputs only, no build.
add_test(NAME governance.gate_build_manifest
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/gate_build_manifest"
                 -P "${CMAKE_CURRENT_LIST_DIR}/gate_build_manifest_test.cmake")
set_tests_properties(governance.gate_build_manifest PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "gate_build_manifest: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# MG-1285: in worktree mode the pinned commit's own gate.cmake runs, once, and the manifest names its hash. Planted
# miniature repositories with their own worktree and token folder only.
add_test(NAME governance.gate_pinned_script
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/gate_pinned_script"
                 -P "${CMAKE_CURRENT_LIST_DIR}/gate_pinned_script_test.cmake")
set_tests_properties(governance.gate_pinned_script PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "gate_pinned_script: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# Gate step logs are committed evidence: cmake/gate.cmake redacts the home folder to %USERPROFILE% (lead chore 2026-12-05,
# after gate AQ's configure logs carried it).
add_test(NAME governance.r6_gate_redact_home
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_gate_redact_home"
                 -P "${CMAKE_CURRENT_LIST_DIR}/gate_workflow/redact_home_test.cmake")
set_tests_properties(governance.r6_gate_redact_home PROPERTIES TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "r6_gate_redact_home: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# Owner throughput rule 3: known-flaky.txt in the run folder after a test step (chore 2026-12-05: it was never written
# because _gate_do_step tested its macro parameter as a variable name).
add_test(NAME governance.r6_gate_known_flaky
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_gate_known_flaky"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/gate_workflow/known_flaky_test.cmake")
set_tests_properties(governance.r6_gate_known_flaky PROPERTIES TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "r6_gate_known_flaky: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# MG-4426: the temporary folder of a gate's test steps, and what a later gate removes. Planted gates and folders only.
add_test(NAME governance.r6_gate_temp
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_gate_temp"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/gate_workflow/temp_test.cmake")
set_tests_properties(governance.r6_gate_temp PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r6_gate_temp: OK" FAIL_REGULAR_EXPRESSION "FAIL ")
# MG-842: warm build slots with cmake/agent_slot.cmake on private scratch repositories (never the real slots).
# The refusals test runs the default pre-merge command (`mg_ledger premerge`, MG-869) through MG_LEDGER; no Python.
set(_mg842_env "MG_LEDGER=$<TARGET_FILE:mg_ledger>")
# builds (MG-4425): the build trees of finished or idle work folders; about 40 planted folders, so more time under load.
# lost_work: the refusals that keep a person's commits, short enough for the gate.
foreach(_mg842_t cmake refusals builds lost_work)
    add_test(NAME governance.r6_agent_slot_${_mg842_t}
             COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_agent_slot_${_mg842_t}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/agent_slot/slot_${_mg842_t}_test.cmake")
    set_tests_properties(governance.r6_agent_slot_${_mg842_t} PROPERTIES TIMEOUT 300 ENVIRONMENT "${_mg842_env}"
                         SKIP_RETURN_CODE 77
                         PASS_REGULAR_EXPRESSION "r6_agent_slot_${_mg842_t}: OK"
                         FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL ")
endforeach()
set_tests_properties(governance.r6_agent_slot_builds PROPERTIES TIMEOUT 900)

# Empty default MSVC flags guard (lead chore 2026-12-06): agent_slot and gate configure steps refuse such a cache.
add_test(NAME governance.msvc_flags_guard
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/msvc_flags_guard"
                 -P "${CMAKE_CURRENT_LIST_DIR}/msvc_flags_guard_test.cmake")
set_tests_properties(governance.msvc_flags_guard PROPERTIES TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "msvc_flags_guard: OK [(]13 checks[)]"
                     FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL ")
# Machine-wide build token wrapper (owner approval C, 2026-12-05): exit codes pass through, try/wait/busy/release.
# Chore C25: the test hands the wrapper this build's own mg_job_run (RUNNER), so it never depends on the runner lookup
# finding a build tree by name (CI builds in build/windows-msvc-ci-ninja, which the lookup does not search).
set(_mg_token_runner "")
if(TARGET mg_job_run)
    set(_mg_token_runner "-DRUNNER=$<TARGET_FILE:mg_job_run>")
endif()
# Staleness checks of the generated files (cmake/regen_generated.cmake, build engineer 2026-12-07) carry the label
# generated-staleness; agents skip them on group branches (ctest -LE generated-staleness), the gate runs them on main.
# This test keeps the labelled set equal to the list in that script.
add_test(NAME governance.generated_staleness_labels
         COMMAND "${CMAKE_COMMAND}" -DACTION=check-labels "-DBUILD_DIR=${PROJECT_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
                 -P "${PROJECT_SOURCE_DIR}/cmake/regen_generated.cmake")
set_tests_properties(governance.generated_staleness_labels PROPERTIES TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "generated-staleness labels: OK [(]7 tests[)]")
# The cases of the token wrapper in three parts, each starting nested cmake processes in a private token folder and scratch
# tree (no file shared with other tests, so not RUN_SERIAL). As one test they took about 5 s alone, 77-104 s in a loaded
# gate and 517 s beside many builds (2026-12-25): process starts slow down under load, so each part keeps the limit of
# 600 s. A part checks that every case belongs to a registered part; the number of its results stands here.
add_test(NAME governance.build_token
         COMMAND "${CMAKE_COMMAND}" "-DPART=basics" "-DROOT=${PROJECT_SOURCE_DIR}"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_token" ${_mg_token_runner}
                 -P "${CMAKE_CURRENT_LIST_DIR}/build_token_test.cmake")
set_tests_properties(governance.build_token PROPERTIES TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "build token: OK [(]basics, 20 results[)]")
add_test(NAME governance.build_token_pools
         COMMAND "${CMAKE_COMMAND}" "-DPART=pools" "-DROOT=${PROJECT_SOURCE_DIR}"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_token_pools" ${_mg_token_runner}
                 -P "${CMAKE_CURRENT_LIST_DIR}/build_token_test.cmake")
set_tests_properties(governance.build_token_pools PROPERTIES TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "build token: OK [(]pools, 24 results[)]")
add_test(NAME governance.build_token_reserve
         COMMAND "${CMAKE_COMMAND}" "-DPART=reserve" "-DROOT=${PROJECT_SOURCE_DIR}"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_token_reserve" ${_mg_token_runner}
                 -P "${CMAKE_CURRENT_LIST_DIR}/build_token_test.cmake")
set_tests_properties(governance.build_token_reserve PROPERTIES TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "build token: OK [(]reserve, 20 results[)]")
# Chore C6: the token wrapper's job runner (tools/job_run) ends the whole tree when the runner or the wrapper is killed.
# MG-988: the repository checks on the platform seam (no _WIN32 outside the offline probe's two platform
# layers; one layer per host) and the agent, slot and gate scripts on the host rule (simulated POSIX host).
# MG-983 (the platform plan L1): the Linux GCC/Clang presets (linux_presets) and the floating-point flag rules (fp_flags: no
# contraction on GCC/Clang, no fast-math or host-specific code generation in presets and CMake files); planted self-tests.
# MG-960 (the platform plan OD): equivalence_report, the layout of the orchestration section of the Track C equivalence report
# (rows O1-O9, rule 5.3 table, planted-case minimums, no holdout path); five planted copies must fail.
# MG-963: no_duplicate_checks, no name moved to mg_evidence is defined again in its Python file (moved.txt);
# the planted copy must be reported.
# MG-965: experiment_scripts, each scripts/experiments/eNN/analysis.py is a 50..120-line step script with no
# smf/stats/validity/subprocess import, no local clean/mde_at/one_sided/write, no .mid writing and no process start
# (exemptions file); three planted copies must be reported.
foreach(_r7t repo_check_portable cmake_scripts_portable linux_presets fp_flags equivalence_report no_duplicate_checks)
    add_test(NAME governance.r7_${_r7t}
             COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_${_r7t}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/portability/${_r7t}_test.cmake")
    set_tests_properties(governance.r7_${_r7t} PROPERTIES TIMEOUT 300 LABELS governance
                         PASS_REGULAR_EXPRESSION "r7_${_r7t}: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
endforeach()
# MG-961 (the platform plan OD): the Python under scripts/experiments outside the retained set only parses arguments and calls
# the executables; enforced (-DMODE=enforce) from the removal feature MG-965 on, with the named residuals of thin_wrappers_retained.txt.
add_test(NAME governance.r7_thin_wrappers
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_thin_wrappers"
                 -DMODE=enforce -P "${CMAKE_CURRENT_LIST_DIR}/portability/thin_wrappers_test.cmake")
set_tests_properties(governance.r7_thin_wrappers PROPERTIES TIMEOUT 300 LABELS governance
                     PASS_REGULAR_EXPRESSION "r7_thin_wrappers: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
# MG-913 (the platform plan G6): the recorded LLM data has one reader (corpus.py and the mg_core corpus module); planted self-test.
add_test(NAME governance.r7_corpus_single_reader
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_corpus_single_reader"
                 -P "${CMAKE_CURRENT_LIST_DIR}/portability/corpus_single_reader_test.cmake")
set_tests_properties(governance.r7_corpus_single_reader PROPERTIES TIMEOUT 300 LABELS governance
                     PASS_REGULAR_EXPRESSION "r7_corpus_single_reader: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
# MG-992 (the platform plan L4): Windows-only tests carry the windows_only label and a named reason (MG_SKIP_REASON), run
# unchanged on Windows and are disabled elsewhere (tests/windows_only.cmake); planted listings in the check's self-test.
if(TARGET mg_repo_check)
    if(WIN32)
        set(_mg992_platform windows)
    else()
        set(_mg992_platform posix)
    endif()
    add_test(NAME governance.r7_windows_only_labels
             COMMAND "${CMAKE_COMMAND}" "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
                     "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DREGISTRY=${CMAKE_BINARY_DIR}/windows_only/registry.tsv"
                     "-DPLATFORM=${_mg992_platform}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_windows_only_labels"
                     -P "${CMAKE_CURRENT_LIST_DIR}/portability/windows_only_labels_test.cmake")
    set_tests_properties(governance.r7_windows_only_labels PROPERTIES TIMEOUT 300 LABELS governance)
endif()
# MG-993 (the platform plan L4): Linux jobs and tests never name registered evaluation inputs, the sealed set or a registered entry
# run (linux_dev_only, governance); the Track B runbook links reproduction-rules.md and states the Windows-only record
# rules (track_b_runbook, docs). Planted cases in each check's self-test.
if(TARGET mg_repo_check)
    foreach(_mg993 governance:linux_dev_only)
        string(REPLACE ":" ";" _mg993 "${_mg993}")
        list(GET _mg993 0 _mg993_label)
        list(GET _mg993 1 _mg993_name)
        add_test(NAME ${_mg993_label}.r7_${_mg993_name}
                 COMMAND "${CMAKE_COMMAND}" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
                         -P "${CMAKE_CURRENT_LIST_DIR}/portability/${_mg993_name}_test.cmake")
        set_tests_properties(${_mg993_label}.r7_${_mg993_name} PROPERTIES TIMEOUT 300 LABELS ${_mg993_label})
    endforeach()
endif()
# Chore C23: a compiler server started inside a command keeps its console host, and the shared sccache server is
# pre-started outside the job with SCCACHE_IDLE_TIMEOUT=0 (cases 10-12).
if(TARGET mg_job_run)
    # The error-mode probe prints the error mode it inherited (cases 8-9: no modal boxes under the runner).
    add_executable(mg_error_mode_probe "${CMAKE_CURRENT_LIST_DIR}/error_mode_probe.cpp")
    if(COMMAND mg_apply_flags)
        mg_apply_flags(mg_error_mode_probe)
    endif()
    add_test(NAME governance.job_run
             COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DRUNNER=$<TARGET_FILE:mg_job_run>"
                     "-DPROBE=$<TARGET_FILE:mg_error_mode_probe>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/job_run" -P "${CMAKE_CURRENT_LIST_DIR}/job_run_test.cmake")
    set_tests_properties(governance.job_run PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "job run: OK [(]20 cases[)]")
endif()
# MG-760: the boundary-aware engine names no held-out measure (seam metrics, cadence classifiers); self-test on a
# planted file and an existence check of every held-out function (cmake -P; exit code decides).
add_test(NAME governance.r6_boundary_engine_heldout
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_boundary_engine_heldout"
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/heldout_check.cmake")
set_tests_properties(governance.r6_boundary_engine_heldout PROPERTIES TIMEOUT 120 LABELS governance)
# MG-766: the boundary transition step names no held-out measure and includes no analysis or checkers header
# (tier A), the engine path calls none (tier B); planted self-tests and an existence check (cmake -P; exit code decides).
add_test(NAME governance.r6_boundary_transition_heldout
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_boundary_transition_heldout"
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/boundary_transitions/heldout_check.cmake")
set_tests_properties(governance.r6_boundary_transition_heldout PROPERTIES TIMEOUT 120 LABELS governance)

# MG-807: E41/E43/E44 results folded into card-results files and the metric cards re-rendered by the shipped
# renderer; every cited field chains to the results registry; planted breaks (edited result, edited card, stale summary,
# unregistered metric) are caught, then the committed fold is checked.

# Chore C11 (2026-12-06): governance.temp_leak checks that formerly leaking tests (C++ temporary workspaces, the MCP
# fixture, the job-driven round6-migration self-test, harnesses with planted git roots) leave nothing in their temporary
# folder (tests/governance/temp_leak.cmake); MG_KEEP_TEMP=1 skips the count. Chore C31 (2026-12-07): one RESOURCE_LOCK
# per subject (shared with that subject) instead of RUN_SERIAL. Chore C49 (2026-12-07, temp hygiene): the subjects cover
# every group seen in %TEMP% after the 2026-12-07 clean-up (repo_check TempTree self-tests, the mg_ledger round trip, the
# MCP checks and end-to-end harness, the Round 5/6 journeys, the oracle stderr file of core.r6_theory_voice_checkers).
# MG-1199 (gate time): the subjects no longer run twice. Each runs once in the normal suite with TEMP, TMP and TMPDIR
# set to its own root <build>/test-temp/lNN (NN = its place in the list; the name is in <build>/temp-leak/<name>.root;
# emptied by governance.r8_test_temp_reset, fixture mg_test_temp) and
# through the stamp runner, which writes <build>/temp-leak/<name>.ran. governance.temp_leak runs after them (DEPENDS,
# ordering only) and judges each subject that ran in this ctest invocation from its root; a subject without a current
# stamp (a filtered run, or the check run alone) is re-run against a private folder as before. research.r6_e51 and the
# comparison tests of E04, E50, E56 and E58 (MG-4426) are extended-tier (MG-1014/1087), so their check is
# governance.temp_leak_extended in that tier. The subject lists MG_TEMP_LEAK_SUBJECTS and
# MG_TEMP_LEAK_EXTENDED_SUBJECTS are in tests/cmake/MidiGenesisParamTests.cmake. A subject
# missing from a build is not judged (the core build has few).
set(_mg_temp_leak_tests ${MG_TEMP_LEAK_SUBJECTS})
list(JOIN _mg_temp_leak_tests "|" _mg_temp_leak_re)
string(REPLACE "." "\." _mg_temp_leak_re "${_mg_temp_leak_re}")
add_test(NAME governance.temp_leak COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD=${CMAKE_BINARY_DIR}"
         "-DCONFIG=$<CONFIG>" "-DWORK=${CMAKE_BINARY_DIR}/temp_leak" "-DROOT=${CMAKE_SOURCE_DIR}" "-DTESTS=^(${_mg_temp_leak_re})$"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak.cmake")
list(JOIN MG_TEMP_LEAK_EXTENDED_SUBJECTS "|" _mg_temp_leak_ext_re)
string(REPLACE "." "\." _mg_temp_leak_ext_re "${_mg_temp_leak_ext_re}")
add_test(NAME governance.temp_leak_extended COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
         "-DBUILD=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" "-DWORK=${CMAKE_BINARY_DIR}/temp_leak_extended"
         "-DROOT=${CMAKE_SOURCE_DIR}" "-DTESTS=^(${_mg_temp_leak_ext_re})$"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak.cmake")
# (tier entry: tests/tiers.cmake, extended)
# MG-1199 US2: planted subjects (a leaked file, a leaked child process holding a file open, a clean one, a stale stamp)
add_test(NAME governance.temp_leak_selftest COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
         "-DWORK=${CMAKE_BINARY_DIR}/temp_leak_selftest" "-DROOT=${CMAKE_SOURCE_DIR}"
         "-DCHECK=${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak.cmake"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak_selftest.cmake")
set_tests_properties(governance.temp_leak_selftest PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "temp_leak_selftest: OK")
# MG-4227: every request that opens a connection carries the live network settings source or a written reason.
add_test(NAME governance.connection_sites COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_SOURCE_DIR}"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/connection_sites.cmake")
set_tests_properties(governance.connection_sites PROPERTIES LABELS governance TIMEOUT 120)
# MG-3303 (residual near MG-660): only the guarded transport creates network objects and its managers never follow a
# redirect; the two planted copies (a socket in another file, a manager without the manual policy) must be caught.
add_test(NAME governance.network_census COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_SOURCE_DIR}"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/network_census/network_census.cmake")
foreach(_mg_nc_mode plant_file plant_policy)
    add_test(NAME governance.network_census_${_mg_nc_mode} COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_SOURCE_DIR}" "-DMODE=${_mg_nc_mode}"
             "-DWORK=${CMAKE_BINARY_DIR}/network_census" -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/network_census/network_census.cmake")
    set_tests_properties(governance.network_census_${_mg_nc_mode} PROPERTIES LABELS governance TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "network_census: planted caught")
endforeach()
set_tests_properties(governance.network_census PROPERTIES LABELS governance TIMEOUT 300 PASS_REGULAR_EXPRESSION "network_census: OK")
# MG-963 T015: tests whose old side loads the pre-MG-963 run_experiment.py from the evidence.r7_oracle_runner export. The
# deferred call below gives each registered one the fixture and MG_R7_ORACLE_RUNNER; a name that is not registered is skipped.
set_property(GLOBAL PROPERTY MG963_ORACLE_RUNNER_TESTS research.r6_e02 research.r6_e03 research.r6_e17 research.r6_e32
             research.r6_e34 research.r6_e36 research.r6_e39 research.r6_e41 research.r6_e44 research.r6_e50
             research.r6_e52 research.r6_e63 research.r7_runner_context governance.r6_null_wording)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    set_property(GLOBAL PROPERTY MG963_ORACLE_RUNNER_DIR "${CMAKE_BINARY_DIR}/evidence/r7-oracle/runner")
    function(_mg963_oracle_runner_dir dir)
        get_property(_want GLOBAL PROPERTY MG963_ORACLE_RUNNER_TESTS)
        # The legacy bounded dry runs (research.r6_eNN_dry_run, MG_R7_LEGACY_DRY_RUNS) load the same oracle export as
        # research.r6_eNN; tests/evidence/entries copies research.r6_eNN's ENVIRONMENT at configure time, before this
        # deferred call adds the runner, so they are covered here as well.
        get_property(_legacy GLOBAL PROPERTY MG_R7_LEGACY_DRY_RUNS)
        foreach(_e IN LISTS _legacy)
            if("research.r6_${_e}" IN_LIST _want)
                list(APPEND _want "research.r6_${_e}_dry_run")
            endif()
        endforeach()
        get_property(_out GLOBAL PROPERTY MG963_ORACLE_RUNNER_DIR)
        get_property(_tests DIRECTORY "${dir}" PROPERTY TESTS)
        foreach(_t IN LISTS _tests)
            if(_t IN_LIST _want)
                set_property(TEST "${_t}" DIRECTORY "${dir}" APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_runner)
                set_property(TEST "${_t}" DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE_RUNNER=${_out}")
            endif()
        endforeach()
        get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
        foreach(_s IN LISTS _subs)
            _mg963_oracle_runner_dir("${_s}")
        endforeach()
    endfunction()
    function(_mg963_oracle_runner_all)
        _mg963_oracle_runner_dir("${CMAKE_SOURCE_DIR}")
    endfunction()
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg963_oracle_runner_all)
else()  # no cross-directory test properties before CMake 3.28: the tests defined in this scope so far
    get_property(_mg963_tests GLOBAL PROPERTY MG963_ORACLE_RUNNER_TESTS)
    get_property(_mg963_legacy GLOBAL PROPERTY MG_R7_LEGACY_DRY_RUNS)
    foreach(_mg963_e IN LISTS _mg963_legacy)
        if("research.r6_${_mg963_e}" IN_LIST _mg963_tests)
            list(APPEND _mg963_tests "research.r6_${_mg963_e}_dry_run")
        endif()
    endforeach()
    foreach(_mg963_t IN LISTS _mg963_tests)
        if(TEST ${_mg963_t})
            set_property(TEST ${_mg963_t} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_runner)
            set_property(TEST ${_mg963_t} APPEND PROPERTY ENVIRONMENT
                         "MG_R7_ORACLE_RUNNER=${CMAKE_BINARY_DIR}/evidence/r7-oracle/runner")
        endif()
    endforeach()
endif()
foreach(_mg_tlc governance.temp_leak governance.temp_leak_extended)
    # FIXTURES_REQUIRED mg_test_temp: the reset writes invocation.start before the check, so a check run alone sees
    # only stale stamps and re-runs every subject (never judges an earlier invocation's roots)
    set_tests_properties(${_mg_tlc} PROPERTIES LABELS governance TIMEOUT 1800 PASS_REGULAR_EXPRESSION "temp_leak: OK"
                         FIXTURES_REQUIRED mg_test_temp)
endforeach()
set_tests_properties(governance.temp_leak_extended PROPERTIES TIMEOUT 7200)  # run alone, it runs all five subjects
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    # The subjects live in several directories, some processed after this one: once the top-level directory is done,
    # walk every directory and prepare each subject (set_property TEST ... DIRECTORY, CMake 3.28).
    set_property(GLOBAL PROPERTY MG_TEMP_LEAK_TESTS "${MG_TEMP_LEAK_SUBJECTS}")
    set_property(GLOBAL PROPERTY MG_TEMP_LEAK_EXTENDED_TESTS "${MG_TEMP_LEAK_EXTENDED_SUBJECTS}")
    set_property(GLOBAL PROPERTY MG_TEMP_LEAK_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    function(_mg_temp_leak_lock_dir dir)
        get_property(_want GLOBAL PROPERTY MG_TEMP_LEAK_TESTS)
        get_property(_want_ext GLOBAL PROPERTY MG_TEMP_LEAK_EXTENDED_TESTS)
        get_property(_tl_dir GLOBAL PROPERTY MG_TEMP_LEAK_DIR)
        get_property(_tests DIRECTORY "${dir}" PROPERTY TESTS)
        foreach(_t IN LISTS _tests)
            if(_t IN_LIST _want)
                set(_check governance.temp_leak)
            elseif(_t IN_LIST _want_ext)
                set(_check governance.temp_leak_extended)
            else()
                continue()
            endif()
            set_property(GLOBAL APPEND PROPERTY MG_TEMP_LEAK_LOCKED "${_t}")
            # C31: the check and its subject never run at the same time (the re-run path writes the same folders)
            set_property(TEST "${_t}" DIRECTORY "${dir}" APPEND PROPERTY RESOURCE_LOCK "temp_leak_${_t}")
            set_property(TEST ${_check} DIRECTORY "${_tl_dir}" APPEND PROPERTY RESOURCE_LOCK "temp_leak_${_t}")
            # Chore 2026-12-08: the check may re-run this subject, so it needs the same fixtures (for example the
            # oracle export evidence.r7_oracle_e51 that research.r6_e51 reads)
            get_property(_fx TEST "${_t}" DIRECTORY "${dir}" PROPERTY FIXTURES_REQUIRED)
            if(_fx)
                set_property(TEST ${_check} DIRECTORY "${_tl_dir}" APPEND PROPERTY FIXTURES_REQUIRED ${_fx})
            endif()
            # MG-1199: the check runs after the subject when both are in the run (DEPENDS orders, never pulls in)
            set_property(TEST ${_check} DIRECTORY "${_tl_dir}" APPEND PROPERTY DEPENDS "${_t}")
            # MG-1199: the subject's own temporary root, emptied by the reset fixture before it runs (FR-001, FR-002).
            # A subject that already sets TEMP keeps it; the check reads the TEMP of the registered environment.
            get_property(_env TEST "${_t}" DIRECTORY "${dir}" PROPERTY ENVIRONMENT)
            set(_has_temp FALSE)
            foreach(_e IN LISTS _env)
                if(_e MATCHES "^TEMP=")
                    set(_has_temp TRUE)
                endif()
            endforeach()
            if(NOT _has_temp)
                # A short folder name (l01..l17, e01): the full test name made paths of planted trees inside the root
                # (repo_check self-test ADR copies) pass Windows' 260-character limit; the old private folder
                # <build>/temp_leak/tmp had the same length as <build>/test-temp/l01.
                list(FIND _want "${_t}" _idx)
                if(_idx LESS 0)
                    list(FIND _want_ext "${_t}" _idx)
                    set(_prefix e)
                else()
                    set(_prefix l)
                endif()
                math(EXPR _idx "${_idx} + 1")
                if(_idx LESS 10)
                    set(_idx "0${_idx}")
                endif()
                set(_root "${CMAKE_BINARY_DIR}/test-temp/${_prefix}${_idx}")
                file(WRITE "${CMAKE_BINARY_DIR}/temp-leak/${_t}.root" "${_root}\n")
                file(MAKE_DIRECTORY "${_root}")
                set_property(TEST "${_t}" DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT
                             "TEMP=${_root}" "TMP=${_root}" "TMPDIR=${_root}")
            endif()
            # C49: mg_ledger's git-answer cache stays off for the subjects (FR-012)
            set_property(TEST "${_t}" DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT "MG_LEDGER_GIT_CACHE=0")
            set_property(TEST "${_t}" DIRECTORY "${dir}" APPEND PROPERTY FIXTURES_REQUIRED mg_test_temp)
            # MG-1199: the stamp runner judges "pass" with the registered pass expressions, one per line
            get_property(_pass TEST "${_t}" DIRECTORY "${dir}" PROPERTY PASS_REGULAR_EXPRESSION)
            set(_pass_text "")
            foreach(_re IN LISTS _pass)
                string(APPEND _pass_text "${_re}\n")
            endforeach()
            file(WRITE "${CMAKE_BINARY_DIR}/temp-leak/${_t}.pass_re" "${_pass_text}")
        endforeach()
        get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
        foreach(_s IN LISTS _subs)
            _mg_temp_leak_lock_dir("${_s}")
        endforeach()
    endfunction()
    function(_mg_temp_leak_lock_all)
        _mg_temp_leak_lock_dir("${CMAKE_SOURCE_DIR}")
        get_property(_want GLOBAL PROPERTY MG_TEMP_LEAK_TESTS)
        get_property(_want_ext GLOBAL PROPERTY MG_TEMP_LEAK_EXTENDED_TESTS)
        get_property(_done GLOBAL PROPERTY MG_TEMP_LEAK_LOCKED)
        foreach(_t IN LISTS _want _want_ext)
            if(NOT _t IN_LIST _done)
                # (the Qt-free core build defines only some of them; the check reports a missing test when run)
                message(STATUS "governance.temp_leak: subject ${_t} is not defined in this build; nothing to prepare")
            endif()
        endforeach()
    endfunction()
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg_temp_leak_lock_all)
else()  # no cross-directory test properties before CMake 3.28: run alone as before (every subject is re-run)
    set_tests_properties(governance.temp_leak governance.temp_leak_extended PROPERTIES RUN_SERIAL TRUE)
endif()

add_test(NAME governance.r8_oracle_isolation COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_oracle_isolation" "-DREAL=${CMAKE_BINARY_DIR}/oracles/oracles.targets"
    "-DGEN=${CMAKE_GENERATOR}" "-DMAKE=${CMAKE_MAKE_PROGRAM}" "-DCXX=${CMAKE_CXX_COMPILER}"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/oracle_isolation.cmake")
set_tests_properties(governance.r8_oracle_isolation PROPERTIES LABELS governance TIMEOUT 600
    PASS_REGULAR_EXPRESSION "oracle isolation: OK \\(3/3 contaminated refused, 1/1 clean accepted, real list clean\\)")
# MG-1014/MG-1087 amendments/001.md (owner, PM session 2026-12-10 18:22 EST, "Pull it forward (Rec.)"): the historical
# research.r6_e*, research.r7_equiv_* and research.r7_runner_slim comparisons are in the extended tier only; the default
# presets leave that tier out and the *-tier-extended presets select it.
add_test(NAME governance.r8_extended_tier COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/extended_tier.cmake")
set_tests_properties(governance.r8_extended_tier PROPERTIES LABELS governance TIMEOUT 600
    PASS_REGULAR_EXPRESSION "extended tier: OK \\(")
# MG-1198 (gate-time plan step 6 part b): the tests taken off RUN_SERIAL keep the lock of their shared resource; reads
# this build's registry, runs no test, and refuses a planted listing without the multiplicity lock.
add_test(NAME governance.r8_serial_locks_b COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
    "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/serial_locks_b.cmake")
set_tests_properties(governance.r8_serial_locks_b PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "serial_locks_b: OK \\(")

# MG-1018 (Round 8 F07-1, R8F07-AC01/AC06): the canonical resources tree. r8_resources_digests compares the moved files
# with hand-entered digests and the configure-generated sources with the file bytes; r8_resources_manifest runs the
# manifest validation of cmake/MidiGenesisResources.cmake on 11 planted malformed manifests and one valid one.
add_test(NAME governance.r8_resources_digests COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DGEN=${CMAKE_BINARY_DIR}/src/generated" -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/resources_digests.cmake")
set_tests_properties(governance.r8_resources_digests PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "r8_resources_digests: OK \\(18/18 digests equal, 18/18 embedded byte-for-byte\\)")
add_test(NAME governance.r8_resources_manifest COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_resources_manifest"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/resources_manifest.cmake")
set_tests_properties(governance.r8_resources_manifest PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "r8_resources_manifest: OK \\(11/11 malformed manifests refused with nothing written, 1/1 valid manifest passed\\)")

# MG-1184/MG-1185: round wording inventory, allow-list and no-growth check (tests/governance/repo_structure/round_wording.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/repo_structure/round_wording.cmake")

# MG-2765 (R8-492) and MG-2766 (R8-493 AC-2): the wording note on MG-965 amendment 003 (studio.py changed at fa57165b3
# before MG-769) is in the feature folder and in MG-965's ledger record; planted inputs (the record reverted to its
# passed state, the note with one fact removed) are refused. Reads two files; runs nothing.
foreach(_mg_wn_test IN ITEMS backlog.r8_492.ac01 backlog.r8_493.ac02)
    add_test(NAME ${_mg_wn_test} COMMAND ${CMAKE_COMMAND}
        "-DNOTE=${PROJECT_SOURCE_DIR}/specs/2765-mg-2765-extends-mg-965-remove-the-duplicated-experiment-python-take/mg-965-wording-note.md"
        "-DLEDGER=${PROJECT_SOURCE_DIR}/.autonomy/ledger.json" "-DID=MG-965"
        "-DWORK=${CMAKE_BINARY_DIR}/governance/${_mg_wn_test}"
        -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/mg965_wording_note.cmake")
    set_tests_properties(${_mg_wn_test} PROPERTIES LABELS governance TIMEOUT 120
        PASS_REGULAR_EXPRESSION "mg965 wording note: OK \\(4 facts, 5 planted rejected\\)")
endforeach()
# MG-2766 (R8-493 AC-1): the five input-builder step scripts (E02, E06, E17, E29, E59) stay readable top to bottom
# (size, opening description naming the step list, the C++ entry file and `entry analyze`, no private imports) and
# were the first the platform plan migrations in research's order (MG-930..934; every other entry later). Planted copies under
# the work folder are refused with their rule. Reads scripts as text; runs no Python.
add_test(NAME backlog.r8_493.ac01 COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/backlog.r8_493.ac01"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/input_builders.cmake")
set_tests_properties(backlog.r8_493.ac01 PROPERTIES LABELS governance TIMEOUT 120
    PASS_REGULAR_EXPRESSION "input builders: OK \\(5 builders, [0-9]+ scripts ordered, 7 planted rejected\\)")
# MG-2778 (R8-505, extends MG-983): CMAKE_OSX_DEPLOYMENT_TARGET in the macos-base preset (MAC-PKG-001). ac01 the value
# (version, major >= 26, named in the description), ac02 the reach (every macOS preset inherits macos-base and sets
# nothing itself; no other preset sets it). 4 planted copies each, built in WORK; reads CMakePresets.json only.
foreach(_mg2778_part IN ITEMS ac01 ac02)
    add_test(NAME backlog.r8_505.${_mg2778_part} COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
        "-DWORK=${CMAKE_BINARY_DIR}/governance/backlog.r8_505.${_mg2778_part}" "-DPART=${_mg2778_part}"
        -P "${PROJECT_SOURCE_DIR}/tests/governance/portability/macos_deployment_target_test.cmake")
    set_tests_properties(backlog.r8_505.${_mg2778_part} PROPERTIES LABELS governance TIMEOUT 120
        PASS_REGULAR_EXPRESSION "backlog\\.r8_505\\.${_mg2778_part}: OK \\(.*, 4 planted refused\\)"
        FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
endforeach()
# MG-2780 (R8-507, extends MG-993): macOS CI is a workflow of its own. ac01 the macOS side (macos-ci.yml present, named
# macos-ci, every cmake/ctest job on a macos- runner, no call into another workflow), ac03 the other side (no macOS runner
# or preset in windows-ci or linux-ci, workflow names unique and equal to their file names). 4 and 3 planted trees.
foreach(_mg2780_part IN ITEMS ac01 ac03)
    add_test(NAME backlog.r8_507.${_mg2780_part} COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
        "-DWORK=${CMAKE_BINARY_DIR}/governance/backlog.r8_507.${_mg2780_part}" "-DPART=${_mg2780_part}"
        -P "${PROJECT_SOURCE_DIR}/tests/governance/portability/ci_workflow_separation_test.cmake")
    set_tests_properties(backlog.r8_507.${_mg2780_part} PROPERTIES LABELS governance TIMEOUT 120
        PASS_REGULAR_EXPRESSION "backlog\\.r8_507\\.${_mg2780_part}: OK \\(.*, [34] planted refused\\)"
        FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
endforeach()
# MG-1026 (F08-4): no product or tool build compiles an oracle source and no product or tool source includes an oracle
# header, except the reasoned entries of oracle_contamination_allow.txt; both plantings must be reported on every run.
add_test(NAME governance.r8_oracle_contamination COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/oracle_contamination.cmake")
set_tests_properties(governance.r8_oracle_contamination PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "r8_oracle_contamination: OK files=[1-9][0-9]* exceptions=[0-9]+")
# Frozen files (tests/governance/frozen/frozen-paths.tsv: research's T4 frozen records and results/validity/index.json at
# its current main bytes) keep their pinned bytes (CRLF read as LF); the selftest plants a changed copy, a refused write and
# checks that no generator names a frozen path (cmake/frozen_paths.cmake).
add_test(NAME governance.frozen_files COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -DMODE=check
    -P "${PROJECT_SOURCE_DIR}/cmake/frozen_paths.cmake")
add_test(NAME governance.frozen_files_selftest COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -DMODE=selftest
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/frozen_files_selftest" -P "${PROJECT_SOURCE_DIR}/cmake/frozen_paths.cmake")
# Both pass on the script's exit code (a FATAL_ERROR on any defect).
set_tests_properties(governance.frozen_files governance.frozen_files_selftest PROPERTIES LABELS governance TIMEOUT 120)
# MG-2003: hashed research design files and evidence JSON keep their stored bytes in a Windows checkout (.gitattributes);
# the script makes such a checkout in the build folder and proves itself on a planted repository without the pin.
if(GIT_EXECUTABLE AND EXISTS "${PROJECT_SOURCE_DIR}/.git")
    add_test(NAME governance.hashed_files_lf COMMAND ${CMAKE_COMMAND} "-DGIT=${GIT_EXECUTABLE}"
        "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/hashed_files_lf"
        -P "${PROJECT_SOURCE_DIR}/tests/governance/hashed_files_lf.cmake")
    set_tests_properties(governance.hashed_files_lf PROPERTIES LABELS governance TIMEOUT 300)
else()
    message(STATUS "governance.hashed_files_lf is not registered: it needs git and a git checkout")
endif()
# MG-2220 (RS-023 residual, CAP-0579 AC-1): no file under src/ or include/ says that a measurement "measured a
# benefit" of tool use (MG-375 measured tool calls and token cost only); the planted run proves the check refuses the
# old sentence. File reading only: no product binary is needed.
add_test(NAME backlog.cap_0579.ac01 COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/claims/no_benefit_claim.cmake")
add_test(NAME backlog.cap_0579.ac01_planted COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
    "-DPLANT=${CMAKE_CURRENT_BINARY_DIR}/backlog_cap_0579_planted"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/claims/no_benefit_claim.cmake")
# Both pass on the script's exit code (a FATAL_ERROR on a hit, on no files read, or on a planted copy not refused).
set_tests_properties(backlog.cap_0579.ac01 backlog.cap_0579.ac01_planted PROPERTIES TIMEOUT 300)
# MG-4906: the waiting line of the build token wrapper (cmake/build_token.cmake): order, killed callers, the place kept for
# a second try, the reserved token, and odd files, an older copy beside it. Private
# token folders only. About 4 minutes on a busy machine, much of it fixed waits.
add_test(NAME governance.build_token_queue
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_token_queue"
                 ${_mg_token_runner} -P "${CMAKE_CURRENT_LIST_DIR}/build_token_queue_test.cmake")
set_tests_properties(governance.build_token_queue PROPERTIES TIMEOUT 900
                     PASS_REGULAR_EXPRESSION "build token queue: OK [(]14 cases[)]")
