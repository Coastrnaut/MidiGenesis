# Batch R6-276 (MG-852): performance report checks (MG-542..MG-551); parity record tests/repo_check/parity/r6-276.json.
# The old Python registrations lived in tests/performance.cmake; names, pass expressions and the 120 s timeouts are
# kept. The *_smoke tests stay in tests/performance.cmake (they run the Qt benchmarks first) and call the same
# subcommands with --smoke. No timing claim comes from CTest: the record tests check recorded reports only.
set(_mg_perf_fixtures "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
# Record fixtures: byte copies of the recorded reports (owner 2026-12-05: .autonomy/evidence/ is no longer in git).
set(_mg_perf_ev "${PROJECT_SOURCE_DIR}/tests/fixtures/records")

# MG-542: report checker self-test (valid fixture accepted; missing journey, inconsistent statistics, missing metadata,
# personal path rejected; Debug rejected as a baseline) and the recorded Release baseline of this host
# (was scripts/perf_baseline_check.py).
mg_add_repo_check(NAME perf.studio_baseline_checker CHECK perf-baseline ARGS --selftest "${_mg_perf_fixtures}"
    PASS_REGULAR_EXPRESSION "perf_baseline_check: selftest OK cases=12")
mg_add_repo_check(NAME perf.studio_baseline_record CHECK perf-baseline
    ARGS "${_mg_perf_ev}/MG-542/baseline-run1.json" "${_mg_perf_ev}/MG-542/baseline-run2.json" --baseline
    PASS_REGULAR_EXPRESSION "perf_baseline_check: OK n=2")
# MG-544: frame-budget report checker (fixtures) and the recorded native report of this host (was
# scripts/frame_budget_check.py).
mg_add_repo_check(NAME perf.frame_budget_checker CHECK frame-budget ARGS --selftest "${_mg_perf_fixtures}"
    PASS_REGULAR_EXPRESSION "frame_budget_check: selftest OK cases=10")
mg_add_repo_check(NAME perf.frame_budget_record CHECK frame-budget ARGS "${_mg_perf_ev}/MG-544/frame-budget.json" --record
    PASS_REGULAR_EXPRESSION "frame_budget_check: OK rows=18")
# MG-545: interaction-latency report checker (fixtures) and the recorded native reports of this host; MG-547
# drag-release fix: the recorded report after the fix (schema v2, store_ui_block rows) (was
# scripts/interaction_latency_check.py).
mg_add_repo_check(NAME perf.interaction_latency_checker CHECK interaction-latency ARGS --selftest "${_mg_perf_fixtures}"
    PASS_REGULAR_EXPRESSION "interaction_latency_check: selftest OK cases=18")
mg_add_repo_check(NAME perf.interaction_latency_fix_record CHECK interaction-latency
    ARGS "${_mg_perf_ev}/MG-545/fix-after.json" --record
    PASS_REGULAR_EXPRESSION "interaction_latency_check: OK rows=18")
mg_add_repo_check(NAME perf.interaction_latency_record CHECK interaction-latency
    ARGS "${_mg_perf_ev}/MG-545/latency.json" --record
    PASS_REGULAR_EXPRESSION "interaction_latency_check: OK rows=15")
# MG-546: workspace-scale report checker (fixtures) and the recorded native report of this host (was
# scripts/workspace_scale_check.py).
mg_add_repo_check(NAME perf.workspace_scale_checker CHECK workspace-scale ARGS --selftest "${_mg_perf_fixtures}"
    PASS_REGULAR_EXPRESSION "workspace_scale_check: selftest OK cases=10")
mg_add_repo_check(NAME perf.workspace_scale_record CHECK workspace-scale ARGS "${_mg_perf_ev}/MG-546/scale.json" --record
    PASS_REGULAR_EXPRESSION "workspace_scale_check: OK sizes=2 plans=[0-9]+")
set(_mg_perf_tests
    perf.studio_baseline_checker perf.studio_baseline_record perf.frame_budget_checker perf.frame_budget_record
    perf.interaction_latency_checker perf.interaction_latency_fix_record perf.interaction_latency_record
    perf.workspace_scale_checker perf.workspace_scale_record)
# The MG-550 and MG-548 checker pairs were registered only in Qt builds (beside their benchmarks); kept that way so the
# test list of every preset is unchanged.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    # MG-550: startup/resume report checker (fixtures) and the recorded report (was scripts/startup_resume_check.py).
    mg_add_repo_check(NAME perf.startup_resume_checker CHECK startup-resume ARGS --selftest "${_mg_perf_fixtures}"
        PASS_REGULAR_EXPRESSION "startup_resume_check: selftest OK cases=10")
    mg_add_repo_check(NAME perf.startup_resume_record CHECK startup-resume ARGS "${_mg_perf_ev}/MG-550/startup.json" --record
        PASS_REGULAR_EXPRESSION "startup_resume_check: OK rows=15")
    # MG-548: memory budget report checker (fixtures) and the recorded report (was scripts/memory_budget_check.py).
    mg_add_repo_check(NAME perf.memory_budget_checker CHECK memory-budget ARGS --selftest "${_mg_perf_fixtures}"
        PASS_REGULAR_EXPRESSION "memory_budget_check: selftest OK cases=8")
    mg_add_repo_check(NAME perf.memory_budget_record CHECK memory-budget ARGS "${_mg_perf_ev}/MG-548/memory.json" --record
        PASS_REGULAR_EXPRESSION "memory_budget_check: OK rows=16")
    list(APPEND _mg_perf_tests perf.startup_resume_checker perf.startup_resume_record perf.memory_budget_checker
        perf.memory_budget_record)
endif()
# MG-551: performance gate rules on fixtures and the recorded gate runs of the baseline host (was
# scripts/performance_gate.py); the clean rerun of the two reports that the full run measured under concurrent load.
mg_add_repo_check(NAME perf.performance_gate_checker CHECK performance-gate ARGS --selftest "${_mg_perf_fixtures}"
    PASS_REGULAR_EXPRESSION "performance_gate: selftest OK cases=6")
mg_add_repo_check(NAME perf.performance_gate_record CHECK performance-gate
    ARGS check "${_mg_perf_ev}/MG-551/run-20261201T175404Z/gate.json"
    PASS_REGULAR_EXPRESSION "performance_gate: OK metrics=60 ")
mg_add_repo_check(NAME perf.performance_gate_rerun_record CHECK performance-gate
    ARGS check "${_mg_perf_ev}/MG-551/run-20261201T183644Z/gate.json"
    PASS_REGULAR_EXPRESSION "performance_gate: OK metrics=60 ")
list(APPEND _mg_perf_tests perf.performance_gate_checker perf.performance_gate_record perf.performance_gate_rerun_record)
set_tests_properties(${_mg_perf_tests} PROPERTIES TIMEOUT 120)
unset(_mg_perf_tests)
unset(_mg_perf_fixtures)
unset(_mg_perf_ev)
