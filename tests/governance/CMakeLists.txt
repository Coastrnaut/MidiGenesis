# Per-area test list: governance (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# Governance tooling tests (MG-006 ledger validator, MG-133 SBOM). Python is a development
# tool here, never a product requirement; if absent these tests are reported as not run.
find_package(Python3 3.10 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME governance.ledger_validator COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger.py")
    # Owner 2026-12-04 (process speed-up item 4): wording notes for spec/plan edits after the gate (private temp git repo).
    add_test(NAME governance.ledger_wording COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_wording.py")
    # Owner 2026-12-04 (process speed-up item 1): run-gates.ps1 gate worktree mode on a private temporary repository.
    add_test(NAME governance.run_gates_worktree COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_run_gates_worktree.py")
    # MG-841 (R6-265): the same scenarios on cmake/gate.cmake, the live old-vs-new manifest comparison and
    # `ledger.py record` on the new manifest.
    set_tests_properties(governance.run_gates_worktree PROPERTIES TIMEOUT 600 ENVIRONMENT "MG_CMAKE=${CMAKE_COMMAND}")
    add_test(NAME governance.sbom COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_sbom.py")
    # MG-299: distribution claim register, bundled optional assets, license texts, LGPL relinking/source text, SBOM
    add_test(NAME governance.distribution COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_distribution_check.py")
    # OD-3 (owner decision 2026-12-01, "Generate full page"): generated Qt third-party attribution page covers every
    # shipped Qt DLL and plugin; the package ships midigenesis_ws and midigenesis_mcp ("Add both tools, keep DLLs").
    # RP-178 F8-04: every program a user guide names (also midigenesis_ws_mcp, midigenesis_visualhost) is installed,
    # required and launched by check_package.py and mapped by sbom.py.
    add_test(NAME governance.qt_attribution COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_qt_attribution.py")
    # MG-137 governance.baseline_negative / baseline_integrity: mg_ledger baseline, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-138 governance.active_scope(_negative): mg_repo_check active-scope, tests/repo_check/batches/r6-260.cmake (MG-836).
    # MG-142 governance.ci_evidence: mg_ledger ci-evidence, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-568: keyboard-only journey document (register, owner checks pending, evidence classes, claims)
    add_test(NAME governance.keyboard_journey COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/keyboard_journey_check.py")
    set_tests_properties(governance.keyboard_journey PROPERTIES PASS_REGULAR_EXPRESSION "keyboard_journey_check: OK")
    add_test(NAME governance.keyboard_journey_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/keyboard_journey_check.py" --self-test)
    set_tests_properties(governance.keyboard_journey_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-569: owner walkthrough checklist (items pending, references exist, feedback dated and sourced, wording)
    add_test(NAME governance.owner_walkthrough COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_walkthrough_check.py")
    set_tests_properties(governance.owner_walkthrough PROPERTIES PASS_REGULAR_EXPRESSION "owner_walkthrough_check: OK")
    add_test(NAME governance.owner_walkthrough_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_walkthrough_check.py" --self-test)
    set_tests_properties(governance.owner_walkthrough_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # CI fix (Qt 6.8): no elaborated 'class QXxx*' inside a namespace (it declares a namespace-local QXxx when no Qt
    # header pre-declared ::QXxx); the self-test runs the planted and clean fixtures of tests/fixtures/qt_forward_decl
    add_test(NAME governance.qt_forward_decl COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_forward_decl_check.py")
    set_tests_properties(governance.qt_forward_decl PROPERTIES PASS_REGULAR_EXPRESSION "qt_forward_decl_check: OK")
    add_test(NAME governance.qt_forward_decl_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_forward_decl_check.py" --self-test)
    set_tests_properties(governance.qt_forward_decl_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-570: recorded gate evidence (exact commit, clean tree, log hashes, Release + Qt-free core steps, complete test
    # logs) for the latest recorded gate, offline; the self-test plants every refusal class including missing tests and
    # hosted-CI failures. The full verify (same-commit ctest -N list and hosted CI) is a lead step, not run here.
    add_test(NAME governance.gate_evidence COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/gate_evidence_check.py" manifests)
    set_tests_properties(governance.gate_evidence PROPERTIES PASS_REGULAR_EXPRESSION "gate_evidence_check manifests: OK")
    add_test(NAME governance.gate_evidence_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/gate_evidence_check.py" --self-test)
    set_tests_properties(governance.gate_evidence_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-143: module boundaries (include and link rules with ADR traceability)
    add_test(NAME governance.architecture_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_arch_check.py")
    add_test(NAME governance.architecture COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/arch_check.py")
    # B6: no Qt or network header in any mg_core source or header (worktrees no longer build the core tree; the
    # self-test injects each include class into a temporary copy and expects a refusal).
    add_test(NAME governance.qt_free_core COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_free_core_check.py")
    set_tests_properties(governance.qt_free_core PROPERTIES PASS_REGULAR_EXPRESSION "qt_free_core_check: OK")
    add_test(NAME governance.qt_free_core_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_free_core_check.py" --self-test)
    set_tests_properties(governance.qt_free_core_selftest PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-336 governance.edit_paths(_negative): mg_repo_check edit-paths, tests/repo_check/batches/r6-260.cmake (MG-836).
    # MG-144: threat register traceability, generated threat model and tool-surface policy
    add_test(NAME governance.threat_model_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_threat_check.py")
    add_test(NAME governance.threat_model COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/threat_check.py")
    # MG-145: frozen preregistration, sealed holdout, reproducibility manifest and pending human evidence
    add_test(NAME governance.protocol_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_protocol_check.py")
    add_test(NAME governance.protocol COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/protocol_check.py" check)
    # MG-146: round-2 gate audit (fabricated/stale passes, spec completeness, dependency chain) and owner review
    add_test(NAME governance.round2_audit COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round2_audit.py")
    # MG-146 governance.owner_review: mg_ledger owner-review --check, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-104/MG-295/MG-526: committed REAPER import reports vs the independent SMF reader (no REAPER needed)
    add_test(NAME governance.daw_reaper_reports COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/daw/reaper_report_compare.py"
             "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-104")
    set_tests_properties(governance.daw_reaper_reports PROPERTIES PASS_REGULAR_EXPRESSION "daw_reaper_reports: OK")
    # MG-295/MG-104/MG-526: committed Ableton Live import reports vs the independent SMF reader (no Live needed;
    # runs without reports are reported as pending, never as agreement)
    add_test(NAME governance.daw_ableton_reports COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/daw/ableton_report_compare.py"
             "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-295")
    set_tests_properties(governance.daw_ableton_reports PROPERTIES PASS_REGULAR_EXPRESSION "daw_ableton_reports: OK")
    # Owner validation scripts (scripts/owner): PowerShell parse, safety rules and side-effect-free dry runs.
    add_test(NAME governance.owner_scripts COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_scripts_check.py")
    set_tests_properties(governance.owner_scripts PROPERTIES PASS_REGULAR_EXPRESSION "owner_scripts_check: OK" TIMEOUT 600)
    add_test(NAME governance.owner_scripts_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_scripts_check.py" --self-test)
    # MG-137 governance.baseline_report: mg_ledger baseline report --check-stale, tests/ledger_cpp/CMakeLists.txt (MG-839).
    # MG-578: Round 3 migration audit (contiguous 581 IDs, MG-001..301 preserved vs c8955b1 with no status reset,
    # MG-302..581 equal the append manifest and plan; also runs baseline_check and ledger validate) and its negative tests
    add_test(NAME governance.round3_migration COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_migration_check.py" check)
    set_tests_properties(governance.round3_migration PROPERTIES PASS_REGULAR_EXPRESSION "round3 migration: OK" TIMEOUT 300)
    add_test(NAME governance.round3_migration_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round3_migration.py")
    # MG-582: Round 4 migration audit (Round 3 plan archived byte-identical, 29 active entries equal the owner plan,
    # manifest equals the plan, ledger pre-extend 581 or extended 610 with prior records unchanged vs round4 baseline)
    # and the negative suites of the audit and of `ledger.py extend --round 4` (temporary copies only)
    add_test(NAME governance.round4_migration COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_migration_check.py" check)
    set_tests_properties(governance.round4_migration PROPERTIES PASS_REGULAR_EXPRESSION "round4 migration: OK" TIMEOUT 300)
    add_test(NAME governance.round4_migration_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round4_migration.py")
    set_tests_properties(governance.round4_migration_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.ledger_extend_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_extend.py")
    # MG-840: the binding cases run `mg_ledger bind` (binary path in MG_LEDGER)
    set_tests_properties(governance.ledger_extend_negative PROPERTIES TIMEOUT 600
        ENVIRONMENT "MG_LEDGER=$<TARGET_FILE:mg_ledger>")
    # MG-612: Round 5 migration audit (Round 4 plan archived byte-identical, 32 active entries equal the owner plan,
    # manifest equals the plan, ledger pre-extend 611 or extended 643 with prior records unchanged vs round5 baseline)
    # and the negative suites of the audit and of `ledger.py extend --round 5` (temporary copies only)
    add_test(NAME governance.round5_migration COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round5_migration_check.py" check)
    set_tests_properties(governance.round5_migration PROPERTIES PASS_REGULAR_EXPRESSION "round5 migration: OK" TIMEOUT 300)
    add_test(NAME governance.round5_migration_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round5_migration.py")
    set_tests_properties(governance.round5_migration_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.ledger_extend_round5_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_extend_round5.py")
    set_tests_properties(governance.ledger_extend_round5_negative PROPERTIES TIMEOUT 600)
    # Round 6 bootstrap preparation: R6 -> MG ids in the proposal mg_order (R6-number order refused), plan entries
    # parse back to the same records, dry-run extend on temporary ledger/plan copies validates (synthetic proposals).
    # MG-840 (R6-264): `mg_ledger round bootstrap|amend` and `mg_ledger amend-round6` against round6_bootstrap.py and
    # `ledger.py amend-round6` on scratch copies (exit codes, stdout, every written file byte for byte;
    # tests/ledger_cpp/round_diff.cmake replaces tests/scripts/test_round6_bootstrap.py; needs full git history)
    add_test(NAME governance.round6_bootstrap COMMAND ${CMAKE_COMMAND} -DMG_LEDGER=$<TARGET_FILE:mg_ledger> -DPYTHON=${Python3_EXECUTABLE} -DREPO=${PROJECT_SOURCE_DIR} -DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/round_diff -P ${PROJECT_SOURCE_DIR}/tests/ledger_cpp/round_diff.cmake)
    set_tests_properties(governance.round6_bootstrap PROPERTIES TIMEOUT 600
        PASS_REGULAR_EXPRESSION "round_diff.cmake: all cases (SAME|CHECKED)")
    # MG-644: Round 6 tooling bootstrap - extend --round 6 on ledger copies (643 -> 827, prior records unchanged, refusals)
    # and the Round 6 migration audit (Round 5 archive, active plan, id map, manifest, ledger states, path rules)
    add_test(NAME governance.ledger_extend_round6 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_extend_round6.py")
    set_tests_properties(governance.ledger_extend_round6 PROPERTIES TIMEOUT 600)
    add_test(NAME governance.round6_migration COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round6_migration.py")
    set_tests_properties(governance.round6_migration PROPERTIES TIMEOUT 600)
    # Round 6 amendments in sequence: a second amendment (cpptools, MG ids after MG-835) on copies of the proposal,
    # id map, plans and ledger: refusals, dry run, idempotence, earlier records unchanged, audit, pre-amend helpers
    add_test(NAME governance.round6_amend_sequence COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round6_amend_sequence.py")
    set_tests_properties(governance.round6_amend_sequence PROPERTIES TIMEOUT 600)
    # MG-649 (R6-245): sealed holdout hash file (72 files + set hash), brief-target schema, no holdout file in the
    # repository, authoring record without instrument paths, R6-245 before batch 5; negative self-tests first
    add_test(NAME governance.r6_holdout_sealed COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/holdout_sealed/check_holdout_sealed.py" --all)
    set_tests_properties(governance.r6_holdout_sealed PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "holdout sealed: OK" TIMEOUT 300)
    # MG-659 (R6-004): frozen main fixture set (24 briefs with target sidecars, 24 MGL songs, planted-transform seeds):
    # manifest hashes and set hash, seeded redraw, prose and song targets, holdout seal by hash, fixture change after a
    # recorded run; planted-defect self-test first
    add_test(NAME governance.r6_fixture_manifest COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/fixture_manifest/check_fixture_manifest.py" --all)
    set_tests_properties(governance.r6_fixture_manifest PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "fixture manifest: OK" TIMEOUT 300)
    # MG-664 (R6-220): recorded-plan corpus loader (single reader of recorded LLM data): planted duplicate, conflicting
    # duplicate, hash mismatch and unknown source on a fixture tree; frozen prompt attribute sidecars; single-reader scan
    add_test(NAME governance.r6_corpus_loader COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/test_corpus_loader.py")
    set_tests_properties(governance.r6_corpus_loader PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "corpus loader: OK" TIMEOUT 300)
    # MG-664 (R6-220): source census regenerated from the committed evidence equals the committed census; X8 counts
    add_test(NAME governance.r6_corpus_census COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/corpus/test_corpus_census.py")
    set_tests_properties(governance.r6_corpus_census PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "corpus census: OK" TIMEOUT 300)
    # MG-672 (R6-160): stored Round 5 critique subset (MG-642 S5a/S5b with S4 facts) frozen through the R6-220 loader;
    # regeneration equality, facts/hashes/census rows, not-selected coverage; planted failures and a network scan
    add_test(NAME governance.r6_critique_stored_corpus COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/critique/stored/test_critique_stored_corpus.py")
    set_tests_properties(governance.r6_critique_stored_corpus PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "critique stored corpus: OK" TIMEOUT 300)
    # MG-666 (R6-002): preregistered experiment runner (scripts/r6/run_experiment.py) on planted roots: frozen entry hash,
    # manifest/attempt/deviation/result files, outcome wording, method gate, raw p only, evidence-build checks through
    # --version --json, frozen claim-table rules; statistics parity with paired_stats.h (program r6_stats_parity)
    set(_mg_r6_runner_bins --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
    foreach(_mg_r6_rt IN ITEMS runner:test_runner runner_method_gate:test_method_gate runner_raw_p_only:test_raw_p_only
            runner_wrong_build:test_wrong_build runner_bin_root:test_bin_root claim_table_rules_frozen:test_claim_table_rules
            runner_refuses_changed_hash:test_refuses_changed_hash runner_null_report:test_null_report)
        string(REPLACE ":" ";" _mg_r6_pair "${_mg_r6_rt}")
        list(GET _mg_r6_pair 0 _mg_r6_name)
        list(GET _mg_r6_pair 1 _mg_r6_script)
        add_test(NAME governance.r6_${_mg_r6_name} COMMAND ${Python3_EXECUTABLE} -I
                 "${CMAKE_CURRENT_SOURCE_DIR}/r6/runner/${_mg_r6_script}.py" ${_mg_r6_runner_bins})
        set_tests_properties(governance.r6_${_mg_r6_name} PROPERTIES LABELS governance
                             PASS_REGULAR_EXPRESSION "r6_${_mg_r6_name}: OK" TIMEOUT 600)
    endforeach()
    add_test(NAME governance.r6_stats_parity COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/runner/test_stats_parity.py"
             --core-tests "$<TARGET_FILE:mg_core_tests>")
    set_tests_properties(governance.r6_stats_parity PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_stats_parity: OK" TIMEOUT 300)
    # MG-140: research source register (offline structural check + negative cases on temp copies)
    add_test(NAME governance.research_register COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_research_check.py")
    # RP-174: one-file-per-entry source register (register/), duplicate and union-merge-damage validator, shim,
    # migration round trip and temp-repo merge cases.
    add_test(NAME governance.source_register_duplicates COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/source_register_check.py")
    set_tests_properties(governance.source_register_duplicates PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "source register: 0 errors, [0-9]+ warnings")
    add_test(NAME governance.source_register_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_source_register_check.py")
    set_tests_properties(governance.source_register_negative PROPERTIES LABELS governance TIMEOUT 300)
    # MG-303 task analysis: every journey step resolves to a committed MG-302 inventory id (Qt-free, both presets).
    add_test(NAME ux.task_analysis COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_analysis_check.py")
    add_test(NAME ux.task_analysis_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_task_analysis_check.py")
    # MG-290: research backlog (items, evidence, sources, before/after measurements against the committed reports)
    add_test(NAME governance.research_backlog COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/research_backlog.py" check)
    set_tests_properties(governance.research_backlog PROPERTIES PASS_REGULAR_EXPRESSION "research backlog: OK")
    add_test(NAME governance.research_backlog_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_research_backlog.py")
    # MG-317: Round 3 workspace ADR (alternatives, single authority, ownership table, rules) and its negative fixture.
    add_test(NAME governance.workspace_adr COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_adr_check.py")
    set_tests_properties(governance.workspace_adr PROPERTIES PASS_REGULAR_EXPRESSION "workspace_adr_check: OK")
    add_test(NAME governance.workspace_adr_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_adr_check.py"
             --adr "${MG_FIXTURE_DIR}/workspace/adr_negative.md")
    set_tests_properties(governance.workspace_adr_negative PROPERTIES WILL_FAIL TRUE)
    # MG-319: independent SQLite oracle (Python sqlite3, test-time only) executes the schema, seed and negative fixtures.
    add_test(NAME governance.workspace_schema_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_schema.py")
    set_tests_properties(governance.workspace_schema_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_schema_oracle: OK")
    # MG-320: independent hash oracle (Python hashlib) over the envelope components dumped by the core check.
    add_test(NAME governance.workspace_envelope_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_envelope.py"
             $<TARGET_FILE:mg_core_tests> --program workspace_envelope_core_check "${CMAKE_CURRENT_BINARY_DIR}/workspace_envelope_oracle")
    set_tests_properties(governance.workspace_envelope_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_envelope_oracle: OK")
    # MG-322: no direct database access outside the storage adapter; every contract command implemented.
    add_test(NAME governance.workspace_access COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_access_check.py")
    set_tests_properties(governance.workspace_access PROPERTIES PASS_REGULAR_EXPRESSION "workspace_access_check: OK")
    add_test(NAME governance.workspace_access_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_access_check.py"
             --root "${MG_FIXTURE_DIR}/workspace/access_negative")
    set_tests_properties(governance.workspace_access_negative PROPERTIES WILL_FAIL TRUE)
    # MG-323: values spliced into adapter SQL text are reported (both call sites of the fixture).
    add_test(NAME governance.workspace_access_negative_sql COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_access_check.py"
             --root "${MG_FIXTURE_DIR}/workspace/access_negative_sql")
    set_tests_properties(governance.workspace_access_negative_sql PROPERTIES
        PASS_REGULAR_EXPRESSION "spliced.cpp:4 .*\n.*spliced.cpp:6 ")

    # MG-315: Round 3 evaluation protocol (owner walkthroughs, optional consenting sessions, accessibility, local
    # instrumentation); rejects automation or owner walkthroughs presented as participant research.
    add_test(NAME governance.evaluation_protocol COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/evaluation_protocol_check.py")
    set_tests_properties(governance.evaluation_protocol PROPERTIES PASS_REGULAR_EXPRESSION "evaluation protocol: OK")
    add_test(NAME governance.evaluation_protocol_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_evaluation_protocol_check.py")
    set_tests_properties(governance.evaluation_protocol_negative PROPERTIES PASS_REGULAR_EXPRESSION "evaluation protocol selftest: all [0-9]+ defects detected")
    # MG-540: owner Narrator and high-contrast walkthrough (scripts, records, limitations; results only when recorded).
    add_test(NAME governance.accessibility_review COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_review_check.py")
    set_tests_properties(governance.accessibility_review PROPERTIES PASS_REGULAR_EXPRESSION "accessibility review: OK")
    add_test(NAME governance.accessibility_review_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_review_check.py" --self-test)
    set_tests_properties(governance.accessibility_review_negative PROPERTIES PASS_REGULAR_EXPRESSION "accessibility review selftest: all [0-9]+ defects detected")
    # MG-541: no unsupported accessibility claim in docs, accessibility specs or user-visible studio strings.
    add_test(NAME governance.accessibility_claims COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_claims_check.py")
    set_tests_properties(governance.accessibility_claims PROPERTIES PASS_REGULAR_EXPRESSION "accessibility claims: OK")
    add_test(NAME governance.accessibility_claims_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_claims_check.py" --self-test)
    set_tests_properties(governance.accessibility_claims_negative PROPERTIES PASS_REGULAR_EXPRESSION "accessibility claims selftest: all [0-9]+ claims detected")
    # MG-608: Round 4 accessibility gate report (surfaces from the gate test, owner rows pending, no unsupported claims).
    add_test(NAME governance.round4_accessibility_gate COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_accessibility_gate_check.py")
    set_tests_properties(governance.round4_accessibility_gate PROPERTIES PASS_REGULAR_EXPRESSION "round4 accessibility gate: OK surfaces=18")
    add_test(NAME governance.round4_accessibility_gate_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_accessibility_gate_check.py" --self-test)
    set_tests_properties(governance.round4_accessibility_gate_negative PROPERTIES PASS_REGULAR_EXPRESSION "round4 accessibility gate selftest: all 6 defects detected")
    # MG-495: provider privacy notice and review (recipients, unknown retention, no unattributed blanket privacy or
    # zero-retention claims) and its negative self-test.
    add_test(NAME governance.provider_privacy COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/provider_privacy_check.py")
    set_tests_properties(governance.provider_privacy PROPERTIES PASS_REGULAR_EXPRESSION "provider privacy: OK")
    add_test(NAME governance.provider_privacy_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_provider_privacy_check.py")
    set_tests_properties(governance.provider_privacy_negative PROPERTIES PASS_REGULAR_EXPRESSION "provider privacy selftest: all [0-9]+ defects detected")
    # MG-301: final reconciliation (negative suite on synthetic temp repositories; live integrity verify, where
    # pending features are listed as next actions and only integrity errors fail)
    add_test(NAME governance.final_reconcile_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile.py")
    set_tests_properties(governance.final_reconcile_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.final_reconcile COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/final_reconcile.py" verify)
    set_tests_properties(governance.final_reconcile PROPERTIES PASS_REGULAR_EXPRESSION "final reconciliation: (incomplete|complete)" TIMEOUT 300)
    # MG-580: final reconciliation over all 581 IDs when the ledger declares the Round 3 extension (synthetic 581-ID
    # repositories; the MG-301 suite above stays unchanged)
    add_test(NAME governance.final_reconcile_round3_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile_round3.py")
    set_tests_properties(governance.final_reconcile_round3_negative PROPERTIES TIMEOUT 900)
    # MG-610: Round 4 summary of the final reconciliation (611-ID synthetic repositories: incomplete while MG-607/609/610
    # are pending, complete once they pass, owner checks never counted as passed, R13)
    add_test(NAME governance.final_reconcile_round4_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile_round4.py")
    set_tests_properties(governance.final_reconcile_round4_negative PROPERTIES TIMEOUT 900)
    # MG-584: Round 4 information-architecture catalogue covers every inventory menu, action, dock, dialog and Studio 2.0
    # dock tab; no primary item homed only in the View menu, Panels tab or palette; negative self-test on temp repos.
    add_test(NAME governance.ia_catalogue COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ia_catalogue_check.py")
    set_tests_properties(governance.ia_catalogue PROPERTIES PASS_REGULAR_EXPRESSION "ia catalogue: [0-9]+ items, [0-9]+ inventory ids covered, 0 orphans, 0 defects")
    add_test(NAME governance.ia_catalogue_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ia_catalogue_check.py")
    set_tests_properties(governance.ia_catalogue_negative PROPERTIES PASS_REGULAR_EXPRESSION "ia catalogue selftest: all [0-9]+ defects detected")
    # MG-571: release readiness gate (negative suite on synthetic temp repositories; live verify: one status per area,
    # owner-pending listed, release always HOLD; only integrity errors fail)
    add_test(NAME governance.release_readiness_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_release_readiness.py")
    set_tests_properties(governance.release_readiness_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.release_readiness COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/release_readiness.py" verify)
    set_tests_properties(governance.release_readiness PROPERTIES PASS_REGULAR_EXPRESSION "release readiness integrity: OK[\r\n]+release readiness: (go|pending|no-go). release: HOLD \\(OD-4\\)" TIMEOUT 300)
    # RP-173 integrity (MG-643 FR-010, MG-619 FR-016): final_reconcile, release_readiness and the Round 5 handoff and
    # migration checks run under a guard that refuses sockets, ref-writing git commands and writes outside temp; tags
    # and the ledger byte-identical afterwards; the plan lint sources use no file or network API.
    add_test(NAME governance.reconcile_no_side_effects COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_reconcile_no_side_effects.py")
    set_tests_properties(governance.reconcile_no_side_effects PROPERTIES PASS_REGULAR_EXPRESSION "reconcile no side effects: OK" TIMEOUT 600)
    # MG-581: Round 3 handoff (open work and owner actions complete against the live ledger, limitations cite evidence,
    # checkpoint current)
    add_test(NAME governance.handoff COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/handoff_check.py")
    set_tests_properties(governance.handoff PROPERTIES PASS_REGULAR_EXPRESSION "handoff: OK")
    add_test(NAME governance.handoff_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/handoff_check.py" --self-test)
    set_tests_properties(governance.handoff_negative PROPERTIES PASS_REGULAR_EXPRESSION "handoff selftest: all [0-9]+ defects detected" TIMEOUT 300)
    # MG-579: release and packaging documentation (Qt modules equal the build, owner decisions, owner-only checks
    # separated, README accuracy, no publication claim)
    add_test(NAME governance.release_docs COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/release_docs_check.py")
    set_tests_properties(governance.release_docs PROPERTIES PASS_REGULAR_EXPRESSION "release docs: OK")
    add_test(NAME governance.release_docs_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/release_docs_check.py" --self-test)
    set_tests_properties(governance.release_docs_negative PROPERTIES PASS_REGULAR_EXPRESSION "release docs selftest: all [0-9]+ defects detected" TIMEOUT 300)

    # MG-304..MG-308: Round 3 human-factors research notes (structure, sources, traceability, no observed-user claims)
    add_test(NAME research.round3_mg304 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-304)
    set_tests_properties(research.round3_mg304 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-304: OK \\(18/18 guidelines traced")
    add_test(NAME research.round3_mg305 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-305)
    set_tests_properties(research.round3_mg305 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-305: OK \\([0-9]+ findings, 18/18 heuristics assessed")
    add_test(NAME research.round3_mg306 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-306)
    set_tests_properties(research.round3_mg306 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-306: OK \\([0-9]+ conventions, [4-5] verified DAWs")
    add_test(NAME research.round3_mg307 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-307)
    set_tests_properties(research.round3_mg307 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-307: OK \\(([5-9]|[1-9][0-9]+) primary studies")
    add_test(NAME research.round3_mg308 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-308)
    set_tests_properties(research.round3_mg308 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-308: OK \\([0-9]+ checklist items, 17/17 required criteria")
    add_test(NAME research.round3_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round3_research_check.py")
    # MG-300: documentation checker driven by the built tools (verified examples, count markers, generated MGL pages,
    # removed-model rule, internal links, sample compositions) and its negative self-test.
    # midigenesis_ws needs Qt (mg_workspace_qt): the Qt-free core preset has no such target and skips the CLI examples.
    set(_mg_docs_ws_args)
    if(TARGET midigenesis_ws)
        set(_mg_docs_ws_args --ws $<TARGET_FILE:midigenesis_ws>)
    endif()
    add_test(NAME docs.check COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/docs_check.py"
        --midigenesis $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp> --metric-tool $<TARGET_FILE:mg_core_tests> --program metric_tool
        ${_mg_docs_ws_args})
    set_tests_properties(docs.check PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "docs check: [0-9]+ blocks/[0-9]+ commands verified, .*[^0-9] 0 defects")
    # MG-572: midigenesis_ws (mg_workspace_qt) needs the Qt runtime and its SQL driver plugin, as workspace.ws_cli_process.
    set_tests_properties(docs.check PROPERTIES ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-149 follow-up: docs/mgl/grammar.md names every lexer keyword (src/mgl/lexer.cpp) and every mgl example in it
    # validates with the built CLI; negative self-test injects one defect per rule.
    add_test(NAME docs.mgl_grammar_complete COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/check_mgl_grammar_doc.py"
        --midigenesis $<TARGET_FILE:midigenesis>)
    set_tests_properties(docs.mgl_grammar_complete PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "mgl grammar doc: OK keywords=[0-9]+ examples=[0-9]+ validated=[1-9]")
    add_test(NAME docs.mgl_grammar_complete_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/check_mgl_grammar_doc.py"
        --midigenesis $<TARGET_FILE:midigenesis> --self-test)
    set_tests_properties(docs.mgl_grammar_complete_negative PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "mgl grammar doc selftest: all [0-9]+ defects detected")
    # MG-572..MG-574: Round 3 user guides - schema tables and migration numbers, menu paths and keys, cited tests
    # (registered names from ctest itself), workflow traceability, native screenshots and links; negative self-test.
    foreach(_guide_feature 572 573 574)
        add_test(NAME docs.round3_guide_mg${_guide_feature} COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_guides_check.py"
            --feature MG-${_guide_feature} --ctest "${CMAKE_CTEST_COMMAND}" --build-dir "${CMAKE_BINARY_DIR}" --config $<CONFIG>)
        set_tests_properties(docs.round3_guide_mg${_guide_feature} PROPERTIES TIMEOUT 300
            PASS_REGULAR_EXPRESSION "round3 guide MG-${_guide_feature}: OK")
    endforeach()
    # MG-605: panel reference generated from the MG-584 IA catalogue; fails on an undocumented, extra or stale entry.
    add_test(NAME docs.panel_reference COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/panel_reference.py")
    set_tests_properties(docs.panel_reference PROPERTIES PASS_REGULAR_EXPRESSION "panel reference: [0-9]+ entries, [0-9]+ groups, 0 defects")
    add_test(NAME docs.panel_reference_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_panel_reference.py")
    set_tests_properties(docs.panel_reference_negative PROPERTIES PASS_REGULAR_EXPRESSION "panel reference selftest: all [0-9]+ defects detected")
    # MG-606: Round 4 scripted journeys summary, rendered from the task success record (scripted, not a usability result).
    add_test(NAME docs.round4_scripted_journeys COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_journeys_report.py")
    set_tests_properties(docs.round4_scripted_journeys PROPERTIES PASS_REGULAR_EXPRESSION "round4 scripted journeys: OK journeys=8 runs=3")
    # Fix after MG-180 (research mismatch item 4): the documented audit/wire-log field lists equal the code's lists.
    add_test(NAME docs.audit_fields COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/audit_fields_doc_check.py")
    set_tests_properties(docs.audit_fields PROPERTIES PASS_REGULAR_EXPRESSION "audit_fields_doc_check: OK")
    add_test(NAME docs.audit_fields_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/audit_fields_doc_check.py" --self-test)
    set_tests_properties(docs.audit_fields_selftest PROPERTIES PASS_REGULAR_EXPRESSION "audit_fields_doc_check: self-test OK")
    # RP-178 bug audit F8-02/F8-03: the song budget cites the recorded real song run and is not below its cost; the
    # troubleshooting page describes the real crash recovery (workspace prompt, journal prompt) cited to code and tests.
    add_test(NAME docs.guide_audit_facts COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/guide_audit_facts_check.py")
    set_tests_properties(docs.guide_audit_facts PROPERTIES PASS_REGULAR_EXPRESSION "guide audit facts: [0-9]+ checks, 0 defects")
    add_test(NAME docs.guide_audit_facts_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/guide_audit_facts_check.py" --self-test)
    set_tests_properties(docs.guide_audit_facts_negative PROPERTIES PASS_REGULAR_EXPRESSION "guide audit facts selftest: all [0-9]+ defects detected")
    add_test(NAME docs.round4_scripted_journeys_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_journeys_report.py" --self-test)
    set_tests_properties(docs.round4_scripted_journeys_negative PROPERTIES PASS_REGULAR_EXPRESSION "round4 scripted journeys selftest: all 5 defects detected")
    # MG-604: the AI-first quickstart (same file as MG-573) - eleven flow steps in order, no retired or obsolete menu
    # paths, plus the MG-573 rules (menus, keys, cited tests, workflow traceability, native screenshots, links).
    add_test(NAME docs.round4_guide_mg604 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_guides_check.py"
        --feature MG-604 --ctest "${CMAKE_CTEST_COMMAND}" --build-dir "${CMAKE_BINARY_DIR}" --config $<CONFIG>)
    set_tests_properties(docs.round4_guide_mg604 PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "round3 guide MG-604: OK")
    add_test(NAME docs.round3_guides_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round3_guides_check.py")
    set_tests_properties(docs.round3_guides_negative PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "round3 guides selftest: all [0-9]+ defects detected")
    add_test(NAME docs.check_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_docs_check.py" $<TARGET_FILE:midigenesis>)
    set_tests_properties(docs.check_negative PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "docs check selftest: all [0-9]+ defects detected")
    add_test(NAME oracle.rng_reference COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/xoshiro_oracle.py" 0)
    set_tests_properties(oracle.rng_reference PROPERTIES PASS_REGULAR_EXPRESSION "^0x99ec5f36cb75f2b4 ")
    # test_ledger.py writes a private .autonomy/evidence/_selftest-<pid>-<id>.log per case; baseline_negative copies
    # cited .autonomy evidence. The lock keeps the two apart without serializing the whole suite (baseline_negative
    # takes the same lock in tests/ledger_cpp/CMakeLists.txt, MG-839).
    set_tests_properties(governance.ledger_validator PROPERTIES RESOURCE_LOCK mg_autonomy_evidence)
    # MG-258+: oracle.metric_families moved to tests/oracles/CMakeLists.txt (C++ oracle, MG-843).
    # MG-273: independent recomputation of calibration quantiles, bands and held-out coverage.
    add_test(NAME oracle.metric_calibration COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/calibration_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program metric_tool)
    set_tests_properties(oracle.metric_calibration PROPERTIES PASS_REGULAR_EXPRESSION "targets, 0 mismatches" TIMEOUT 600)
    # MG-274: brute-force Pareto dominance and front oracle on synthetic objective vectors.
    add_test(NAME oracle.multiobjective_ranking COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/ranking_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program metric_tool)
    set_tests_properties(oracle.multiobjective_ranking PROPERTIES PASS_REGULAR_EXPRESSION "policies, 0 mismatches")
    # MG-285: brute-force signed-rank enumeration and Holm oracle on constructed differences (no ratings).
    add_test(NAME oracle.study_statistics COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/study_stats_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program study_tool)
    set_tests_properties(oracle.study_statistics PROPERTIES PASS_REGULAR_EXPRESSION "cases, 0 mismatches")
    # MG-287: independent Spearman, Kendall tau-b and Krippendorff alpha oracle on constructed data (no ratings).
    add_test(NAME oracle.validity_statistics COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/validity_stats_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program validity_tool)
    set_tests_properties(oracle.validity_statistics PROPERTIES PASS_REGULAR_EXPRESSION "cases, 0 mismatches")
    # Round 3 UX/design document checks (MG-309..MG-313).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round3_ux.cmake")
    # Round 3 research review gate (MG-316).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round3_research.cmake")
    # Round 3 documentation guides (MG-575..MG-577).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round3_guides.cmake")
    # Round 4 research notes (MG-583 onward).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round4_research.cmake")
    # Round 5 research notes (MG-613 onward).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round5_research.cmake")
    # MG-650 (R6-247) claims-code alignment checks (README, engines guide, MG-215 amendment).
    include("${CMAKE_CURRENT_SOURCE_DIR}/r6/claims_docs/claims_docs.cmake")
    # MG-663 (R6-086) citation integrity check in the release (offline, read-only; three governance tests).
    include("${CMAKE_CURRENT_SOURCE_DIR}/r6/paper/citations/citations.cmake")
endif()

# MG-652 (R6-250): process tooling - pre-merge freshness, ledger lint, per-area test lists, generated files, merge order,
# spec freeze. Offline; planted repositories live in private temporary directories.
if(Python3_FOUND)
    set(_mg652 "${CMAKE_CURRENT_SOURCE_DIR}/r6/process")
    # MG-840 (R6-264): pre-merge freshness, merge order and spec freeze run on `mg_ledger premerge` (cmake -P drivers on
    # scratch repositories, tests/r6/process/planted.cmake; Python only as the reference oracle beside it).
    add_test(NAME governance.r6_premerge_freshness COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
             "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
             "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/premerge_freshness" -P "${_mg652}/premerge_freshness.cmake")
    # MG-840 (R6-264): ledger lint and generated files run on mg_ledger (cmake -P drivers; Python only as the reference
    # oracle beside it).
    add_test(NAME governance.r6_ledger_lint COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
             "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
             "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/ledger_lint" -P "${_mg652}/ledger_lint.cmake")
    add_test(NAME governance.r6_test_lists_per_area COMMAND ${Python3_EXECUTABLE} -I "${_mg652}/test_test_lists_per_area.py"
             --ctest "${CMAKE_CTEST_COMMAND}" --build-dir "${CMAKE_BINARY_DIR}" --config $<CONFIG>
             --options "QT=${MIDIGENESIS_BUILD_QT}")
    add_test(NAME governance.r6_generated_files_regenerated COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
             "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
             "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/generated_files" -P "${_mg652}/generated_files.cmake")
    add_test(NAME governance.r6_merge_order COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
             "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
             "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/merge_order" -P "${_mg652}/merge_order.cmake")
    add_test(NAME governance.r6_spec_frozen_at_gate COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
             "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
             "-DSCRATCH=${CMAKE_BINARY_DIR}/r6_process/spec_frozen" -P "${_mg652}/spec_frozen.cmake")
    set_tests_properties(governance.r6_premerge_freshness governance.r6_ledger_lint PROPERTIES TIMEOUT 300)
endif()

# MG-651 (R6-249) stable goldens: structural MCP oracle, one update path, pin classes, re-pin causes (one include block).
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/goldens/goldens_tests.cmake")

# MG-661 (R6-049): frozen human-reference band file vs the paper lit records, the metric registry and the built-in table
# (self-test on mutated copies first). Offline.
if(Python3_FOUND)
    add_test(NAME governance.r6_style_band_sources COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/style_bands/check_style_band_sources.py")
    set_tests_properties(governance.r6_style_band_sources PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "style band sources: OK" TIMEOUT 120)
endif()

# MG-658 (R6-251): direct test of MG-641 FR-006 (no time stamp, absolute path or UUID-shaped id in journey records) and
# SC-005 (two oracle regenerations byte-identical); regenerates into its own temporary directories (no shared files),
# the process journey only where midigenesis_ws is built. Offline: scripted mock providers only.
if(Python3_FOUND)
    set(_mg658_ws "")
    if(TARGET midigenesis_ws)
        set(_mg658_ws "$<TARGET_FILE:midigenesis_ws>")
    endif()
    add_test(NAME governance.round5_journey_record_hygiene
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/hardening/check_journey_record_hygiene.py"
                --core-tests $<TARGET_FILE:mg_core_tests> --ws "${_mg658_ws}" --qt-bin "${MG_QT_BIN_DIR}")
    set_tests_properties(governance.round5_journey_record_hygiene PROPERTIES
        PASS_REGULAR_EXPRESSION "round5 journey record hygiene: OK" TIMEOUT 600)
endif()

# MG-841 (R6-265): `gate` workflow preset and cmake/gate.cmake (portable gate runner). cmake -P drivers on private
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
# MG-842 (R6-266): warm build slots with cmake/agent_slot.cmake on private scratch repositories (never the real slots).
# The refusals test runs the default pre-merge command (scripts/premerge_check.py) through MG_PYTHON; without a Python
# it exits 77 and CTest reports it as skipped, never as passed.
if(Python3_EXECUTABLE)
    set(_mg842_env "MG_PYTHON=${Python3_EXECUTABLE}")
else()
    set(_mg842_env "MG_PYTHON=")
endif()
foreach(_mg842_t cmake refusals)
    add_test(NAME governance.r6_agent_slot_${_mg842_t}
             COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_agent_slot_${_mg842_t}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/agent_slot/slot_${_mg842_t}_test.cmake")
    set_tests_properties(governance.r6_agent_slot_${_mg842_t} PROPERTIES TIMEOUT 300 ENVIRONMENT "${_mg842_env}"
                         SKIP_RETURN_CODE 77
                         PASS_REGULAR_EXPRESSION "r6_agent_slot_${_mg842_t}: OK"
                         FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL ")
endforeach()
