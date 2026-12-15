# Per-area test list: governance (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# Governance tooling tests (MG-006 ledger validator, MG-133 SBOM). Python is a development
# tool here, never a product requirement; if absent these tests are reported as not run.
find_package(Python3 3.10 COMPONENTS Interpreter)
if(Python3_FOUND)
    # MG-870: governance.ledger_validator, governance.ledger_wording, governance.round2_audit,
    # governance.ledger_extend_negative, governance.ledger_extend_round5_negative, governance.ledger_extend_round6 and
    # governance.round6_amend_sequence run the mg_ledger fixed case sets, tests/ledger_cpp/CMakeLists.txt (their Python
    # harnesses and scripts/ledger.py are deleted).
    # MG-869: the gate worktree harness of the deleted PowerShell gate runner is retired; last verdict in
    # docs/lab/engineering/rounds/closed-notes.md. cmake/gate.cmake worktree mode: governance.r6_gate_workflow_*.
    # MG-133 governance.sbom: mg_repo_check sbom, tests/repo_check/batches/r6-281.cmake (MG-856).
    # MG-299 governance.distribution: mg_repo_check distribution, tests/repo_check/batches/r6-281.cmake (MG-856).
    # OD-3 governance.qt_attribution: mg_repo_check qt-attribution (with the check-package cases),
    # tests/repo_check/batches/r6-281.cmake (MG-856).
    # MG-137 governance.baseline_negative / baseline_integrity: mg_ledger baseline, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-860 governance.r6_musicxml_xsd_skip_reason: cmake -P guard, registered beside export.musicxml_xsd in tests/cli/CMakeLists.txt.
    # MG-138 governance.active_scope(_negative): mg_repo_check active-scope, tests/repo_check/batches/r6-260.cmake (MG-836).
    # MG-142 governance.ci_evidence: mg_ledger ci-evidence, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-568 governance.keyboard_journey(_negative): mg_repo_check keyboard-journey, tests/repo_check/batches/r6-270.cmake (MG-846).
    # MG-569 governance.owner_walkthrough(_negative): mg_repo_check owner-walkthrough, tests/repo_check/batches/r6-271.cmake (MG-847).
    # CI fix (Qt 6.8) governance.qt_forward_decl(_negative): mg_repo_check qt-forward-decl, tests/repo_check/batches/r6-272.cmake (MG-848).
    # MG-570 governance.gate_evidence(_negative): mg_repo_check gate-evidence, tests/repo_check/batches/r6-283.cmake (MG-858).
    # MG-143 governance.architecture(_negative): mg_repo_check architecture, tests/repo_check/batches/r6-272.cmake (MG-848).
    # B6 governance.qt_free_core(_selftest): mg_repo_check qt-free-core, tests/repo_check/batches/r6-272.cmake (MG-848).
    # MG-336 governance.edit_paths(_negative): mg_repo_check edit-paths, tests/repo_check/batches/r6-260.cmake (MG-836).
    # MG-144 governance.threat_model(_negative): mg_repo_check threat-model, tests/repo_check/batches/r6-272.cmake (MG-848).
    # MG-145 governance.protocol(_negative): mg_repo_check protocol, tests/repo_check/batches/r6-278.cmake (MG-854).
    # MG-146: round-2 gate audit (fabricated/stale passes, spec completeness, dependency chain) and owner review
    # governance.round2_audit: mg_ledger validate case set, tests/ledger_cpp/CMakeLists.txt (MG-870).
    # MG-146 governance.owner_review: mg_ledger owner-review --check, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-104/MG-295/MG-526 governance.daw_reaper_reports and governance.daw_ableton_reports: mg_repo_check
    # daw-reaper-reports / daw-ableton-reports, tests/repo_check/batches/r6-280.cmake (MG-862).
    # governance.owner_scripts / governance.owner_scripts_selftest: mg_repo_check owner-scripts (cmake/owner/*.cmake and
    # docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1), tests/repo_check/batches/r6-289.cmake (MG-865).
    # MG-868 governance.r6_tooling_portable(_selftest): mg_repo_check tooling-portable (portability guard for tools/,
    # tests/oracles/, cmake/*.cmake and the CTest drivers), tests/repo_check/batches/r6-292.cmake (MG-868).
    # MG-137 governance.baseline_report: mg_ledger baseline report --check-stale, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-867 (R6-291): the Round 3, 4 and 5 migration audits (MG-578, MG-582, MG-612) are retired; last verdicts in docs/lab/engineering/rounds/round6/retired-checks.md.
    # governance.ledger_extend_negative / ledger_extend_round5_negative: mg_ledger extend case sets,
    # tests/ledger_cpp/CMakeLists.txt (MG-870).
    # Round 6 bootstrap preparation: R6 -> MG ids in the proposal mg_order (R6-number order refused), plan entries
    # parse back to the same records, dry-run extend on temporary ledger/plan copies validates (synthetic proposals).
    # MG-840 (R6-264): `mg_ledger round bootstrap|amend` and `mg_ledger amend-round6` on scratch copies (exit codes and
    # key lines; tests/ledger_cpp/round_diff.cmake replaces tests/scripts/test_round6_bootstrap.py; needs full git
    # history). MG-870: the Python comparison side is retired with the ledger tool (parity record in specs/870-*).
    add_test(NAME governance.round6_bootstrap COMMAND ${CMAKE_COMMAND} -DMG_LEDGER=$<TARGET_FILE:mg_ledger> -DREPO=${PROJECT_SOURCE_DIR} -DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/round_diff -P ${PROJECT_SOURCE_DIR}/tests/ledger_cpp/round_diff.cmake)
    set_tests_properties(governance.round6_bootstrap PROPERTIES TIMEOUT 600
        PASS_REGULAR_EXPRESSION "round_diff.cmake: all cases (SAME|CHECKED)")
    # MG-644: the Paper v2 plan tooling bootstrap - extend --the Paper v2 plan on ledger copies (643 -> 827, prior records unchanged, refusals)
    # and the Paper v2 plan migration audit (the album plan archive, active plan, id map, manifest, ledger states, path rules)
    # governance.ledger_extend_round6: mg_ledger extend case set, tests/ledger_cpp/CMakeLists.txt (MG-870).
    # MG-644 governance.round6_migration: mg_repo_check round6-migration, tests/repo_check/batches/r6-291.cmake (MG-867).
    # the Paper v2 plan amendments in sequence: a second amendment (cpptools, MG ids after MG-835) on copies of the proposal,
    # id map, plans and ledger: refusals, dry run, idempotence, earlier records unchanged, audit, pre-amend helpers
    # governance.round6_amend_sequence: mg_ledger amend-round6 case set, tests/ledger_cpp/CMakeLists.txt (MG-870).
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
    # MG-701 (R6-211): frozen critique validation set (tests/r6/critique/validation_set): 600 statements labelled by
    # construction, byte-identical regeneration from the captured facts and frozen templates, manifest hashes, no checker
    # import, frozen before checker code; planted-defect self-test first.
    add_test(NAME governance.r6_critique_validation_set COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" critique test)
    set_tests_properties(governance.r6_critique_validation_set PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_critique_validation_set: OK" TIMEOUT 300)
    # MG-713 (R6-141): deterministic brief paraphrases (tests/r6/metamorphic/briefs): byte-identical regeneration and
    # manifest, sidecar targets kept and the mention audit clean, one Bhagat-Hovy class per template with every excluded
    # class listed in the README; each with planted-defect self-tests. Read-only.
    add_test(NAME governance.r6_paraphrase_set COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" paraphrase check-set --self-test)
    set_tests_properties(governance.r6_paraphrase_set PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "paraphrase set: OK" TIMEOUT 300)
    add_test(NAME governance.r6_paraphrase_targets COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" paraphrase check-targets --self-test)
    set_tests_properties(governance.r6_paraphrase_targets PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "paraphrase targets: OK" TIMEOUT 300)
    add_test(NAME governance.r6_paraphrase_typology COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/validity.py" paraphrase check-typology --self-test)
    set_tests_properties(governance.r6_paraphrase_typology PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "paraphrase typology: OK" TIMEOUT 300)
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
    # MG-974 (the platform plan HC): test-only helper library of the converted corpus, taxonomy, holdout and E13 harnesses.
    include("${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/testkit.cmake")
    # MG-664: recorded-plan corpus loader (single reader of recorded LLM data): planted duplicate, conflicting
    # duplicate, hash mismatch and unknown source on a fixture tree; frozen prompt attribute sidecars; single-reader scan
    # MG-974 (the platform plan HC): converted from Python to C++; subjects `studio corpus read|census|attributes` (MG-913) and the
    # single-reader scan, as subprocesses.
    mg_r7_converted_test(
        NAME governance.r6_corpus_loader
        PROGRAM corpus_loader_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/corpus_loader_check.cpp"
        SUBJECT_HEADERS midigenesis/analysis/corpus.h
        SUBJECT_LIBS mg_core
        ALLOW_INCLUDES corpus_fixture_tree.h r6_test_util.h
        ALLOW_LINKS mg_r6_testkit
        OLD_HARNESS tests/r6/corpus/test_corpus_loader.py
        SUBPROCESS_SCRIPTS tests/governance/portability/corpus_single_reader_test.cmake)
    # MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    mg_test_stamp_command(governance.r6_corpus_loader _mg_stamped_cmd mg_core_tests corpus_loader_check "$<TARGET_FILE:midigenesis_studio_core>"
             "${CMAKE_COMMAND}" "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_corpus_loader")
    add_test(NAME governance.r6_corpus_loader COMMAND ${_mg_stamped_cmd})
    set_tests_properties(governance.r6_corpus_loader PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "corpus loader: OK" TIMEOUT 300)
    # MG-664: source census regenerated from the committed evidence equals the committed census; X8 counts
    # MG-974 (the platform plan HC): converted from Python to C++; subject `studio corpus census|read` (MG-913) as subprocesses; the
    # skip rule (missing recorded sources) is computed by the test and prints the old skip line.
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
    # MG-672: stored the album plan critique subset (MG-642 S5a/S5b with S4 facts) frozen through the plan item 220 loader;
    # regeneration equality, facts/hashes/census rows, not-selected coverage; planted failures and a network scan. MG-866:
    # the code moved to tests/r6/corpus/critique_stored/ (it reads only through the R6-220 reader); manifest.json stays
    # MG-974 (the platform plan HC): converted from Python to C++; subject `studio corpus read` (MG-913) as a subprocess plus the
    # test-only builder stored_builder.cpp (port of stored_subset.py, which stays for E48); same skip line.
    mg_r7_converted_test(
        NAME governance.r6_critique_stored_corpus
        PROGRAM critique_stored_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/critique_stored/critique_stored_check.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/critique_stored/stored_builder.cpp"
        SUBJECT_HEADERS midigenesis/analysis/corpus.h
        SUBJECT_LIBS mg_core
        ALLOW_INCLUDES r6_test_util.h
        ALLOW_LINKS mg_r6_testkit
        OLD_HARNESS tests/r6/corpus/critique_stored/test_critique_stored_corpus.py
        SUBPROCESS_SCRIPTS tests/governance/portability/corpus_single_reader_test.cmake)
    add_test(NAME governance.r6_critique_stored_corpus COMMAND mg_core_tests critique_stored_check
             "$<TARGET_FILE:midigenesis_studio_core>" "${CMAKE_COMMAND}" "${PROJECT_SOURCE_DIR}"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_critique_stored_corpus")
    set_tests_properties(governance.r6_critique_stored_corpus PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "critique stored corpus: OK" TIMEOUT 300
        SKIP_REGULAR_EXPRESSION "critique stored corpus: SKIPPED \\(local evidence not available")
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
    foreach(_mg_r6_rt IN ITEMS runner:runner runner_method_gate:method_gate runner_raw_p_only:raw_p_only
            runner_wrong_build:wrong_build runner_bin_root:bin_root claim_table_rules_frozen:claim_table_rules_frozen
            runner_refuses_changed_hash:refuses_changed_hash runner_null_report:null_report)
        string(REPLACE ":" ";" _mg_r6_pair "${_mg_r6_rt}")
        list(GET _mg_r6_pair 0 _mg_r6_name)
        list(GET _mg_r6_pair 1 _mg_r6_case)
        add_test(NAME governance.r6_${_mg_r6_name} COMMAND mg_core_tests r6_runner_harness ${_mg_r6_case}
                 --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${_mg_r6_git}" ${_mg_r6_runner_bins})
        set_tests_properties(governance.r6_${_mg_r6_name} PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_${_mg_r6_name}: OK" TIMEOUT 600)
    endforeach()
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
    if(TARGET mg_evidence)
        add_test(NAME governance.r6_results_registry COMMAND ${CMAKE_COMMAND} -DEVIDENCE=$<TARGET_FILE:mg_evidence>
                 -DROOT=${PROJECT_SOURCE_DIR} -DWORK=${CMAKE_BINARY_DIR}/r6_verdicts/results_registry
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/paper/verdicts/results_registry.cmake")
        set_tests_properties(governance.r6_results_registry PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_results_registry: OK"
                             FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL " TIMEOUT 300)
    endif()
    # MG-807: validity summary counts equal the counts on metric-cards/index.md (no binary needed).
    # MG-973: re-pointed to tests/r6/paper/verdicts/validity_summary.cmake over `mg_evidence cards check --summary-only`.
    if(TARGET mg_evidence)
        add_test(NAME docs.r6_validity_summary COMMAND ${CMAKE_COMMAND} -DEVIDENCE=$<TARGET_FILE:mg_evidence>
                 -DROOT=${PROJECT_SOURCE_DIR} -DWORK=${CMAKE_BINARY_DIR}/r6_verdicts/validity_summary
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/paper/verdicts/validity_summary.cmake")
        set_tests_properties(docs.r6_validity_summary PROPERTIES LABELS docs PASS_REGULAR_EXPRESSION "r6_validity_summary: OK"
                             FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL " TIMEOUT 300)
    endif()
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
    # MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    mg_test_stamp_command(governance.r6_null_wording _mg_stamped_cmd ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_null_wording.py"
             --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-708/wording-selftest.json")
    add_test(NAME governance.r6_null_wording COMMAND ${_mg_stamped_cmd})
    set_tests_properties(governance.r6_null_wording PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_null_wording: OK" TIMEOUT 600)
    # MG-714: multiverse and specification-curve engine (stats.py multiverse) on the planted tables of
    # tests/r6/stats/multiverse_reference.json: robust, fragile, mixed labels, no write outside the results folder.
    add_test(NAME governance.r6_multiverse COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_multiverse.py"
             --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-714/multiverse-selftest.json")
    set_tests_properties(governance.r6_multiverse PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_multiverse: OK" TIMEOUT 600)
    # MG-718: construct-validity statistics in scripts/experiments/stats.py against the hand-computed values of
    # tests/r6/metamorphic/stats/expected.json; both parts also scan for package functions defined twice.
    foreach(_mg_r6_cv IN ITEMS construct mtmm)
        add_test(NAME governance.r6_${_mg_r6_cv}_stats COMMAND ${Python3_EXECUTABLE} -I
                 "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/test_construct_stats.py" --part ${_mg_r6_cv}
                 --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-718/${_mg_r6_cv}-selftest.json")
        set_tests_properties(governance.r6_${_mg_r6_cv}_stats PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_${_mg_r6_cv}_stats: OK" TIMEOUT 600)
    endforeach()
    # MG-709: multiplicity registry with claim-reason families (scripts/experiments/freeze.py registry,
    # stats.bh and stats.adjust_families); the three parts share one evidence file, so they run one at a time.
    # MG-1198: that file (.autonomy/evidence/MG-709/multiplicity-selftest.json) is the only shared resource, so the three
    # hold RESOURCE_LOCK mg709-multiplicity-evidence instead of RUN_SERIAL and the rest of the suite runs beside them.
    foreach(_mg_r6_mp IN ITEMS registry:registry unregistered_refused:unregistered claim_families:claim_families)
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
    # MG-1083b (Round 8): converted from tests/r6/runner/test_unvalidated_method.py to the r6_runner_harness case
    # unvalidated_method (same evidence record).
    # MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    mg_test_stamp_command(governance.r6_runner_refuses_unvalidated_method _mg_stamped_cmd mg_core_tests r6_runner_harness unvalidated_method
             --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${_mg_r6_git}" ${_mg_r6_runner_bins}
             --evidence "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-721/runner-refusal.json")
    add_test(NAME governance.r6_runner_refuses_unvalidated_method COMMAND ${_mg_stamped_cmd})
    set_tests_properties(governance.r6_runner_refuses_unvalidated_method PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_runner_refuses_unvalidated_method: OK" TIMEOUT 900)
    # MG-140 governance.research_register: mg_repo_check research-register; RP-174 governance.source_register_duplicates
    # and governance.source_register_negative: mg_repo_check source-register; tests/repo_check/batches/r6-278.cmake (MG-854).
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

    # MG-315 governance.evaluation_protocol(_negative): mg_repo_check evaluation-protocol, tests/repo_check/batches/r6-275.cmake (MG-851).
    # MG-540 governance.accessibility_review(_negative): mg_repo_check accessibility-review, tests/repo_check/batches/r6-271.cmake (MG-847).
    # MG-541 governance.accessibility_claims(_negative): mg_repo_check accessibility-claims, tests/repo_check/batches/r6-272.cmake (MG-848).
    # MG-608 governance.round4_accessibility_gate(_negative): mg_repo_check round4-accessibility-gate,
    # tests/repo_check/batches/r6-279.cmake (MG-855).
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
    # MG-572..MG-574 docs.round3_guide_*: mg_repo_check round3-guides, tests/repo_check/batches/r6-274.cmake (MG-850).
    # MG-605 docs.panel_reference(_negative) and MG-606 docs.round4_scripted_journeys(_negative): mg_repo_check
    # panel-reference and round4-journeys, tests/repo_check/batches/r6-279.cmake (MG-855).
    # docs.audit_fields(_selftest) and docs.guide_audit_facts(_negative) moved to tests/repo_check/batches/r6-273.cmake
    # (mg_repo_check audit-fields and guide-audit-facts, MG-849).
    # MG-604 docs.round4_guide_mg604 and docs.round3_guides_negative: mg_repo_check round3-guides,
    # tests/repo_check/batches/r6-274.cmake (MG-850).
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
    # Round 4 and Round 5 research notes (MG-583, MG-613): tests/repo_check/batches/r6-274.cmake (MG-850).
    # MG-650 claims-code alignment checks (README, engines guide, MG-215 amendment): mg_repo_check claims-docs,
    # tests/repo_check/batches/mg-866-claims.cmake (MG-866).
    # MG-663 citation integrity check in the release (offline, read-only; three governance tests).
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
add_test(NAME governance.r6_operator_wrapper_table
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" -P "${_mg729}/wrapper_table.cmake")
set_tests_properties(governance.r6_operator_wrapper_table PROPERTIES LABELS governance TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_operator_wrapper_table: OK")
if(Python3_FOUND AND TARGET midigenesis_studio_core AND TARGET midigenesis_ws)
    add_test(NAME governance.r6_operator_exit_codes
             COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                     -P "${_mg729}/exit_codes.cmake")
    add_test(NAME governance.r6_operator_wrapper_schema
             COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_operator_wrapper_schema" -P "${_mg729}/wrapper_schema.cmake")
    set_tests_properties(governance.r6_operator_exit_codes PROPERTIES PASS_REGULAR_EXPRESSION "r6_operator_exit_codes: OK")
    set_tests_properties(governance.r6_operator_wrapper_schema PROPERTIES PASS_REGULAR_EXPRESSION "r6_operator_wrapper_schema: OK")
    set_tests_properties(governance.r6_operator_exit_codes governance.r6_operator_wrapper_schema PROPERTIES
        LABELS governance TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-892: `op plan` and `op run` take --clock (pinned sessions identical, wall-clock fields pinned, refusals).
    add_test(NAME governance.r6_operator_clock
             COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_operator_clock" -P "${_mg729}/wrapper_clock.cmake")
    set_tests_properties(governance.r6_operator_clock PROPERTIES LABELS governance TIMEOUT 600
        PASS_REGULAR_EXPRESSION "r6_operator_clock: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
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
add_test(NAME governance.r6_premerge_freshness COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
         "-DREPO=${PROJECT_SOURCE_DIR}"
         "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/premerge_freshness" -P "${_mg652}/premerge_freshness.cmake")
# MG-840: ledger lint and generated files run on mg_ledger (cmake -P drivers). MG-870: ledger lint no
# longer runs the retired Python ledger tool beside it.
add_test(NAME governance.r6_ledger_lint COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
         "-DREPO=${PROJECT_SOURCE_DIR}"
         "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/ledger_lint" -P "${_mg652}/ledger_lint.cmake")
add_test(NAME governance.r6_generated_files_regenerated COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
         "-DREPO=${PROJECT_SOURCE_DIR}"
         "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/generated_files" -P "${_mg652}/generated_files.cmake")
add_test(NAME governance.r6_merge_order COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
         "-DREPO=${PROJECT_SOURCE_DIR}"
         "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/merge_order" -P "${_mg652}/merge_order.cmake")
add_test(NAME governance.r6_spec_frozen_at_gate COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
         "-DREPO=${PROJECT_SOURCE_DIR}"
         "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/spec_frozen" -P "${_mg652}/spec_frozen.cmake")
# Chore C39 (2026-12-07): `mg_ledger repath` path substitutions accepted by the frozen-spec checks, the registration
# refusal (owner: the experiment registration is never touched) and `mg_ledger registration-unchanged`, on planted repos.
add_test(NAME governance.r6_ledger_repath COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
         "-DREPO=${PROJECT_SOURCE_DIR}"
         "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/repath" -P "${_mg652}/repath.cmake")
set_tests_properties(governance.r6_ledger_repath PROPERTIES TIMEOUT 300)
set_tests_properties(governance.r6_premerge_freshness governance.r6_ledger_lint PROPERTIES TIMEOUT 300)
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
        ALLOW_INCLUDES tests/r6/process/retired_names.cmake
        ALLOW_LINKS
        OLD_HARNESS tests/r6/process/test_test_lists_per_area.py)
    add_test(NAME governance.r6_test_lists_per_area COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
             "-DWORK=${CMAKE_BINARY_DIR}/r6_process/test_lists_per_area" "-DCTEST=${CMAKE_CTEST_COMMAND}"
             "-DBUILD_DIR=${CMAKE_BINARY_DIR}" -DCONFIG=$<CONFIG> "-DOPTIONS=QT=${MIDIGENESIS_BUILD_QT}"
             -P "${_mg652}/test_lists_per_area.cmake")
endif()

# MG-651 (R6-249) stable goldens governance.r6_*: structural MCP oracle, one update path, pin classes, re-pin causes and the
# model reference single source: mg_repo_check goldens|repin-cause|model-ref-single-source, tests/repo_check/batches/r6-284.cmake (MG-859).

# MG-661: frozen human-reference band file vs the paper lit records, the metric registry and the built-in table:
# mg_repo_check style-band-sources, tests/repo_check/batches/mg-866-claims.cmake (MG-866).

# MG-658 (R6-251) governance.round5_journey_record_hygiene: mg_repo_check journey-record-hygiene,
# tests/repo_check/batches/mg-866-runs.cmake (MG-866).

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
# MG-842: warm build slots with cmake/agent_slot.cmake on private scratch repositories (never the real slots).
# The refusals test runs the default pre-merge command (`mg_ledger premerge`, MG-869) through MG_LEDGER; no Python.
set(_mg842_env "MG_LEDGER=$<TARGET_FILE:mg_ledger>")
foreach(_mg842_t cmake refusals)
    add_test(NAME governance.r6_agent_slot_${_mg842_t}
             COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_agent_slot_${_mg842_t}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/agent_slot/slot_${_mg842_t}_test.cmake")
    set_tests_properties(governance.r6_agent_slot_${_mg842_t} PROPERTIES TIMEOUT 300 ENVIRONMENT "${_mg842_env}"
                         SKIP_RETURN_CODE 77
                         PASS_REGULAR_EXPRESSION "r6_agent_slot_${_mg842_t}: OK"
                         FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL ")
endforeach()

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
                     PASS_REGULAR_EXPRESSION "generated-staleness labels: OK [(]6 tests[)]")
add_test(NAME governance.build_token
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_token"
                 ${_mg_token_runner} -P "${CMAKE_CURRENT_LIST_DIR}/build_token_test.cmake")
set_tests_properties(governance.build_token PROPERTIES TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "build token: OK [(]34 cases[)]")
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
foreach(_r7t repo_check_portable cmake_scripts_portable linux_presets fp_flags equivalence_report no_duplicate_checks
             experiment_scripts)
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
    foreach(_mg993 governance:linux_dev_only docs:track_b_runbook)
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
    set_tests_properties(governance.job_run PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "job run: OK [(]15 cases[)]")
endif()
# MG-756: the seam contract and the code of the measure are frozen by sha256 (verified deviation chain), recorded
# before the boundary-aware engines MG-760/MG-766 started (UTC start times, git cross-check), and no engine, compiler or
# CLI generation source refers to the seam metrics, the cadence checker or the registry (cmake -P, planted self-tests).
add_test(NAME governance.r6_seam_contract_frozen
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/tests/r6/seams/seam_contract_frozen.cmake")
set_tests_properties(governance.r6_seam_contract_frozen PROPERTIES TIMEOUT 120 LABELS governance
                     PASS_REGULAR_EXPRESSION "r6_seam_contract_frozen: OK [(]59 self-test cases[)]")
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
# MG-717: the construct level set is frozen by its manifest sha256 (deviation entries only) and the planting
# generator includes no metric or analysis header (cmake -P, with self-test cases).
add_test(NAME governance.r6_construct_levels_frozen
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/tests/r6/metamorphic/levels/frozen_check.cmake")
set_tests_properties(governance.r6_construct_levels_frozen PROPERTIES TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "r6_construct_levels_frozen: OK [(]4 self-test cases[)]")
# MG-702: the order-profile catalogue is frozen by its sha256 (deviation entries only), no registered album
# experiment result (E31, E32) predates the freeze, and catalogue and program profiles agree (cmake -P, self-tests).
add_test(NAME governance.r6_order_profiles_frozen
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/tests/r6/album_arc/order_profiles_frozen.cmake")
set_tests_properties(governance.r6_order_profiles_frozen PROPERTIES TIMEOUT 120 LABELS governance
                     PASS_REGULAR_EXPRESSION "r6_order_profiles_frozen: OK [(]5 self-test cases[)]")

# MG-807: E41/E43/E44 results folded into card-results files and the metric cards re-rendered by the shipped
# renderer; every cited field chains to the results registry; planted breaks (edited result, edited card, stale summary,
# unregistered metric) are caught, then the committed fold is checked.
if(Python3_FOUND AND TARGET midigenesis_ws)
    # MG-973: re-pointed to tests/r6/paper/verdicts/validity_cards.cmake over `mg_evidence cards check --studio`.
    if(TARGET mg_evidence)
        add_test(NAME governance.r6_validity_cards_cite_results COMMAND ${CMAKE_COMMAND} -DEVIDENCE=$<TARGET_FILE:mg_evidence>
                 -DSTUDIO=$<TARGET_FILE:midigenesis_ws> -DROOT=${PROJECT_SOURCE_DIR}
                 -DWORK=${CMAKE_BINARY_DIR}/r6_verdicts/validity_cards
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/paper/verdicts/validity_cards.cmake")
        set_tests_properties(governance.r6_validity_cards_cite_results PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_validity_cards_cite_results: OK" FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL " TIMEOUT 600)
    endif()
endif()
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
# stamp (a filtered run, or the check run alone) is re-run against a private folder as before. research.r6_e51 is
# extended-tier (MG-1014/1087), so its check is governance.temp_leak_extended in that tier. The subject lists
# MG_TEMP_LEAK_SUBJECTS and MG_TEMP_LEAK_EXTENDED_SUBJECTS are in tests/cmake/MidiGenesisParamTests.cmake. A subject
# missing from a build is not judged (the core build has few).
set(_mg_temp_leak_tests ${MG_TEMP_LEAK_SUBJECTS})
list(JOIN _mg_temp_leak_tests "|" _mg_temp_leak_re)
string(REPLACE "." "\." _mg_temp_leak_re "${_mg_temp_leak_re}")
add_test(NAME governance.temp_leak COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD=${CMAKE_BINARY_DIR}"
         "-DCONFIG=$<CONFIG>" "-DWORK=${CMAKE_BINARY_DIR}/temp_leak" "-DROOT=${CMAKE_SOURCE_DIR}" "-DTESTS=^(${_mg_temp_leak_re})$"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak.cmake")
add_test(NAME governance.temp_leak_extended COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
         "-DBUILD=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" "-DWORK=${CMAKE_BINARY_DIR}/temp_leak_extended"
         "-DROOT=${CMAKE_SOURCE_DIR}" "-DTESTS=^research\.r6_e51$"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak.cmake")
# (tier entry: tests/tiers.cmake, extended)
# MG-1199 US2: planted subjects (a leaked file, a leaked child process holding a file open, a clean one, a stale stamp)
add_test(NAME governance.temp_leak_selftest COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
         "-DWORK=${CMAKE_BINARY_DIR}/temp_leak_selftest" "-DROOT=${CMAKE_SOURCE_DIR}"
         "-DCHECK=${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak.cmake"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_leak_selftest.cmake")
set_tests_properties(governance.temp_leak_selftest PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "temp_leak_selftest: OK")
# MG-963 T015 (the platform plan): tests whose old side or moved runner names (validate, Run.raw_tables, the deviation report,
# render_md) come from the pre-MG-963 run_experiment.py of the evidence.r7_oracle_runner export (tests/evidence); the
# repository's run_experiment.py forwards to mg_evidence. Load path only (tests/r6/runner/oracle_runner.py). Deferred to
# the end of configure (several of these tests get their ENVIRONMENT set again later) and registered before the
# temp_leak defer below, so temp_leak inherits the fixture.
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

# MG-1004 (the refactor plan F03-a, refactor group F03): the disposition table tests/governance/dispositions.json covers every registered
# governance.* test (the list comes from this build's CTest registry each run, MG-1005's planned json-v1 contract);
# refactor group F03-AC05 oracle isolation by a negative configure of a disposable project (tests/governance/repo_structure/oracle_project);
# refactor group F03-AC06 test honesty by planted runners checked with mg_repo_check run-honesty. The two self-tests are in
# tests/repo_check/batches/r8-g1.cmake.
add_test(NAME governance.r8_dispositions COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
    "-DREPO=${PROJECT_SOURCE_DIR}" "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_dispositions"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/dispositions_list.cmake")
set_tests_properties(governance.r8_dispositions PROPERTIES LABELS governance TIMEOUT 600
    PASS_REGULAR_EXPRESSION "dispositions: OK \\(")
add_test(NAME governance.r8_oracle_isolation COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_oracle_isolation" "-DREAL=${CMAKE_BINARY_DIR}/oracles/oracles.targets"
    "-DGEN=${CMAKE_GENERATOR}" "-DMAKE=${CMAKE_MAKE_PROGRAM}" "-DCXX=${CMAKE_CXX_COMPILER}"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/oracle_isolation.cmake")
set_tests_properties(governance.r8_oracle_isolation PROPERTIES LABELS governance TIMEOUT 600
    PASS_REGULAR_EXPRESSION "oracle isolation: OK \\(3/3 contaminated refused, 1/1 clean accepted, real list clean\\)")
add_test(NAME governance.r8_run_honesty COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
    "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_run_honesty"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/run_honesty.cmake")
set_tests_properties(governance.r8_run_honesty PROPERTIES LABELS governance TIMEOUT 600
    PASS_REGULAR_EXPRESSION "run_honesty.cmake: all [0-9]+ cases ok")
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

# CR-11/CR-19 (steer.md section 7): the coverage index's header, row shape, unique source ids and per-family counts
# (planted self-test first). The expected counts change in the same commit as the index.
add_test(NAME governance.coverage_index_counts COMMAND ${CMAKE_COMMAND}
    "-DINDEX=${PROJECT_SOURCE_DIR}/docs/lab/engineering/backlog/coverage-index.tsv"
    "-DSCRATCH=${CMAKE_BINARY_DIR}/governance/coverage_index" -DROWS=424 -DR19=40 -DREG=102 -DRP=232 -DRT=50
    -P "${PROJECT_SOURCE_DIR}/tests/governance/coverage_index.cmake")
set_tests_properties(governance.coverage_index_counts PROPERTIES LABELS governance TIMEOUT 120
    PASS_REGULAR_EXPRESSION "coverage index: OK \\(")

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
# MG-1026 (F08-4): no product or tool build compiles an oracle source and no product or tool source includes an oracle
# header, except the reasoned entries of oracle_contamination_allow.txt; both plantings must be reported on every run.
add_test(NAME governance.r8_oracle_contamination COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/oracle_contamination.cmake")
set_tests_properties(governance.r8_oracle_contamination PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "r8_oracle_contamination: OK files=[1-9][0-9]* exceptions=[0-9]+")
# Research's held files (tests/governance/held/held-paths.tsv, 39 rows of the hold list): each keeps its bytes at
# 6486ee3b9 (CRLF read as LF) until research releases it; the selftest plants a changed copy, a refused write and
# checks that no generator names a held path or results/validity/index.json (cmake/held_paths.cmake).
add_test(NAME governance.held_files COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -DMODE=check
    -P "${PROJECT_SOURCE_DIR}/cmake/held_paths.cmake")
add_test(NAME governance.held_files_selftest COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -DMODE=selftest
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/held_files_selftest" -P "${PROJECT_SOURCE_DIR}/cmake/held_paths.cmake")
set_tests_properties(governance.held_files governance.held_files_selftest PROPERTIES LABELS governance TIMEOUT 120
    PASS_REGULAR_EXPRESSION "held_paths (check|selftest): OK [(]190 paths"
    FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL ")
