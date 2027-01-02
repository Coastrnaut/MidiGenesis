# mg_ledger: Qt-free, portable C++20 port of scripts/ledger.py (MG-837: load, byte-identical save and
# `validate`; MG-838: record, set, wording, lint and extend; MG-839: evidence, owner-review, baseline,
# ci-evidence; later features add the rest). It links neither
# Qt nor mg_core: the ordered JSON value keeps key order, integer text and lone surrogates, which the core JSON (sorted std::map) does not. Never installed.
# Portable rule (owner 2026-12-04): standard C++20 only; no Windows-only headers, COM, .NET or Win32 calls. MG-987: git
# and the Spec Kit scripts are started through the platform seam (mg_platform, include/midigenesis/core/platform.h;
# still no mg_core), which also answers the platform traits; mg_ledger has no platform branch of its own.
add_library(mg_ledger_lib STATIC
    json.cpp
    pyfmt.cpp
    sha256.cpp
    text.cpp
    process.cpp
    ledger.cpp
    validate.cpp
    canon.cpp
    clock.cpp
    output.cpp
    commands.cpp
    # MG-839: evidence, owner-review, baseline and ci-evidence commands
    pyjson.cpp
    reports.cpp
    baseline.cpp
    ci_evidence.cpp
    reports_cli.cpp
    # MG-840: bind, premerge, generated-files, round bootstrap/amend and amend-round6
    part4_cli.cpp
    bind.cpp
    premerge.cpp
    generated.cpp
    ux_render.cpp
    round_amend6.cpp
    round.cpp
    # chore C39 (2026-12-07): repath (recorded path substitutions accepted by the frozen-spec checks)
    repath.cpp
    # MG-1003 (F02-a): reachable spec history read API (spec-history map, show, verify, audit)
    spec_history.cpp
    # MG-1086 (F02-b): feature lifecycle and staged spec folder deletion (spec-lifecycle)
    spec_lifecycle.cpp
    # CR-19 (living backlog): backlog view and allocate
    backlog.cpp
    # MG-1143 (CR-08): start labels read by backlog --recordable
    start_labels.cpp
    # phase 2 wave 0 (owner decision 97): archived rows, compact and restore
    archive.cpp
    # MG-2151: outside references and the origin of their licence labels
    references.cpp)
target_include_directories(mg_ledger_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(mg_ledger_lib PUBLIC cxx_std_20)
target_link_libraries(mg_ledger_lib PUBLIC mg_platform)
mg_apply_flags(mg_ledger_lib)

add_executable(mg_ledger main.cpp)
target_link_libraries(mg_ledger PRIVATE mg_ledger_lib)
mg_apply_flags(mg_ledger)
