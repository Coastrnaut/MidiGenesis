# mg_evidence (MG-906, Round 7 G1; owner Q2: a separate tool, not mg_ledger subcommands): the evidence governance of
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
    build_record.cpp
    build_commands.cpp
    pyfmt.cpp
    entries.cpp
    results.cpp
    cards.cpp
    results_commands.cpp
    zipstore.cpp
    bundle.cpp
    lineage.cpp
    bundle_commands.cpp
    claims.cpp
    tables.cpp
    claims_commands.cpp)
target_include_directories(mg_evidence_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(mg_evidence_lib PUBLIC cxx_std_20)
target_link_libraries(mg_evidence_lib PUBLIC mg_core mg_ledger_lib)
mg_apply_flags(mg_evidence_lib)

add_executable(mg_evidence main.cpp)
target_link_libraries(mg_evidence PRIVATE mg_evidence_lib)
mg_apply_flags(mg_evidence)

# MG-915: the E15 endpoint poller is its own program (the guard below refuses network libraries in mg_evidence). It reads
# the connection tables through the offline probe's platform layer (mg_offline_os, tools/repo_check) and links mg_core
# only for JSON and the platform helpers.
add_executable(mg_evidence_poll poll/poll_main.cpp)
target_link_libraries(mg_evidence_poll PRIVATE mg_offline_os mg_core)
mg_apply_flags(mg_evidence_poll)

include(MidiGenesisQtFreeGuard)
cmake_language(DEFER DIRECTORY "${PROJECT_SOURCE_DIR}" CALL mg_assert_qt_free mg_evidence)
