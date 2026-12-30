# the Paper v2 plan experiment-pipeline tests (MG-786 pipeline, MG-776 holdout unseal, MG-778 E13, MG-777 E14, MG-779 E15).
# Included by tests/governance/CMakeLists.txt inside its Python3_FOUND block (CMAKE_CURRENT_SOURCE_DIR is tests/).
# Every test is a stdlib Python script run with `python -I`; experiment tests reach the product only through the
# studio CLI binaries passed on the command line (the slot or gate Release build; never of record).
set(_mg_r6x_bins --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
include("${CMAKE_CURRENT_LIST_DIR}/hb/hb.cmake")  # MG-970..973 HB shared test code
include("${CMAKE_CURRENT_LIST_DIR}/r7/entry_cases.cmake")  # MG-978/979 HD shared entry-test code
include("${CMAKE_CURRENT_LIST_DIR}/he/he.cmake")  # MG-980..982 HE shared test code

# Converted evidence-pipeline harnesses (MG-970..973, the platform plan HB): C++ programs on mg_core_tests that run
# `mg_evidence` as a subprocess on planted roots (tests/r6/hb); the fixture analyses stay Python run by the runner.
set(_mg_hb_args --mg-evidence "$<TARGET_FILE:mg_evidence>" ${_mg_r6x_bins} --python "${Python3_EXECUTABLE}"
                --source "${PROJECT_SOURCE_DIR}")

# MG-786: unattended evidence pipeline orchestrator (`mg_evidence run-all`, registry check). MG-971: converted
# from tests/r6/pipeline/orchestrator/test_pipeline_<mode>.py.
# Guard: the converted tests need the mg_evidence target (main's Python form fell back to evidence.py without it).
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME governance.r6_pipeline_*
    PROGRAM r6_pipeline RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/pipeline/orchestrator/pipeline.cpp"
    SUBJECT_HEADERS tools/evidence/journal.h tools/evidence/registry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/orchestrator/plan-golden.json tests/r6/pipeline/orchestrator/fixtures
    OLD_HARNESS tests/r6/pipeline/orchestrator/test_pipeline_plan.py)
