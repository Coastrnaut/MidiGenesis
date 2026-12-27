# mg_evidence (MG-906; owner Q2: a separate tool, not mg_ledger subcommands): the evidence governance of
# scripts/experiments (registry, freeze, equivalence, bundles, transcripts, release ...) in Qt-free C++. It links
# mg_core (JSON, sha256, statistics) and mg_ledger_lib (only for the allowlisted process helper, which starts git and
# programs; mg_ledger_lib itself links nothing). Never installed. Portable standard C++ only (tooling-portable check).
# The deferred mg_assert_qt_free(mg_evidence) stops the configure when the link closure reaches Qt or a network library
# (governance.r7_evidence_no_qt checks that this call is here and proves the guard on planted targets).
add_library(mg_evidence_lib STATIC
    canonjson.cpp
    files.cpp
    proc.cpp
    cli.cpp
    commands.cpp
    canon.cpp
    fixtures_e32.cpp  # chore C59: E32 album fixtures generator
    hash_commands.cpp  # sha256 and lane-files (study400 scripts)
    lakh.cpp  # MG-3704: Lakh corpus selection rules and counts-only summary
    lakh_commands.cpp  # MG-3704: lakh-select and lakh-summary
    giga.cpp  # MG-3709: GigaMIDI selection rules (known released songs)
    giga_commands.cpp  # MG-3709: giga-select
    lakh_stats.cpp  # MG-3705: Lakh genre statistics (aggregate only)
    lakh_stats_commands.cpp  # MG-3705: lakh-stats
    review_serve.cpp  # MG-3618: hashing and canonical JSON for the review package
    # G004 musician commands (MG-1511, MG-1512, MG-1514, MG-1515, MG-1516)
    musician/song_folder.cpp
    musician/library_export.cpp
    musician/issue_report.cpp
    musician/song_report.cpp
    musician/run_report.cpp
    musician/fragments.cpp
    experiment_rows.cpp  # MG-3696: experiment.py's row helpers (review-serve rows.* ops)
    review_modules.cpp  # MG-3699: the review modules' helpers (review-serve review.* ops)
    experiment_runner.cpp  # MG-3697: experiment.run()'s decisions as a step engine (review-serve runner.* ops)
    refusals.cpp
    secret.cpp
    experiments.cpp
    registry.cpp
    selfcheck.cpp
    transcript.cpp
    registry_commands.cpp
    equiv_compare.cpp
    equiv_export.cpp
    equiv_run.cpp
    equiv_report.cpp
    equiv_commands.cpp
    freeze.cpp
    freeze_commands.cpp
    pyvalue.cpp
    runner_checks.cpp
    deviations.cpp
    runner_commands.cpp
    run_preflight.cpp  # owner decision 97: the one registered-run preflight (start, retry, resume)
    build_record.cpp
    build_commands.cpp
    fidelity.cpp  # MG-3713: translation fidelity comparator
    fidelity_commands.cpp  # MG-3713: fidelity-compare, -members, -run, -report
    contract_options_commands.cpp  # MG-3727: contract-options
    pyfmt.cpp
    entries.cpp
    results.cpp
    cards.cpp
    results_commands.cpp
    zipstore.cpp
    bundle.cpp
    lineage.cpp
    bundle_commands.cpp
    brief_grammar.cpp
    claims.cpp
    tables.cpp
    claims_commands.cpp
    # mg_evidence run (MG-951 runner Context, MG-952 rendering)
    run_state.cpp
    run.cpp
    run_steps.cpp
    run_render.cpp
    run_prereg.cpp
    journal.cpp
    runall.cpp
    # clean room (MG-953)
    cleanroom.cpp
    worktree_check.cpp  # MG-4730: the check before a worktree is removed
    reproduce.cpp
    reproduce_label.cpp  # MG-1162: reproduce label
    reproduce_track.cpp
    release.cpp
    licences.cpp  # MG-1247: licence classes
    # mg_evidence op (MG-956..959, the studio.py operator)
    op_session.cpp
    op_child.cpp
    op_verbs.cpp
    op_replay.cpp
    op_experiment.cpp
    op_lint.cpp
    op_tools.cpp
    # M1-M3 entry analyses (MG-930..934 shared design, specs/930-mg-930-migrate-e02-to-cli/research.md)
    entries/pyjson.cpp
    entries/recorded.cpp
    entries/entry.cpp
    entries/e02.cpp
    entries/e17.cpp
    entries/e29.cpp
    entries/e59.cpp
    # M2 (MG-935..937)
    entries/e43.cpp
    entries/e63.cpp
    entries/e57.cpp
    entries/e52.cpp
    entries/e31.cpp
    # M4 (MG-940/941)
    entries/m4common.cpp
    entries/e51.cpp
    entries/e48.cpp
    entries/e49.cpp
    entries/e42.cpp
    entries/e47.cpp
    entries/m3common.cpp  # M3 (MG-938, MG-939)
    entries/m3step.cpp
    entries/e03.cpp
    entries/e64.cpp
    entries/e01.cpp
    entries/e07.cpp
    entries/e44.cpp
    entries/m6common.cpp  # M6 (MG-945, MG-946)
    entries/e05.cpp
    entries/e08.cpp
    entries/e09.cpp
    entries/e11.cpp
    entries/e10.cpp
    # M5 (MG-942..944)
    entries/e39.cpp
    entries/e32.cpp
    entries/e50.cpp
    entries/e04.cpp
    entries/e58.cpp
    entries/e56.cpp
    # M7 (MG-947/948)
    entries/m7common.cpp
    entries/e13.cpp
    entries/e60.cpp
    entries/e14.cpp
    entries/e15.cpp
    entries/e26.cpp
    # M8 (MG-949)
    entries/m8common.cpp
    entries/e34.cpp
    entries/e35.cpp
    entries/e36.cpp
    entries/e41.cpp
    entries/e65.cpp
    entries/e46.cpp
    entries/e06.cpp  # M9 (MG-931)
    # MG-1110: the brief overlap audit (mg_evidence audit measure | overlap | fingerprint)
    audit/audit_rules.cpp
    audit/audit_text.cpp
    audit/audit_melody.cpp
    audit/audit_readers.cpp
    audit/audit_commands.cpp
    # MG-1042: typed kit definitions (mg_evidence kit validate | migrate | map | scaffold)
    kit/definition.cpp
    kit/migrate.cpp
    kit/kit_commands.cpp
    # MG-1043: kit operation registry, plan, run, parity, overhead
    kit/ops/registry.cpp
    kit/ops/operations.cpp
    kit/ops/regen_arms.cpp
    kit/ops/scoped/store.cpp
    kit/ops/scoped/apply.cpp
    kit/ops/scoped/base_check.cpp
    kit/run/plan.cpp
    kit/run/run.cpp
    kit/run/report.cpp
    kit/run/campaign.cpp
    # MG-1044: kit attempt records (lineage, verify, sanitize, recover, curate, replay, fidelity)
    kit/records/record.cpp
    kit/records/lineage.cpp
    kit/records/integrity.cpp
    kit/records/bundle_parts.cpp
    kit/records/sanitize.cpp
    kit/records/replay.cpp
    kit/records/fidelity.cpp
    # MG-1045: kit paired checks (check, compare, paired) and the blind listening packet
    kit/verify/check.cpp
    kit/verify/compare.cpp
    kit/verify/paired.cpp
    kit/packet/packet.cpp
    # MG-1046: kit dev corpus, regress, promotion record and grouped report
    kit/promote/corpus.cpp
    kit/promote/regress.cpp
    kit/promote/promote.cpp
    kit/promote/report.cpp
    sources.cpp  # F36 (MG-1017): sources check
    listening_check.cpp  # MG-1140: listening-check
    # MG-1069: recipe lifecycle decisions and caller maps
    kit/recipes/recipe_decide.cpp
    # MG-1103: the 0 USD negative and positive controls (kit controls generate | compare)
    kit/controls/generate.cpp
    kit/controls/derange.cpp
    kit/controls/compare.cpp
    # MG-1150: NE6' pair driver (mg_evidence ne6 check-order | run)
    ne6/order.cpp
    ne6/params.cpp
    ne6/workspace.cpp
    ne6/driver.cpp
    ne6/commands.cpp
    ne6_operator_scan.cpp  # MG-1151: operator-output Q scan
    token_bound.cpp  # MG-1153: token-bound --check
    harmonise.cpp  # MG-1510: harmonise-compare (one melody, several families of chord methods)
    groove_reference.cpp  # MG-3708: groove-reference list|stats (Groove funk drum reference, aggregates only)
    role_passk.cpp  # MG-1274: role-passk (per-role rejection rate and pass^k)
    cli_backend.cpp  # MG-1221: backend-fields (cell backend record contract)
    cli_backend_check.cpp  # MG-1222: backend-check (API and CLI cells never pooled)
    lane_switch.cpp  # MG-1220: lane-switch announce|guard
    attempt_ledger.cpp  # MG-2092: attempt-ledger append|list (append-only stage attempt ledger)
    composite_rank.cpp  # MG-1900: composite-rank (ranking that one inflated metric cannot carry)
    history.cpp  # MG-2082: history verify | prov
    coverage.cpp  # MG-3811: which entries a full run skipped
    status_guard.cpp  # MG-2084: run-all / run sealed and paid guard
    backup.cpp  # MG-1807: backup (copy-only, listed exclusions, owner commits and pushes)
    refusal_classes.cpp  # MG-1352: refusal-classes
    arm_registration.cpp  # MG-1340: arm-registration check
    record_scan.cpp  # MG-1324: record-scan (leaks in a record before it leaves the private repository)
    bench_present.cpp  # MG-1354: bench-present
    cap_prefix.cpp  # MG-1350: cap-prefix (capped run equals the uncapped prefix)
    provenance_check.cpp  # MG-1833: provenance-check (run calls, models, effort and timeout against the frozen plan)
    job_timing.cpp  # MG-1326: job timing record builder and check
    spend_stream.cpp  # MG-1334: stream create|show|lock-check|hold (one spend stream per paid lane)
    spend_reconcile.cpp  # MG-1336: spend-reconcile
    job_timing_commands.cpp)  # MG-1326: job-timing record | check | show
