# Fast gate scope (owner decision 96, 2026-12-14: "do the slim down now and get me a gate that passes in 30 minutes").
# Plan: docs/lab/engineering/fast-gate-plan.md.
#
# mg_gate_scope(<test name> <out var>) sets <out var> to one of:
#   ""        the test runs in the gate (product guards: core, unit, regression, goldens, CLI/MCP, studio offscreen,
#             the Qt-free proof, security, offline and provider rules). This is the default for every test, so a new
#             test is a product guard until it is named here.
#   history   history and process governance (freeze, seams, registrations, wording, docs count, paths, specs, ledger
#             state, reports). Out of the gate; CI still runs it in phase 1 only, as a stopgap. Phase 2 removes these
#             checks outright once the owner approves.
#   full      useful but slow, or a test of research/experiment tooling or of the process tools themselves. Out of the
#             gate; CI and on demand (`ctest --preset <family>-release`, or `ctest -L ^full$`).
# tests/tiers.cmake adds the label (history or full) to each test; the <family>-product test presets exclude both.
# Plain names and plain prefixes only (no patterns). Usable in script mode: cmake -DNAMES=<file> -P tests/gate_scope.cmake
# prints `<scope or gate>\t<name>` per line of <file>.
if(CMAKE_SCRIPT_MODE_FILE)
    cmake_minimum_required(VERSION 3.25)
endif()
include_guard(GLOBAL)

# The lists are set inside mg_gate_scope (a macro body), because tests/tiers.cmake calls it from a deferred pass in the
# top-level directory, which does not see variables set in tests/.
macro(_mg_gate_scope_lists)
# governance.* tests that are product guards and stay in the gate (exact names after "governance.").
set(MG_GATE_KEEP_GOVERNANCE
    qt_free_core qt_free_core_selftest architecture architecture_negative qt_forward_decl qt_forward_decl_negative
    qt_tests_headless msvc_flags_guard
    cli_auth cli_auth_selftest provider_privacy provider_privacy_negative offline_probe_negative offline_probe_selftest
    threat_model threat_model_negative r6_multikey_redaction r6_mgl_mine_diagnostics_redaction
    workspace_access workspace_access_negative workspace_access_negative_sql workspace_envelope_oracle
    workspace_fault_oracle workspace_schema_oracle workspace_sqlite_oracle workspace_sqlite_oracle_native
    workspace_sqlite_oracle_native_planted_corrupt workspace_sqlite_oracle_native_planted_schema
    r6_mcp_interop_structural r6_install_without_python)

# governance.* prefixes (after "governance.") that test live tools rather than records: full, not history.
set(MG_GATE_FULL_GOVERNANCE_PREFIXES
    gate_ r6_gate_ job_run build_token temp_ cmake_script_policy r6_tooling_portable r7_cmake_scripts_portable
    r7_repo_check_portable r6_repo_check_ r6_no_python_tooling r6_ledger_cpp_ r6_mg_ledger_ ledger_validator
    r6_stats_ r7_stats_ r6_journal_ r6_runner r6_operator_ r6_oracle_ r6_reproduce_ r6_pipeline_ r6_release_
    r6_bundle_ r6_lineage_ r6_selfcheck_ r6_tables_ r6_mgl_ r6_theory_reference r6_corpus_loader r6_critique_
    r6_cleanroom_ r6_drift_ r6_multiverse r6_mtmm_stats r6_construct_stats r6_family_holm_once r6_multiplicity_
    r6_fuzz_oracle_selftest r7_harness_mutation_driver r8_test_select_ r8_disposable_candidate r8_candidate_checks_
    r8_native_fixture_faults r8_serial_locks_b r8_test_temp_reset sbom distribution qt_attribution)

# Other prefixes that leave the gate for the full label: research and experiment tooling, and the slow operator,
# studio-client and kill-census families (each over a minute in the 12-12 gate, MG-1000 run 20261212T172615Z).
set(MG_GATE_FULL_PREFIXES
    evidence. research. oracle. cli.operator_ cli.r6_operator_ cli.studio_client_cli_parity cli.r6_studio_client_
    cli.r6_studio_script_kill_census)

# Single slow tests (60 s or more in that gate) that leave the gate for the full label.
set(MG_GATE_FULL_TESTS
    cli.r8_explicit_inputs cli.r6_studio_catalog_sufficiency cli.r6_compose_rounds_run cli.r7_plan_set
    cli.r6_studio_analyze_seams_block cli.r7_theory_fixtures_generate ne6.reserve_last_2u)
endmacro()

function(_mg_gate_scope_starts out name)
    set(hit OFF)
    foreach(p IN LISTS ARGN)
        string(FIND "${name}" "${p}" at)
        if(at EQUAL 0)
            set(hit ON)
            break()
        endif()
    endforeach()
    set(${out} ${hit} PARENT_SCOPE)
endfunction()

function(mg_gate_scope name out)
    _mg_gate_scope_lists()
    set(scope "")
    if(name IN_LIST MG_GATE_FULL_TESTS)
        set(scope full)
    elseif(name MATCHES "^docs[.]")
        set(scope history)
    elseif(name MATCHES "^governance[.](.*)$")
        set(rest "${CMAKE_MATCH_1}")
        if(rest IN_LIST MG_GATE_KEEP_GOVERNANCE)
            set(scope "")
        else()
            _mg_gate_scope_starts(tool "${rest}" ${MG_GATE_FULL_GOVERNANCE_PREFIXES})
            if(tool)
                set(scope full)
            else()
                set(scope history)
            endif()
        endif()
    else()
        _mg_gate_scope_starts(slow "${name}" ${MG_GATE_FULL_PREFIXES})
        if(slow)
            set(scope full)
        endif()
    endif()
    set(${out} "${scope}" PARENT_SCOPE)
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE AND DEFINED NAMES)
    file(STRINGS "${NAMES}" _names)
    foreach(_n IN LISTS _names)
        string(STRIP "${_n}" _n)
        if(_n STREQUAL "")
            continue()
        endif()
        mg_gate_scope("${_n}" _s)
        if(_s STREQUAL "")
            set(_s gate)
        endif()
        message("${_s}\t${_n}")
    endforeach()
endif()