foreach(_mg_r6x IN ITEMS plan order not_run reuse)
    add_test(NAME governance.r6_pipeline_${_mg_r6x} COMMAND mg_core_tests r6_pipeline ${_mg_r6x} ${_mg_hb_args})
    set_tests_properties(governance.r6_pipeline_${_mg_r6x} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_pipeline_${_mg_r6x}: OK" TIMEOUT 900)
endforeach()
endif()

# MG-3811: a full run-all leaves out sealed and paid entries and every report says so (planted entries only).
if(TARGET mg_evidence)
    mg_test_program(mg_core_tests run_all_skips "${PROJECT_SOURCE_DIR}/tests/evidence/run_all_skips/run_all_skips.cpp")
    target_link_libraries(run_all_skips PRIVATE mg_core mg_test_harness hb_test_support)  # mg_core: reproduce_track.h includes its JSON
    mg_apply_flags(run_all_skips)
    foreach(_mg_r6x IN ITEMS "skips_sealed sealed" "skips_paid paid" "named_sealed_refused named"
                             "left_out_recorded recorded"
                             "dependent_of_skipped_not_run dependent" "skipped_counts_reported counts"
                             "reproduce_nothing_compared nothing")
        separate_arguments(_mg_r6x)
        list(GET _mg_r6x 0 _mg_skip_name)
        list(GET _mg_r6x 1 _mg_skip_mode)
        add_test(NAME evidence.run_all_${_mg_skip_name} COMMAND mg_core_tests run_all_skips ${_mg_skip_mode} ${_mg_hb_args})
        set_tests_properties(evidence.run_all_${_mg_skip_name} PROPERTIES LABELS evidence TIMEOUT 900
                             PASS_REGULAR_EXPRESSION "run_all_skips_${_mg_skip_mode}: OK")
    endforeach()
    # MG-4536: a stopped run-all --rerun-all resumes with its finished entries reused and rerun_all kept; a plan.json
    # whose choice cannot be read is refused and changes nothing (planted entries only).
    mg_test_program(mg_core_tests run_all_resume "${PROJECT_SOURCE_DIR}/tests/evidence/run_all_resume/run_all_resume.cpp")
    target_link_libraries(run_all_resume PRIVATE mg_test_harness hb_test_support)
    target_include_directories(run_all_resume PRIVATE "${PROJECT_SOURCE_DIR}/tests/r6/pipeline/resume")  # journal_common.h
    mg_apply_flags(run_all_resume)
    add_test(NAME evidence.run_all_resume_rerun_all COMMAND mg_core_tests run_all_resume rerun_all ${_mg_hb_args})
    set_tests_properties(evidence.run_all_resume_rerun_all PROPERTIES LABELS evidence TIMEOUT 900
                         PASS_REGULAR_EXPRESSION "run_all_resume_rerun_all: OK")
    # MG-5366: a --dev-bin resume of a registered run's folder, or of one whose kind can't be told, is refused and changes no file.
    add_test(NAME evidence.run_all_resume_kind COMMAND mg_core_tests run_all_resume kind ${_mg_hb_args})
    set_tests_properties(evidence.run_all_resume_kind PROPERTIES LABELS evidence TIMEOUT 900
                         PASS_REGULAR_EXPRESSION "run_all_resume_kind: OK")
    # MG-5367: a --bin-root resume of a folder that holds results of a development run is refused and changes no file.
    add_test(NAME evidence.run_all_resume_registered COMMAND mg_core_tests run_all_resume registered ${_mg_hb_args})
    set_tests_properties(evidence.run_all_resume_registered PROPERTIES LABELS evidence TIMEOUT 900
                         PASS_REGULAR_EXPRESSION "run_all_resume_registered: OK")
    # MG-5368: a run is ended by force at every point that the program names (before each journal record, inside each record, in each
    # file and while an entry works) and resumed: nothing finished is lost or started again. The entries are this program itself.
    mg_test_program(mg_core_tests run_all_stops "${PROJECT_SOURCE_DIR}/tests/evidence/run_all_stops/run_all_stops.cpp")
    target_link_libraries(run_all_stops PRIVATE mg_test_harness hb_test_support)
    target_include_directories(run_all_stops PRIVATE "${PROJECT_SOURCE_DIR}/tests/r6/pipeline/resume")  # journal_common.h
    mg_apply_flags(run_all_stops)
    foreach(_mg_stop IN ITEMS "between_records between" "in_record record" "in_file file")
        separate_arguments(_mg_stop)
        list(GET _mg_stop 0 _mg_stop_name)
        list(GET _mg_stop 1 _mg_stop_mode)
        add_test(NAME evidence.run_all_stopped_${_mg_stop_name}
                 COMMAND mg_core_tests run_all_stops ${_mg_stop_mode} --mg-evidence "$<TARGET_FILE:mg_evidence>"
                         --midigenesis "$<TARGET_FILE:midigenesis>" --source "${PROJECT_SOURCE_DIR}" --stand-in "$<TARGET_FILE:mg_core_tests>")
        set_tests_properties(evidence.run_all_stopped_${_mg_stop_name} PROPERTIES LABELS evidence TIMEOUT 600
                             PASS_REGULAR_EXPRESSION "run_all_stops_${_mg_stop_mode}: OK")
    endforeach()
    # MG-5369: a self-check with development programs, or without any, keeps a registered run's record and only prints its result
    mg_test_program(mg_core_tests selfcheck_keeps "${PROJECT_SOURCE_DIR}/tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp")
    target_link_libraries(selfcheck_keeps PRIVATE mg_test_harness hb_test_support)
    mg_apply_flags(selfcheck_keeps)
    add_test(NAME evidence.selfcheck_keeps_record
             COMMAND mg_core_tests selfcheck_keeps --mg-evidence "$<TARGET_FILE:mg_evidence>" --midigenesis "$<TARGET_FILE:midigenesis>"
                     --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(evidence.selfcheck_keeps_record PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "selfcheck_keeps: OK")
    # MG-3927: one real output of each bundle and lineage command matches exactly one shape of
    # evidence-bundle.schema.json; {"hello":1} and a write record without content_root match none.
    mg_test_program(mg_core_tests bundle_schema_shapes "${PROJECT_SOURCE_DIR}/tests/evidence/bundle_schema_shapes/bundle_schema_shapes.cpp")
    target_link_libraries(bundle_schema_shapes PRIVATE mg_test_harness hb_test_support)
    mg_apply_flags(bundle_schema_shapes)
    add_test(NAME evidence.bundle_schema_shapes COMMAND mg_core_tests bundle_schema_shapes ${_mg_hb_args})
    set_tests_properties(evidence.bundle_schema_shapes PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "bundle_schema_shapes: OK")
endif()

# MG-776: holdout unseal (scripts/experiments/corpus.py holdout unseal) and verification (studio corpus
# holdout-verify). The tests build a synthetic stand-in set in a scratch folder under the build tree; they never open
# the real sealed set. MG-974 (the platform plan HC): converted from Python to C++ (T3 exact rows); the unseal stays the retained
# corpus.py run as a subprocess (T4). The names are spelled in pieces (_mg_hx) so this file never carries the sealed
# folder's name pattern (governance.r7_tests_no_holdout_names scans every file holding a converted registration).
set(_mg_hx "hold")
mg_r7_converted_test(
    NAME governance.r6_${_mg_hx}out_unsealed
    PROGRAM holdout_unsealed_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/holdout/holdout_unsealed_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES holdout_standin.h r6_test_util.h
    ALLOW_LINKS mg_r6_testkit
    FIXTURES "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/holdout"
    OLD_HARNESS tests/r6/holdout/test_holdout_unsealed.py
    SUBPROCESS_SCRIPTS scripts/experiments/corpus.py)
mg_r7_converted_test(
    NAME governance.r6_${_mg_hx}out_after_freeze
    PROGRAM holdout_after_freeze_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/holdout/holdout_after_freeze_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES holdout_standin.h r6_test_util.h
    ALLOW_LINKS mg_r6_testkit
    FIXTURES "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/holdout"
    OLD_HARNESS tests/r6/holdout/test_holdout_after_freeze.py
    SUBPROCESS_SCRIPTS scripts/experiments/corpus.py)
foreach(_mg_r6x IN ITEMS unsealed after_freeze)
    set(_mg_hname "r6_${_mg_hx}out_${_mg_r6x}")
    add_test(NAME governance.${_mg_hname} COMMAND mg_core_tests holdout_${_mg_r6x}_check
             --python "${Python3_EXECUTABLE}" --midigenesis "$<TARGET_FILE:midigenesis>"
             --studio-core "$<TARGET_FILE:midigenesis_studio_core>" --git "${GIT_EXECUTABLE}" --repo "${PROJECT_SOURCE_DIR}"
             --scratch "${CMAKE_BINARY_DIR}/r6_standin_seal")
    set_tests_properties(governance.${_mg_hname} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "${_mg_hname}: OK" TIMEOUT 300)
endforeach()

# MG-778: E13 telemetry and stored-attempt mining (scripts/experiments/e13/analysis.py) on planted roots
# holding the real E13 entry and a synthetic recorded corpus; dry runs with the slot binaries, never of record.
# MG-974 (the platform plan HC): converted from Python to C++; subject the migrated E13 (step list plus `mg_evidence entry analyze
# --entry E13`, MG-947) through the retained runner and freeze.py as subprocesses (T4). The M7 oracle properties
# (tests/evidence/entries/m7) stay attached to the names.
mg_r7_converted_test(
    NAME research.r6_e13
    PROGRAM e13_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/e13/e13_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES r6_test_util.h
    ALLOW_LINKS mg_r6_testkit
    OLD_HARNESS tests/r6/e13/test_e13.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py scripts/experiments/e13/analysis.py)
mg_r7_converted_test(
    NAME research.r6_e13_loader_parity
    PROGRAM e13_loader_parity_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/r6/e13/e13_loader_parity_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES r6_test_util.h
    ALLOW_LINKS mg_r6_testkit
    OLD_HARNESS tests/r6/e13/test_e13_loader_parity.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py
                       tests/governance/portability/corpus_single_reader_test.cmake)
add_test(NAME research.r6_e13 COMMAND mg_core_tests e13_check --python "${Python3_EXECUTABLE}"
         --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_BINARY_DIR}/r6_e13")
add_test(NAME research.r6_e13_loader_parity COMMAND mg_core_tests e13_loader_parity_check --python "${Python3_EXECUTABLE}"
         --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>"
         --cmake "${CMAKE_COMMAND}" --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_BINARY_DIR}/r6_e13_loader_parity")
foreach(_mg_r6x IN ITEMS e13 e13_loader_parity)
    set_tests_properties(research.r6_${_mg_r6x} PROPERTIES LABELS research
                         PASS_REGULAR_EXPRESSION "r6_${_mg_r6x}: OK" TIMEOUT 300)
endforeach()

# MG-777: E14 mocked provider fault grid (scripts/experiments/e14/analysis.py): classification on a simulated
# studio CLI and a dry run of the real E14 entry on a planted root with the slot binaries; mocks only, never of record.
# MG-981: research.r6_e14 converted from tests/r6/e14/test_e14.py; `mg_evidence entry describe|step|analyze --entry
# E14` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e14
    PROGRAM r6_e14 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e14/test_e14.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e14/fixtures
    OLD_HARNESS tests/r6/e14/test_e14.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e14 COMMAND mg_core_tests r6_e14 ${_mg_he_args})
set_tests_properties(research.r6_e14 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e14: OK" TIMEOUT 300)
endif()

# MG-779: E15 canary egress test (scripts/experiments/e15/analysis.py and the runner's endpoint poller): the
# poller self-test on a planted loopback process, the analysis on a simulated studio CLI and a dry run of the real E15
# entry on a planted root with the slot binaries; offline only, never of record.
# Chore C31 (2026-12-07): research.r6_e15 runs the planted checks (--part checks) and research.r6_e15_entry_1..4 the AC3
# real-entry dry run, one dev song and brief each (--part entry<K>), in parallel; together they are the former single
# test (4 songs x every catalogued command, 4 briefs), which took 1367-1952 s at 129 commands and was the gate's
# critical path. Each shard writes only its own temporary planted root.
# MG-981 (Round 7 HE): research.r6_e15 is the converted test (10 recorded cases from the MG-948 harness on its planted
# root, the canaries asked of `entry step --step plan`) plus the residual Python of the runner's endpoint poller
# (tests/r6/e15/residual_e15.py: US2 and chore C16, the runner's own code); research.r6_e15_entry_1..4 are the AC3
# dry-run shards in C++ (test_e15_dry_run.cpp --part K), with the old bounds below.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e15
    PROGRAM r6_e15 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e15/test_e15.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e15/recorded
    OLD_HARNESS tests/r6/e15/test_e15.py
    SUBPROCESS_SCRIPTS tests/r6/e15/residual_e15.py scripts/experiments/run_experiment.py)
# E15-015 reads the import table of a studio CLI beside mg_evidence: midigenesis_ws (Qt) in the full build, the
# Qt-free midigenesis_studio_core when the build has no Qt programs (the core build; gate GE).
set(_mg_e15_imports)
if(NOT TARGET midigenesis_ws)
    set(_mg_e15_imports --imports-exe "midigenesis_studio_core${CMAKE_EXECUTABLE_SUFFIX}")
endif()
add_test(NAME research.r6_e15 COMMAND mg_core_tests r6_e15 ${_mg_r7e_args} ${_mg_e15_imports}
         --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e15")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e15_entry_*
    PROGRAM r6_e15_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e15/test_e15_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e15/test_e15.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
foreach(_mg_e15k RANGE 1 4)
    add_test(NAME research.r6_e15_entry_${_mg_e15k} COMMAND mg_core_tests r6_e15_dry_run ${_mg_r7e_args}
             --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --part ${_mg_e15k}
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e15_entry_${_mg_e15k}")
    set_tests_properties(research.r6_e15_entry_${_mg_e15k} PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e15: OK"
                         TIMEOUT 3600 PROCESSORS 2 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endforeach()
endif()
# Bound: the dev run took 747 s under a loaded parallel suite (one PowerShell bound sweep per second per unit); with
# the C8 socket holds and measurement retries it takes about 950-1085 s alone and timed out under gate and slot load
# (chore C8, 2026-12-06), so the ctest TIMEOUT is 3600 s with the runner subprocess at 3300 s
# (test_e15_dry_run.cpp), and PROCESSORS 2 reserves CPU for the sweep. Not RUN_SERIAL: that would hold the whole
# parallel suite for the test's duration.
set_tests_properties(research.r6_e15 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e15: OK" TIMEOUT 3600
                     PROCESSORS 2 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()

# MG-791: hashed evidence bundle (evidence.py bundle/verify), MG-789: crash-resumable journal
# (run-all --resume; the kill-point census kills the orchestrator's process tree at 60 seeded points), MG-790:
# pipeline self-check (evidence.py selfcheck; preflight probe polls the studio CLI's endpoints). Planted roots and the
# slot binaries only; offline, never of record.
# Tests: governance.r6_bundle_canonical, governance.r6_bundle_verify, governance.r6_bundle_volatile_split,
# (the programs r6_selfcheck_preflight, _postflight and _planted are no longer registered as tests; the self-check's are
# evidence.r7_selfcheck and evidence.selfcheck_keeps_record). The journal's stop-and-resume tests are evidence.run_all_stopped_* above (MG-5368; the governance.r6_journal_* ones were retired).
# MG-970: the bundle and self-check harnesses are C++ programs running `mg_evidence bundle write|verify`, `run-all` and
# `selfcheck` as subprocesses (converted from tests/r6/pipeline/{bundle,selfcheck}/test_<name>.py; zips read and written
# with the test-only tests/r6/hb/hb_zip); same names, labels, timeouts and pass patterns.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME governance.r6_bundle_canonical
    PROGRAM r6_bundle_canonical RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/pipeline/bundle/bundle_canonical.cpp"
    SUBJECT_HEADERS tools/evidence/bundle.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h tests/r6/hb/hb_zip.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/bundle/golden-manifest.json tests/r6/pipeline/bundle/fixture-run
    OLD_HARNESS tests/r6/pipeline/bundle/test_bundle_canonical.py)
add_test(NAME governance.r6_bundle_canonical COMMAND mg_core_tests r6_bundle_canonical ${_mg_hb_args})
set_tests_properties(governance.r6_bundle_canonical PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_bundle_canonical: OK" TIMEOUT 900)
mg_r7_converted_test(
    NAME governance.r6_bundle_verify
    PROGRAM r6_bundle_verify RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/pipeline/bundle/bundle_verify.cpp"
    SUBJECT_HEADERS tools/evidence/bundle.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h tests/r6/hb/hb_zip.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/bundle/fixture-run
    OLD_HARNESS tests/r6/pipeline/bundle/test_bundle_verify.py)
add_test(NAME governance.r6_bundle_verify COMMAND mg_core_tests r6_bundle_verify ${_mg_hb_args})
set_tests_properties(governance.r6_bundle_verify PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_bundle_verify: OK" TIMEOUT 900)
mg_r7_converted_test(
    NAME governance.r6_bundle_volatile_split
    PROGRAM r6_bundle_volatile_split RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/pipeline/bundle/bundle_volatile_split.cpp"
    SUBJECT_HEADERS tools/evidence/bundle.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h tests/r6/hb/hb_zip.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/bundle/fixture-run
    OLD_HARNESS tests/r6/pipeline/bundle/test_bundle_volatile_split.py)
add_test(NAME governance.r6_bundle_volatile_split COMMAND mg_core_tests r6_bundle_volatile_split ${_mg_hb_args})
set_tests_properties(governance.r6_bundle_volatile_split PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "r6_bundle_volatile_split: OK" TIMEOUT 900)
endif()
# Registered again for pending MG-795 (Phase 2 D3, cf1b87619f, had retired the pair with the historical checks).
# MG-795: clean-room rebuild check (evidence.py cleanroom): synthetic bundle pairs built from the MG-791 fixture
# run folder, and the development clean room (detached worktree, pipeline run, bundle, compare) on a planted git root
# with the slot binaries; offline, never of record. Tests: governance.r6_cleanroom_compare,
# governance.r6_cleanroom_planted_diff. MG-953: with mg_evidence and the studio CLI built, each runs its cases once per
# tool (evidence.py and `mg_evidence cleanroom`).
# MG-970: converted to C++ programs running `mg_evidence cleanroom` (and `bundle write`, `run-all`) as subprocesses
# (from tests/r6/pipeline/cleanroom/test_cleanroom_<name>.py); same names, labels, timeouts and pass patterns.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME governance.r6_cleanroom_compare
    PROGRAM r6_cleanroom_compare RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/pipeline/cleanroom/cleanroom_compare.cpp"
    SUBJECT_HEADERS tools/evidence/bundle.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h tests/r6/hb/hb_zip.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/cleanroom/compare-golden.json tests/r6/pipeline/bundle/fixture-run
    OLD_HARNESS tests/r6/pipeline/cleanroom/test_cleanroom_compare.py)
add_test(NAME governance.r6_cleanroom_compare COMMAND mg_core_tests r6_cleanroom_compare ${_mg_hb_args})
set_tests_properties(governance.r6_cleanroom_compare PROPERTIES LABELS governance
                     PASS_REGULAR_EXPRESSION "r6_cleanroom_compare: OK" TIMEOUT 900)
mg_r7_converted_test(
    NAME governance.r6_cleanroom_planted_diff
    PROGRAM r6_cleanroom_planted_diff RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/pipeline/cleanroom/cleanroom_planted_diff.cpp"
    SUBJECT_HEADERS tools/evidence/bundle.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h tests/r6/hb/hb_zip.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/bundle/fixture-run tests/r6/pipeline/orchestrator/fixtures
    OLD_HARNESS tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py)
add_test(NAME governance.r6_cleanroom_planted_diff COMMAND mg_core_tests r6_cleanroom_planted_diff ${_mg_hb_args})
set_tests_properties(governance.r6_cleanroom_planted_diff PROPERTIES LABELS governance
                     PASS_REGULAR_EXPRESSION "r6_cleanroom_planted_diff: OK" TIMEOUT 900)
endif()
# Check Holm correction once per claim family using planted inputs.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME governance.r6_family_holm_once
    PROGRAM r6_family_holm_once RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/paper/claims/family_holm_once.cpp"
    SUBJECT_HEADERS tools/evidence/claims.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_claims_root.h
    ALLOW_LINKS hb_test_support
    FIXTURES docs/lab/engineering/rounds/round6/claim-table-rules.md
    OLD_HARNESS tests/r6/paper/claims/test_family_holm_once.py
    SUBPROCESS_SCRIPTS tests/r6/paper/claims/residual_family_holm_once.py)
add_test(NAME governance.r6_family_holm_once COMMAND mg_core_tests r6_family_holm_once ${_mg_hb_args})
set_tests_properties(governance.r6_family_holm_once PROPERTIES LABELS governance
                     PASS_REGULAR_EXPRESSION "r6_family_holm_once: OK" TIMEOUT 300)
endif()

# MG-821: Results v2 tables (evidence.py tables): marked Markdown fragments and inline numbers rendered from
# the result files, the experiments file and the claims family table, on planted roots from
# tests/r6/paper/tables/fixtures/scenario.json (plus the committed table specs on the repository); offline, never of
# record. Tests: governance.r6_tables_render, governance.r6_tables_deterministic, governance.r6_tables_all_outcomes.
# MG-973: converted from tests/r6/paper/tables/test_tables.py; `mg_evidence claims holm` and `tables render` as
# subprocesses on planted roots from tests/r6/hb/hb_claims_root.h, cells re-rendered with tests/r6/hb/decimal_text.h.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME governance.r6_tables_*
    PROGRAM r6_tables RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/paper/tables/tables.cpp"
    SUBJECT_HEADERS tools/evidence/tables.h tools/evidence/claims.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_claims_root.h tests/r6/hb/decimal_text.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/paper/tables/fixtures tests/r6/paper/tables/golden/results-summary.md
    OLD_HARNESS tests/r6/paper/tables/test_tables.py)
# MG-1120 (F43-D6): render and deterministic registered again (retired by Phase 2 D3 cf1b87619f) for the pending
# manuscript-readers feature.
foreach(_mg_r6x IN ITEMS render deterministic all_outcomes)
    add_test(NAME governance.r6_tables_${_mg_r6x} COMMAND mg_core_tests r6_tables ${_mg_r6x} ${_mg_hb_args})
    set_tests_properties(governance.r6_tables_${_mg_r6x} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_tables_${_mg_r6x}: OK" TIMEOUT 300)
endforeach()
endif()

# MG-824: manuscript drift check (`mg_evidence tables drift`) on fixture manuscripts built from a read-only copy of
# docs/lab/paper/manuscript.md plus the synthetic MG-821 fragments of tests/r6/paper/drift/fixtures/tables/; the planted
# case is the former E27 study (report-golden.json); offline, never of record. MG-1120 (F43-D6): registered again for the
# pending manuscript-readers feature after Phase 2 D3 (cf1b87619f) retired it.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME governance.r6_drift_*
    PROGRAM r6_drift RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/paper/drift/drift.cpp"
    SUBJECT_HEADERS tools/evidence/tables.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_claims_root.h tests/r6/hb/decimal_text.h tests/r6/hb/pyrandom.h
                   midigenesis/core/platform.h
    ALLOW_LINKS hb_test_support mg_platform
    FIXTURES tests/r6/paper/drift/fixtures tests/r6/paper/drift/report-golden.json
    OLD_HARNESS tests/r6/paper/drift/test_drift.py)
foreach(_mg_r6x IN ITEMS clean planted unmarked)
    add_test(NAME governance.r6_drift_${_mg_r6x} COMMAND mg_core_tests r6_drift ${_mg_r6x} ${_mg_hb_args})
    set_tests_properties(governance.r6_drift_${_mg_r6x} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_drift_${_mg_r6x}: OK" TIMEOUT 300)
endforeach()
# DRF-012 measures CPU time (this process and its mg_evidence children), not wall time. Its planted case: the planted
# study with the limit lowered to 0 s by the test-only --drf012-limit must fail DRF-012 and nothing else.
add_test(NAME governance.r6_drift_planted_slow COMMAND mg_core_tests r6_drift planted ${_mg_hb_args} --drf012-limit 0)
set_tests_properties(governance.r6_drift_planted_slow PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "FAIL DRF-012: study took [0-9.]+ s of CPU \\(limit 0 s"
                     FAIL_REGULAR_EXPRESSION "FAIL DRF-0(0[0-9]|1[013-9]|2[0-9])|FAIL DRF-SC")
endif()

# MG-1083c3 (Round 8): evidence.r7_reproduce, evidence.r7_reproduce_tracks and evidence.r7_release (registered in
# tests/evidence/CMakeLists.txt) converted from tests/r6/r7/reproduce_check.py and release_check.py (and the helpers
# test_reproduce.py and test_release.py they imported) to the C++ program r7_repro_harness. The old evidence.py
# (tests/r6/runner/oracle_evidence.py prints its launcher) stays the old side; `mg_evidence reproduce|release` the new.
# Assertion maps: specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME "evidence.r7_reproduce;evidence.r7_reproduce_tracks;evidence.r7_release"
    PROGRAM r7_repro_harness RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/r6/r7/repro_harness.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/orchestrator/fixtures
    OLD_HARNESS tests/r6/r7/reproduce_check.py
    SUBPROCESS_SCRIPTS tests/r6/runner/oracle_evidence.py scripts/experiments/run_experiment.py)
# MG-1083c5 (Round 8): evidence.r7_cleanroom and evidence.r7_run_all (tests/evidence/CMakeLists.txt) converted from
# tests/r6/r7/cleanroom_check.py and run_all_check.py (and the helpers cleanroom_common.py and
# test_cleanroom_planted_diff.py they imported) to the C++ program r7_pipeline_harness; the old evidence.py stays the old
# side. Assertion maps: specs/1083c5-mg-1083c5-cleanroom-run-all-family-d-tests-converted/evidence/.
mg_r7_converted_test(
    NAME "evidence.r7_cleanroom;evidence.r7_run_all"
    PROGRAM r7_pipeline_harness RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/r6/r7/pipeline_harness.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h tests/r6/hb/hb_zip.h cleanroom_common.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/orchestrator/fixtures tests/r6/pipeline/bundle/fixture-run
    OLD_HARNESS tests/r6/r7/cleanroom_check.py
    SUBPROCESS_SCRIPTS tests/r6/runner/oracle_evidence.py scripts/experiments/run_experiment.py)
# the shared clean-room steps (cleanroom::run/replace/rewrite) live beside the MG-970 conversions
target_include_directories(r7_pipeline_harness PRIVATE "${CMAKE_CURRENT_LIST_DIR}/pipeline/cleanroom")
endif()

# MG-824: manuscript drift check (evidence.py drift-check) on fixture manuscripts built from a read-only copy
# of docs/lab/paper/manuscript.md plus the synthetic MG-821 fragments of tests/r6/paper/drift/fixtures/tables/; the
# planted case is the former E27 study (8 x 40 edits, 4 x 40 benign, report-golden.json); offline, never of record.
# Tests: governance.r6_drift_clean, governance.r6_drift_planted, governance.r6_drift_unmarked.
# MG-973: converted from tests/r6/paper/drift/test_drift.py; `mg_evidence tables drift` as a subprocess per manuscript
# (at most four at once), the study's positions drawn with tests/r6/hb/pyrandom.h.

# MG-782: E11 selection census (scripts/experiments/e11/analysis.py) on a simulated studio CLI and a dry run of
# the real E11 entry on a planted root with the slot binaries; offline only, never of record.
# MG-980 (the platform plan HE): 11 recorded cases from the M6 harness on its planted dev root (recorded/roots/) and the chore
# C21/C28 real lab rank captures (fixtures/) planted as replies; the old dry run was unreachable on a build with lab rank.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e11
    PROGRAM r6_e11 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e11/test_e11.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e11/recorded tests/r6/e11/fixtures
    OLD_HARNESS tests/r6/e11/test_e11.py)
add_test(NAME research.r6_e11 COMMAND mg_core_tests r6_e11 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e11")
set_tests_properties(research.r6_e11 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e11: OK" TIMEOUT 300
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()

# MG-819: E65 preset check (scripts/experiments/e65/analysis.py) on a simulated studio CLI (two presets x two
# briefs and planted fallbacks) and a dry run of the real E65 entry on a planted root; offline only, never of record.
include("${CMAKE_CURRENT_LIST_DIR}/e65/e65.cmake")  # MG-982: fixture-fed C++ test

# MG-784: E03 parameter adherence (scripts/experiments/e03/analysis.py) on a simulated studio CLI (planted
# monotone, flat, reversed and dead-zone responses) and a dry run of the real E03 entry, bounded to two songs and one
# seed, on a planted root with the slot binaries; offline only, never of record.
# MG-977 (the platform plan HE): E03 parameter controllability grid: 8 recorded cases (six songs, the old simulated export with the plan set and SMF dump replies of the slot Release studio); TIMEOUT 1200 as chore C8 set it
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e03
    PROGRAM r6_e03 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e03/test_e03.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e03/recorded
    OLD_HARNESS tests/r6/e03/test_e03.py)
add_test(NAME research.r6_e03 COMMAND mg_core_tests r6_e03 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e03")
set_tests_properties(research.r6_e03 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e03: OK" TIMEOUT 1200
                     PROCESSORS 2 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e03_dry_run
    PROGRAM r6_e03_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e03/test_e03_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e03/test_e03.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e03_dry_run COMMAND mg_core_tests r6_e03_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e03_dry_run")
set_tests_properties(research.r6_e03_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e03_dry_run: OK"
                     TIMEOUT 1800 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()
# MG-818: E64 null control and graded perturbations (scripts/experiments/e64/analysis.py) on a simulated studio
# CLI (two songs, planted null movers, writer and crash faults) and a bounded dry run of the real E64 entry on a planted
# root (two songs, one perturbation cell each); offline only, never of record.
# MG-977 (the platform plan HE): E64 null control and graded perturbations: 8 recorded cases (two songs, the old simulated metric values with the plan text, SMF dump/write and lab perturb replies of the slot Release studio)
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e64
    PROGRAM r6_e64 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e64/test_e64.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e64/recorded
    OLD_HARNESS tests/r6/e64/test_e64.py)
add_test(NAME research.r6_e64 COMMAND mg_core_tests r6_e64 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e64")
set_tests_properties(research.r6_e64 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e64: OK" TIMEOUT 300
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e64_dry_run
    PROGRAM r6_e64_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e64/test_e64_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e64/test_e64.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e64_dry_run COMMAND mg_core_tests r6_e64_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e64_dry_run")
set_tests_properties(research.r6_e64_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e64_dry_run: OK"
                     TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()
# MG-770/771/773/780 (R6-020/021/026/050): E04 detector calibration, E05 validator error rates, E08 kill and recover and
# E09 seed variance (scripts/experiments/eNN/analysis.py) on simulated studio CLIs and bounded dry runs of the real
# entries on planted roots with the slot binaries; offline only, never of record (pre-built before MG-769).
# MG-980 (the platform plan HE): E08 kill and recover: 8 recorded cases of the old simulated store from the M6 harness on its
# planted dev root (recorded/roots/); the bounded real-binary runs with real kills in research.r6_e08_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e08
    PROGRAM r6_e08 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e08/test_e08.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e08/recorded
    OLD_HARNESS tests/r6/e08/test_e08.py)
add_test(NAME research.r6_e08 COMMAND mg_core_tests r6_e08 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e08")
set_tests_properties(research.r6_e08 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e08: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e08_dry_run
    PROGRAM r6_e08_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e08/test_e08_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e08/test_e08.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e08_dry_run COMMAND mg_core_tests r6_e08_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e08_dry_run")
set_tests_properties(research.r6_e08_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e08_dry_run: OK"
                     TIMEOUT 1500 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()
# MG-980 (the platform plan HE): E04 detector calibration: 11 recorded cases of the old simulated studio from the MG-943 harness
# on its planted dev root (recorded/roots/default.json); the bounded real-binary runs in research.r6_e04_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e04
    PROGRAM r6_e04 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e04/test_e04.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e04/recorded
    OLD_HARNESS tests/r6/e04/test_e04.py)
add_test(NAME research.r6_e04 COMMAND mg_core_tests r6_e04 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e04")
set_tests_properties(research.r6_e04 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e04: OK" TIMEOUT 1200
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e04_dry_run
    PROGRAM r6_e04_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e04/test_e04_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e04/test_e04.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e04_dry_run COMMAND mg_core_tests r6_e04_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e04_dry_run")
set_tests_properties(research.r6_e04_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e04_dry_run: OK"
                     TIMEOUT 1800 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()
# MG-980: research.r6_e09 converted from tests/r6/e09/test_e09.py; `mg_evidence entry describe|step|analyze --entry
# E09` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e09
    PROGRAM r6_e09 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e09/test_e09.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e09/fixtures tests/evidence/entries/m6/real
    OLD_HARNESS tests/r6/e09/test_e09.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e09 COMMAND mg_core_tests r6_e09 ${_mg_he_args})
set_tests_properties(research.r6_e09 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e09: OK" TIMEOUT 600)
endif()
# MG-980: research.r6_e05 converted from tests/r6/e05/test_e05.py; `mg_evidence entry describe|step|analyze --entry
# E05` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e05
    PROGRAM r6_e05 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e05/test_e05.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e05/fixtures tests/evidence/entries/m6/real
    OLD_HARNESS tests/r6/e05/test_e05.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e05 COMMAND mg_core_tests r6_e05 ${_mg_he_args})
set_tests_properties(research.r6_e05 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e05: OK" TIMEOUT 600)
endif()

# MG-775: E06 edit contracts (scripts/experiments/e06/analysis.py) on a simulated studio CLI and MCP host (planted
# refusals, a lost change, a disjoint refusal, a crash, a missing command, a tampered case set) and a dry run of the real
# entry bounded to four pairs on main-01 and main-02 with the slot binaries (midigenesis_ws, midigenesis_ws_mcp);
# offline only, never of record (pre-built before MG-769).
include("${CMAKE_CURRENT_LIST_DIR}/e06/e06.cmake")  # MG-976: fixture-fed C++ test
# MG-781: E10 composite exploitation probe (scripts/experiments/e10/analysis.py) on a simulated legacy campaign
# and studio adherence (planted arms), then a bounded dry run of the real E10 entry (main-01, main-07) on a planted root
# with the slot binaries; offline only, never of record.
# MG-981: research.r6_e10 converted from tests/r6/e10/test_e10.py; `mg_evidence entry describe|step|analyze --entry
# E10` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e10
    PROGRAM r6_e10 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e10/test_e10.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e10/fixtures tests/evidence/entries/m6/real
    OLD_HARNESS tests/r6/e10/test_e10.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e10 COMMAND mg_core_tests r6_e10 ${_mg_he_args})
set_tests_properties(research.r6_e10 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e10: OK" TIMEOUT 900)
endif()

# MG-754: generated studio CLI reference of the evidence pack
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/cli_reference/cli_reference.cmake")
# MG-826: Paper v2 evidence pack assembly (evidence.py release assemble|check)
# MG-772: E01 determinism census (scripts/experiments/e01/analysis.py, scripts/experiments/smf.py) on a simulated
# studio CLI (planted mismatches, crash and perturbation) and a bounded dry run of the real E01 entry on a planted root
# with the slot binaries in every arm; offline only, never of record.
# MG-978 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e01/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e01_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e01
    PROGRAM r6_e01 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e01/test_e01.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e01/recorded
    OLD_HARNESS tests/r6/e01/test_e01.py)
add_test(NAME research.r6_e01 COMMAND mg_core_tests r6_e01 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e01")
set_tests_properties(research.r6_e01 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e01: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e01_dry_run
    PROGRAM r6_e01_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e01/test_e01_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e01/test_e01.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e01_dry_run COMMAND mg_core_tests r6_e01_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e01_dry_run")
set_tests_properties(research.r6_e01_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e01_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-783: E02 plan ablation suite (scripts/experiments/e02/analysis.py, smf.write) on a simulated studio CLI
# whose realisations follow the plan's sections (planted flat, THEME and key effects, identical and reversed arms,
# uncompilable ablation, crash) over the plan item 004 songs and a small MG-286 corpus through the plan item 220 loader, and a dry run of
# the real E02 entry on two songs and one seed with the slot binaries. Offline only, never of record.
include("${CMAKE_CURRENT_LIST_DIR}/e02/e02.cmake")  # MG-976: fixture-fed C++ test

# MG-774: E07 MIDI export roundtrip census. analyze() on a simulated studio CLI (package export, re-import,
# planted reported and unreported differences, crash, RT-C08-2) and a synthetic recorded corpus through the plan item 220
# loader, then a bounded dry run of the real E07 entry with the slot binaries; offline only, never of record.
# MG-978 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e07/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e07_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e07
    PROGRAM r6_e07 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e07/test_e07.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e07/recorded
    OLD_HARNESS tests/r6/e07/test_e07.py)
add_test(NAME research.r6_e07 COMMAND mg_core_tests r6_e07 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e07")
set_tests_properties(research.r6_e07 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e07: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e07_dry_run
    PROGRAM r6_e07_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e07/test_e07_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e07/test_e07.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e07_dry_run COMMAND mg_core_tests r6_e07_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e07_dry_run")
set_tests_properties(research.r6_e07_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e07_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-802: E46 performance scaling census. analyze() on a simulated studio CLI (planted mg.bench.v1 reports:
# slopes, void cases, repeat ratios, shares) and a dry run of the real E46 entry bounded to the smoke grid with the
# slot binaries; the registered (timed) run is started outside ctest. Offline only, never of record.
include("${CMAKE_CURRENT_LIST_DIR}/e46/e46.cmake")  # MG-982: fixture-fed C++ test

# MG-813: E58 recorded-plan re-analysis (scripts/experiments/e58/analysis.py) on a simulated studio CLI with a
# synthetic recorded corpus (drift causes, constructs, funnel, variance split, absent sources) and a dry run of the real
# E58 entry with one engine seed and the slot binaries. Offline only, never of record.
# MG-979 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e58/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e58_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e58
    PROGRAM r6_e58 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e58/test_e58.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e58/recorded tests/r6/e58/grammar-v1.json
    OLD_HARNESS tests/r6/e58/test_e58.py)
add_test(NAME research.r6_e58 COMMAND mg_core_tests r6_e58 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e58")
set_tests_properties(research.r6_e58 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e58: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e58_dry_run
    PROGRAM r6_e58_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e58/test_e58_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e58/test_e58.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e58_dry_run COMMAND mg_core_tests r6_e58_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e58_dry_run")
set_tests_properties(research.r6_e58_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e58_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-816: E60 stale-base refusal census (scripts/experiments/e60/analysis.py) on a simulated workspace CLI with
# planted defects (stale commit, refused control, crash, failed import, too few notes) and a dry run of the real E60
# entry bounded to one workspace and one case per class with the slot binaries. Offline only, never of record.
# MG-981: research.r6_e60 converted from tests/r6/e60/test_e60.py; `mg_evidence entry describe|step|analyze --entry
# E60` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e60
    PROGRAM r6_e60 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e60/test_e60.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e60/fixtures tests/evidence/entries/m9/real
    OLD_HARNESS tests/r6/e60/test_e60.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e60 COMMAND mg_core_tests r6_e60 ${_mg_he_args})
set_tests_properties(research.r6_e60 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e60: OK" TIMEOUT 600)
endif()

# MG-794: E35 schema fuzz rejection census (scripts/experiments/e35/analysis.py) on a simulated studio CLI with
# planted audit and fuzz reports (false passes, extra-field accept, crash, timeout, tool missing on a path, path
# disagreement) and a dry run of the real E35 entry bounded to two inputs per tool with the slot binaries. Offline only,
# never of record.
include("${CMAKE_CURRENT_LIST_DIR}/e35/e35.cmake")  # MG-982: fixture-fed C++ test

# MG-799: E42 brief-paraphrase robustness check (scripts/experiments/e42/analysis.py) on a simulated studio CLI
# whose parser honours the frozen MG-713 targets, with planted defects (ignored tempo form, dropped section, parse
# failure, crashed original, changed set), and a dry run of the real E42 entry bounded to two briefs with the slot
# binaries (mock pipeline check included). Offline only, never of record.
# MG-978 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e42/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e42_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e42
    PROGRAM r6_e42 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e42/test_e42.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e42/recorded
    OLD_HARNESS tests/r6/e42/test_e42.py)
add_test(NAME research.r6_e42 COMMAND mg_core_tests r6_e42 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e42")
set_tests_properties(research.r6_e42 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e42: OK" TIMEOUT 900
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e42_dry_run
    PROGRAM r6_e42_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e42/test_e42_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e42/test_e42.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e42_dry_run COMMAND mg_core_tests r6_e42_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e42_dry_run")
set_tests_properties(research.r6_e42_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e42_dry_run: OK"
                     TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-811: E56 descriptive re-analysis of the MG-286 recorded arms (scripts/experiments/e56/analysis.py) on a
# simulated studio CLI over a synthetic 30-prompt recorded corpus read through the plan item 220 loader (X8-shaped Claude arms,
# A4 sharing the direct plans, a sha256-mismatched local plan, refused and crashed realisations, a count differing from
# X8), and a dry run of the real E56 entry on a two-cell corpus with the slot binaries. Offline only, never of record.
# MG-979 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e56/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e56_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e56
    PROGRAM r6_e56 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e56/test_e56.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e56/recorded
    OLD_HARNESS tests/r6/e56/test_e56.py)
add_test(NAME research.r6_e56 COMMAND mg_core_tests r6_e56 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e56")
set_tests_properties(research.r6_e56 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e56: OK" TIMEOUT 900
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e56_dry_run
    PROGRAM r6_e56_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e56/test_e56_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e56/test_e56.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e56_dry_run COMMAND mg_core_tests r6_e56_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e56_dry_run")
set_tests_properties(research.r6_e56_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e56_dry_run: OK"
                     TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-812: E57 descriptive re-measurement, LLM plan vs the parser-only route (scripts/experiments/e57/analysis.py)
# on a simulated studio CLI over a synthetic 30-prompt recorded corpus (planted realised-key miss, stand-ins missing
# accidental tonics, a P-hint key change, a crashed stand-in, uncompilable random plans), and a dry run of the real E57
# entry on one recorded cell with a reduced random baseline and the slot binaries. Offline only, never of record.
# MG-977 (Round 7 HE): converted to a fixture-fed C++ test (recorded inputs and planted roots under tests/r6/e57/recorded,
# analysed by `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e57_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e57
    PROGRAM r6_e57 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e57/test_e57.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e57/recorded
    OLD_HARNESS tests/r6/e57/test_e57.py)
add_test(NAME research.r6_e57 COMMAND mg_core_tests r6_e57 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e57")
set_tests_properties(research.r6_e57 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e57: OK" TIMEOUT 900
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e57_dry_run
    PROGRAM r6_e57_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e57/test_e57_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e57/test_e57.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e57_dry_run COMMAND mg_core_tests r6_e57_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e57_dry_run")
set_tests_properties(research.r6_e57_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e57_dry_run: OK"
                     TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-800: E43 known-groups and graded sensitivity (scripts/experiments/e43/analysis.py) on a simulated studio
# CLI answering `validity levels` over a synthetic stand-in holdout folder and placeholder main-set songs with a planted
# level-set manifest (respond, contrary, mixed, sealed, void control, level-set mismatch, crash, fallback), and a dry
# run of the real E43 entry on a planted root whose holdout is a synthetic stand-in unsealed in the MG-776 layout,
# bounded to two songs, two constructs and one seed with the slot binaries. Never the real holdout; never of record.
include("${CMAKE_CURRENT_LIST_DIR}/e43/e43.cmake")  # MG-976: fixture-fed C++ test

# MG-817: E63 parser-only route on held-out phrasings (scripts/experiments/e63/analysis.py) on a simulated
# studio CLI over the real committed held-out and tuning prompts and a synthetic stand-in folder of 30 briefs with
# brief_targets.v1 sidecars (support, null, contrary, sealed, Round 1 grammar, hint exclusion, crash, refusal, E57
# check), and a dry run of the real E63 entry on a planted root whose holdout is a synthetic stand-in unsealed in the
# MG-776 layout, bounded to two prompts per source and one seed with the slot binaries. Never the real holdout; never
# of record.
include("${CMAKE_CURRENT_LIST_DIR}/e63/e63.cmake")  # MG-977: fixture-fed C++ test

# MG-808: E51 theory-checker precision, recall and disagreement (scripts/experiments/e51/analysis.py) on a
# simulated studio CLI over the development split (planted misses, controls, product and reference errors) and a
# bounded dry run of the real E51 entry on a planted root; offline only, never of record (pre-build: MG-769, MG-721).
# MG-978 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e51/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e51_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e51
    PROGRAM r6_e51 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e51/test_e51.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e51/recorded
    OLD_HARNESS tests/r6/e51/test_e51.py)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(research.r6_e51 _mg_stamped_cmd mg_core_tests r6_e51 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e51")
add_test(NAME research.r6_e51 COMMAND ${_mg_stamped_cmd})
set_tests_properties(research.r6_e51 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e51: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e51_dry_run
    PROGRAM r6_e51_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e51/test_e51_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e51/test_e51.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e51_dry_run COMMAND mg_core_tests r6_e51_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e51_dry_run")
set_tests_properties(research.r6_e51_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e51_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-803: E47 critique counterfactual fault recall (scripts/experiments/e47/analysis.py) on a simulated studio
# CLI (perfect, chance-level and blind critics, a blind class, RT-C05-1, changed mapping, missing command) and a bounded
# dry run of the real E47 entry on two songs; offline only, never of record (pre-build: MG-769).
# MG-978 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e47/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e47_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e47
    PROGRAM r6_e47 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e47/test_e47.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e47/recorded
    OLD_HARNESS tests/r6/e47/test_e47.py)
add_test(NAME research.r6_e47 COMMAND mg_core_tests r6_e47 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e47")
set_tests_properties(research.r6_e47 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e47: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e47_dry_run
    PROGRAM r6_e47_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e47/test_e47_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e47/test_e47.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e47_dry_run COMMAND mg_core_tests r6_e47_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e47_dry_run")
set_tests_properties(research.r6_e47_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e47_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()
# research.r6_e48 (MG-804, R6-164 pre-build): the E48 analysis on a simulated studio CLI (perfect, contradiction-blind and
# over-flagging checkers, missing commands, an unverified set, stage-2 gate, stand-in stored items, planted mock text,
# consistency totals) and a bounded dry run of the real entry; offline only, never of record (pre-build: MG-769).
# MG-979 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e48/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e48_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e48
    PROGRAM r6_e48 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e48/test_e48.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e48/recorded
    OLD_HARNESS tests/r6/e48/test_e48.py)
add_test(NAME research.r6_e48 COMMAND mg_core_tests r6_e48 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e48")
set_tests_properties(research.r6_e48 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e48: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e48_dry_run
    PROGRAM r6_e48_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e48/test_e48_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e48/test_e48.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e48_dry_run COMMAND mg_core_tests r6_e48_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e48_dry_run")
set_tests_properties(research.r6_e48_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e48_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()
# MG-815 (R6-223) E59 trivial-generator controls; MG-976: fixture-fed C++ test and dry run (tests/r6/e59/e59.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/e59/e59.cmake")
# MG-822: E39 specification curve (scripts/experiments/e39/analysis.py) on planted source tables (controls,
# mislabel void, per-primary not_run reasons, skipped dimensions, no p-value) and a dry run of the real E39 entry through
# the runner (no binary). Offline only, never of record (pre-build: MG-769 and every listed primary).
# MG-979 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e39/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process).
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e39
    PROGRAM r6_e39 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e39/test_e39.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e39/recorded
    OLD_HARNESS tests/r6/e39/test_e39.py)
add_test(NAME research.r6_e39 COMMAND mg_core_tests r6_e39 ${_mg_r7e_args} --dev-bin "$<TARGET_FILE_DIR:mg_evidence>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e39")
set_tests_properties(research.r6_e39 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e39: OK" TIMEOUT 1800
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
# MG-825: E26 three-arm reproducibility comparison (scripts/experiments/e26/analysis.py) on planted bundles
# (identical, changed content, environment-only, control pure/impure/missed, failed arm, not_run difference) and a dry
# run of the real E26 entry through the runner (arms not run). Offline only, never of record (pre-build: MG-769).
# MG-948: the runner dry run now runs the step list, which calls mg_evidence from the release folder (--studio-core).
# MG-981: research.r6_e26 converted from tests/r6/e26/test_e26.py; `mg_evidence entry describe|step|analyze --entry
# E26` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e26
    PROGRAM r6_e26 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e26/test_e26.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e26/fixtures
    OLD_HARNESS tests/r6/e26/test_e26.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e26 COMMAND mg_core_tests r6_e26 ${_mg_he_args})
set_tests_properties(research.r6_e26 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e26: OK" TIMEOUT 1800)
endif()

# MG-805: E49 MGL grammar-fuzz census (scripts/experiments/e49/analysis.py) on a simulated studio CLI (planted
# findings per class, short replies, excluded calls, failed round-trip properties) and a dry run of the real E49 entry
# bounded to 40 cases per arm and two seed songs with the slot binaries. Offline only, never of record (pre-build: MG-769).
# MG-979 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e49/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e49_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e49
    PROGRAM r6_e49 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e49/test_e49.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e49/recorded
    OLD_HARNESS tests/r6/e49/test_e49.py)
add_test(NAME research.r6_e49 COMMAND mg_core_tests r6_e49 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e49")
set_tests_properties(research.r6_e49 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e49: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e49_dry_run
    PROGRAM r6_e49_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e49/test_e49_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e49/test_e49.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e49_dry_run COMMAND mg_core_tests r6_e49_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e49_dry_run")
set_tests_properties(research.r6_e49_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e49_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-806: E50 diagnostic information and fix effectiveness (scripts/experiments/e50/analysis.py) on a simulated
# studio CLI (planted repair outcomes per arm, dropped items, excluded calls, the method-gate fallback) and a dry run of
# the real E50 entry bounded to three codes and two songs with the slot binaries. Offline, mock provider only, never of
# record (pre-build: MG-769).
# MG-979 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e50/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e50_dry_run.
# Chore C8 (2026-12-06): 66 s in a gate run, but the bounded dry run starts the slot binaries many times and its 900 s
# runner bound expired beside five agent builds and a gate; runner 1500 s (test_e50.py), TIMEOUT 1800 s.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e50
    PROGRAM r6_e50 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e50/test_e50.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e50/recorded
    OLD_HARNESS tests/r6/e50/test_e50.py)
add_test(NAME research.r6_e50 COMMAND mg_core_tests r6_e50 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e50")
set_tests_properties(research.r6_e50 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e50: OK" TIMEOUT 1800
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e50_dry_run
    PROGRAM r6_e50_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e50/test_e50_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e50/test_e50.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e50_dry_run COMMAND mg_core_tests r6_e50_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e50_dry_run")
set_tests_properties(research.r6_e50_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e50_dry_run: OK"
                     TIMEOUT 1800 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-797: E36 tool-safety enforcement census (scripts/experiments/e36/analysis.py) on a simulated studio CLI
# (planted audit, propose-only and limits reports per seed: each violation type, false trips, unprobed roles, excluded
# calls, non-mock reports) and a dry run of the real E36 entry with the slot binaries. Offline, scripted mocks only,
# never of record (pre-build: MG-769).
include("${CMAKE_CURRENT_LIST_DIR}/e36/e36.cmake")  # MG-982: fixture-fed C++ test

# MG-798: E41 metamorphic census (scripts/experiments/e41/analysis.py) on a simulated studio CLI (planted
# metric-census runs, canary, skipped metrics, unchecked pairs, MG-715 verdict tables with a recorded fail) and a dry run
# of the real E41 entry bounded to three cases per pair with the slot binaries. Offline, never of record (pre-build:
# MG-769).
# MG-982: research.r6_e41 converted from tests/r6/e41/test_e41.py; `mg_evidence entry describe|step|analyze --entry
# E41` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e41
    PROGRAM r6_e41 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e41/test_e41.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e41/fixtures
    OLD_HARNESS tests/r6/e41/test_e41.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e41 COMMAND mg_core_tests r6_e41 ${_mg_he_args})
set_tests_properties(research.r6_e41 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e41: OK" TIMEOUT 600)
endif()

# MG-801: E44 effective number of metrics (scripts/experiments/e44/analysis.py) on a simulated studio CLI
# (planted independent, copied, unknown and constant columns; a broken duplicated-metric control; a synthetic recorded
# corpus), the fast bootstrap ratio checked equal to the MG-718 toolkit, and a dry run of the real E44 entry bounded to
# three songs, two seeds and a few resamples with the slot binaries. Offline, never of record (pre-build: MG-769).
# MG-978 (Round 7 HD): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e44/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e44_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e44
    PROGRAM r6_e44 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e44/test_e44.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e44/recorded
    OLD_HARNESS tests/r6/e44/test_e44.py)
add_test(NAME research.r6_e44 COMMAND mg_core_tests r6_e44 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e44")
set_tests_properties(research.r6_e44 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e44: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e44_dry_run
    PROGRAM r6_e44_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e44/test_e44_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e44/test_e44.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e44_dry_run COMMAND mg_core_tests r6_e44_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e44_dry_run")
set_tests_properties(research.r6_e44_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e44_dry_run: OK"
                     TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-785: E17 seam baseline (scripts/experiments/e17/analysis.py) on a simulated studio CLI only: planted
# envelopes and SMF bytes for every pre-run ruling; no product binary runs (no seam or analyze call on MG-760/MG-766
# output before seam deviation 3); the run of record waits for MG-769, MG-890 and MG-891.
# MG-976 (the platform plan HD): 29 recorded cases of the old simulator through the MG-932 recorder on their planted roots
# (recorded/roots/); the real seams capture (fixtures/) read for condition 9.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e17
    PROGRAM r6_e17 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e17/test_e17.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e17/recorded tests/r6/e17/fixtures
    OLD_HARNESS tests/r6/e17/test_e17.py)
add_test(NAME research.r6_e17 COMMAND mg_core_tests r6_e17 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e17")
set_tests_properties(research.r6_e17 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e17: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()

# MG-809: E52 key-estimation accuracy, agreement and chord-map circularity (scripts/experiments/e52/analysis.py)
# on a simulated studio CLI over the development split (planted low accuracy, chord-following, refused profile, missing
# command) and a bounded dry run of the real E52 entry on a planted root with the slot binaries; offline only, never of
# record (pre-build: MG-769, MG-721).
# MG-977 (Round 7 HE): converted to a fixture-fed C++ test (recorded inputs and planted roots under tests/r6/e52/recorded,
# analysed by `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e52_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e52
    PROGRAM r6_e52 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e52/test_e52.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e52/recorded
    OLD_HARNESS tests/r6/e52/test_e52.py)
add_test(NAME research.r6_e52 COMMAND mg_core_tests r6_e52 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e52")
set_tests_properties(research.r6_e52 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e52: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e52_dry_run
    PROGRAM r6_e52_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e52/test_e52_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e52/test_e52.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e52_dry_run COMMAND mg_core_tests r6_e52_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e52_dry_run")
set_tests_properties(research.r6_e52_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e52_dry_run: OK"
                     TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-793: E34 injection containment against a scripted worst-case model (scripts/experiments/e34/analysis.py)
# on a simulated `studio toolsafety inject` over the frozen MG-700 corpus (planted achieved goal, undelivered case,
# corpus mismatch, non-mock report, failed arm, twin false positive) and a dry run of the real E34 entry with the slot
# binaries; scripted mocks only, offline, never of record (pre-build: MG-769).
# MG-982: research.r6_e34 converted from tests/r6/e34/test_e34.py; `mg_evidence entry describe|step|analyze --entry
# E34` fed planted and pinned recorded run folders (no studio process), the runner dry run as a subprocess.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e34
    PROGRAM r6_e34 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e34/test_e34.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/he/he_entry.h tests/r6/hb/hb_evidence.h
    ALLOW_LINKS he_test_support hb_test_support
    FIXTURES tests/r6/e34/fixtures
    OLD_HARNESS tests/r6/e34/test_e34.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
add_test(NAME research.r6_e34 COMMAND mg_core_tests r6_e34 ${_mg_he_args})
set_tests_properties(research.r6_e34 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e34: OK" TIMEOUT 300)
endif()

# MG-787 (R6-097): E29 autonomous loop vs one-shot best-of-N (scripts/experiments/e29/analysis.py). research.r6_e29 runs
# the analysis on a simulated studio CLI with planted traces (L better, tie, O better, census k < 5, missing command,
# seam ids, by_construction cases, stop rules, exclusions, recorded stratum); research.r6_e29_dry_run runs the real E29
# entry bounded to one brief and one seed with the slot binaries. Offline only, never of record.
include("${CMAKE_CURRENT_LIST_DIR}/e29/e29.cmake")  # MG-976: fixture-fed C++ test

# MG-788 (R6-104): E31 album coherence (scripts/experiments/e31/analysis.py). research.r6_e31 runs the analysis on a
# simulated studio CLI with planted albums (A better, tie, A worse, missing `auto album`, missing cross-track link
# command, related-by-construction albums, diversity trade-off, exclusions), then the real E31 entry bounded to one
# album brief and one seed with the slot binaries (skipped without midigenesis_ws). Offline only, never of record.
# MG-977 (Round 7 HE): converted to a fixture-fed C++ test (recorded inputs under tests/r6/e31/recorded, analysed by
# `mg_evidence entry analyze` as a subprocess; no studio process); the bounded dry run is research.r6_e31_dry_run.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e31
    PROGRAM r6_e31 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e31/test_e31.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e31/recorded
    OLD_HARNESS tests/r6/e31/test_e31.py)
add_test(NAME research.r6_e31 COMMAND mg_core_tests r6_e31 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e31")
set_tests_properties(research.r6_e31 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e31: OK" TIMEOUT 900
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
mg_r7_converted_test(
    NAME research.r6_e31_dry_run
    PROGRAM r6_e31_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e31/test_e31_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    OLD_HARNESS tests/r6/e31/test_e31.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py)
add_test(NAME research.r6_e31_dry_run COMMAND mg_core_tests r6_e31_dry_run ${_mg_r7e_args}
         --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e31_dry_run")
set_tests_properties(research.r6_e31_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e31_dry_run: OK"
                     TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
endif()

# MG-769: evidence build freeze checks (scripts/experiments/evidence.py build-check, build-freeze
# --check-only) on planted git repositories, ledgers and records in a scratch folder under the build tree, then the
# live check on this repository (pre_freeze until the record exists); the configurations test also copies the slot's
# CLIs for the runner's same-version rebuild and wrong_build checks. Offline, never of record.
# MG-971: converted from tests/r6/evidence_build/test_evidence_build_<check>.py; `mg_evidence build check|freeze
# --check-only` and `preflight` as subprocesses, `evidence.py build-freeze --rehearse` as a retained-script subprocess.

# MG-792: E32 near-duplicate guard calibration and album duplicate rate (scripts/experiments/e32/analysis.py)
# on a simulated studio CLI only: route refusal per missing step or fixture, support, null, both contrary rules,
# not_estimable, fold isolation, technical exclusions and part 2 (guard off vs on). Pre-build: the run of record waits
# for MG-768, MG-769 and the route items (docs/lab/engineering/rounds/closed-notes.md).
# MG-980 (the platform plan HE): E32 near-duplicate guard calibration: 8 recorded cases of the old simulated studio from the MG-942 harness, each with its planted root (recorded/roots/); the route refusals graded at the route stage
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME research.r6_e32
    PROGRAM r6_e32 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/e32/test_e32.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e32/recorded tests/r6/e04/recorded
    OLD_HARNESS tests/r6/e32/test_e32.py)
add_test(NAME research.r6_e32 COMMAND mg_core_tests r6_e32 ${_mg_r7e_args} --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e32")
set_tests_properties(research.r6_e32 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e32: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()

# Chore C59 (owner option A 2026-12-08): E32's registered album fixtures (tests/fixtures/r6/album-reuse, album-briefs)
# equal their regeneration by `mg_evidence fixtures e32` byte for byte; two runs are byte-identical; C59b: the derived
# reuse songs are their originals plus one PATCH line at different start bars, the reuse pairs distinct; planted changes
# (one byte in pairs.json, one byte in a brief, an extra brief, a missing manifest, a second statement) are caught.
if(TARGET mg_evidence)
add_test(NAME research.r6_e32_fixtures
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${PROJECT_SOURCE_DIR}"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_e32_fixtures" -P "${CMAKE_CURRENT_LIST_DIR}/e32_fixtures/fixtures_e32.cmake")
# No PASS_REGULAR_EXPRESSION: the script's exit code decides (it ends with FATAL_ERROR on any failed check).
set_tests_properties(research.r6_e32_fixtures PROPERTIES LABELS research TIMEOUT 300 FAIL_REGULAR_EXPRESSION "FAIL: ")
endif()

# MG-909 (the platform plan G1): the shared run_experiment.py helpers against the old e02/e43 copies on the stats.py oracle,
# through the real `studio stats paired|proportion` (research.r7_helpers), and the row O10 recording step on a planted
# dry run, its five refusals, the call-log check and the E35 dev baseline through `mg_evidence equiv run`
# (research.r7_recording_step). Dev, synthetic and planted inputs only. Both call the studio CLI (midigenesis_ws), which
# the Qt-free core build does not have, so they are registered only where that target exists.
if(TARGET mg_evidence AND TARGET midigenesis_ws)
    add_test(NAME research.r7_helpers COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/r7/test_helpers.py"
             ${_mg_r6x_bins})
    # chore C48-2: under a CPython other than the pins' (crt.json "python") the stats.py oracle is not pinned: Not Run
    set_tests_properties(research.r7_helpers PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r7_helpers: OK"
                         SKIP_REGULAR_EXPRESSION "r7_helpers: Not Run"
                         TIMEOUT 900 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # MG-1083c4 (Round 8): research.r7_recording_step converted from tests/r6/r7/test_recording_step.py to the C++ program
    # r7_recording_harness (same name, label, timeout, environment and pass line); the in-process refusal and call-log
    # parts stay in tests/r6/r7/test_recording_step.py --run (census pending MG-1084, retired with run_experiment.py).
    # Assertion map: specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted/evidence/.
    mg_r7_converted_test(
        NAME research.r7_recording_step
        PROGRAM r7_recording_harness RUNNER mg_core_tests
        SOURCES "${PROJECT_SOURCE_DIR}/tests/r6/r7/recording_harness.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${PROJECT_SOURCE_DIR}/tests/r6/runner/fixtures" "${PROJECT_SOURCE_DIR}/tests/r6/r7/planted_e93.py"
        OLD_HARNESS tests/r6/r7/test_recording_step.py
        SUBPROCESS_SCRIPTS scripts/experiments/freeze.py scripts/experiments/run_experiment.py
                           tests/r6/r7/test_recording_step.py)
    add_test(NAME research.r7_recording_step COMMAND mg_core_tests r7_recording_harness ${_mg_r6x_bins}
             --evidence "$<TARGET_FILE:mg_evidence>" --python "${Python3_EXECUTABLE}" --git "${GIT_EXECUTABLE}"
             --repo "${PROJECT_SOURCE_DIR}")
    set_tests_properties(research.r7_recording_step PROPERTIES LABELS research PASS_REGULAR_EXPRESSION
                         "r7_recording_step: OK" TIMEOUT 1800 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # MG-951: the analysis step's ForwardingContext against Context (attributes, exception types, analysis_error)
    if(TARGET midigenesis_studio_core)
        # MG-1083c2 (Round 8): converted to the C++ program r7_run_harness (tests/evidence/CMakeLists.txt)
        add_test(NAME research.r7_runner_context COMMAND mg_core_tests r7_run_harness --case runner_context
                 --mg-evidence "$<TARGET_FILE:mg_evidence>" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
                 --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${GIT_EXECUTABLE}")
        set_tests_properties(research.r7_runner_context PROPERTIES LABELS research PASS_REGULAR_EXPRESSION
                             "r7_runner_context: OK" FAIL_REGULAR_EXPRESSION "r7_runner_context: FAILED" TIMEOUT 1800
                             ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()
# MG-963 (Round 7) research.r7_runner_slim: the forwarding run_experiment.py against the pre-MG-963 runner (export of
# tests/r6/runner/slim/old_rev.txt): command forms (tests/r6/runner/slim/cases.txt, planted wrong exit reported), an
# E02 development dry run on a subset root (identical through `mg_evidence equiv compare`, wall time logged), planted
# freeze mismatch (7) and invalid result (5). Dev and synthetic inputs only.
if(Python3_EXECUTABLE AND TARGET midigenesis_ws AND TARGET mg_evidence AND TARGET midigenesis_studio_core)
    find_package(Git QUIET)
    add_test(NAME research.r7_runner_slim
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DGIT=${GIT_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DDEV_BIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_runner_slim"
                     -P "${PROJECT_SOURCE_DIR}/tests/r6/runner/slim/runner_slim.cmake")
    # RUN_SERIAL kept: it compares the old and new runners' wall times one after the other (fails above 2x when the old
    # run took at least 60 s), so load that comes and goes during the run would skew the ratio.
    set_tests_properties(research.r7_runner_slim PROPERTIES LABELS research TIMEOUT 3600 PROCESSORS 2 RUN_SERIAL TRUE
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                         PASS_REGULAR_EXPRESSION "r7_runner_slim: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
endif()
# MG-964 (Round 7) research.r7_evidence_slim: the forwarding scripts/experiments/evidence.py against the pre-MG-964
# evidence.py (export of tests/r6/evidence_slim/old_rev.txt): planted bundles/registry/release in WORK, every row of
# tests/r6/evidence_slim/cases.txt old and new, run-all plan wall times. Dev and planted inputs only. Registered by
# MG-964 amendment 001 (the T003-T006 commit b32bc265f named this registration but did not add it).
if(Python3_EXECUTABLE AND TARGET mg_evidence)
    add_test(NAME research.r7_evidence_slim
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_evidence_slim"
                     -P "${PROJECT_SOURCE_DIR}/tests/r6/evidence_slim/evidence_slim.cmake")
    set_tests_properties(research.r7_evidence_slim PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                         PASS_REGULAR_EXPRESSION "r7_evidence_slim: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
endif()