target_include_directories(mg_evidence_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
# MG-1017: the counting rule data (sources/rule-v1.json) embedded as a raw string, LF only, so the command needs no
# source tree; --rule FILE replaces it for one run.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/sources/rule-v1.json" MG_SOURCES_RULE_V1)
string(REPLACE "
" "
" MG_SOURCES_RULE_V1 "${MG_SOURCES_RULE_V1}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/sources/rule-v1.json")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/sources/rule_v1.h.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/sources_rule_v1.h" @ONLY)
target_include_directories(mg_evidence_lib PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(mg_evidence_lib PUBLIC cxx_std_20)
target_link_libraries(mg_evidence_lib PUBLIC mg_core mg_ledger_lib)
mg_apply_flags(mg_evidence_lib)

add_executable(mg_evidence main.cpp)
target_link_libraries(mg_evidence PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence)
# Windows passes the arguments as UTF-8, as the other platforms do (the manifest that mg_repo_check uses): names and paths with
# accents reach every command unchanged. A wmain would not do: some commands open a path in the system's code page.
if(MSVC)
    target_sources(mg_evidence PRIVATE "${PROJECT_SOURCE_DIR}/cmake/utf8_arguments.manifest")
endif()
# The experiment runner finds mg_evidence beside midigenesis_studio_core (its release folder). The full Windows build
# gets one shared folder from qt_standard_project_setup(); builds without it (the Qt-free core build, Linux, macOS) put
# mg_evidence in the studio core's folder, so the runner's dry runs (E26, E32) find it there too (gate CI core failure).
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY AND TARGET midigenesis_studio_core)
    get_target_property(_mg_studio_core_dir midigenesis_studio_core BINARY_DIR)
    set_target_properties(mg_evidence PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_mg_studio_core_dir}")
    # run-all starts mg_repo_check as its outbound observer and looks for it beside mg_evidence (Mac report, 2026-12-21).
    set_target_properties(mg_repo_check PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_mg_studio_core_dir}")
endif()

# MG-915: the E15 endpoint poller is its own program in its own folder (tools/evidence/poll/CMakeLists.txt); mg_evidence
# links no network library.
add_subdirectory(poll)

include(MidiGenesisQtFreeGuard)
cmake_language(DEFER DIRECTORY "${PROJECT_SOURCE_DIR}" CALL mg_assert_qt_free mg_evidence)
