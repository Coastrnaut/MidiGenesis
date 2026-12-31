# MG-1014 (the refactor plan F27-D / F26): test tiers (specs/1014-mg-1014-test-tiers/contracts/tiers.md).
# Every CTest test gets exactly one primary tier label: tier_gate (the full gate: every test, the default),
# tier_extended or tier_release (opt-in tiers, filled only through the refactor owner decision 15 audit with a DISPOSITION).
# tier_fast is a subset of tier_gate: governance./docs./build. names plus `mg_tier_entry(... TIER fast)` entries.
# Existing labels are kept. Paid runs are never tests: the label `paid` is refused here and a command argument
# `real_validation` is refused by cmake/tier_manifest.cmake.
#
#   mg_tier_entry(<test> TIER <fast|extended|release> [DISPOSITION <id>] [CONDITIONAL])
#   mg_tier_unavailable(<name> REASON <text> FOLLOWUP <id>)
#   mg_tier_family(<name prefix> TIER <extended|release> DISPOSITION <id> [CONDITIONAL])
#
# mg_tier_family puts every registered test whose name starts with <name prefix> (a plain text prefix, not a pattern)
# into the tier; an mg_tier_entry for the same test wins. A family that matches no registered test is refused unless it
# is CONDITIONAL (its tests exist only in some configurations, for example not in a build without Python).
#
# The labels are applied by one deferred pass at the end of the top-level directory, so entries may name tests that
# are registered later in any subdirectory. Refusals are configure errors starting with `tiers:` and naming the test.
# Writes <build>/tiers/unavailable.txt (one `<name>\t<reason>\t<followup>` line per unavailable check).
include_guard(GLOBAL)
# Owner decision 96 (2026-12-14): the fast gate's scope labels registered_run and full (tests/gate_scope.cmake), added in the
# same deferred pass; a governance.* or docs.* test on none of its lists is refused at configure.
include("${CMAKE_CURRENT_LIST_DIR}/gate_scope.cmake")

# _mg_tiers_list(<name> <out var>): a list-valued global property
function(_mg_tiers_list name out_var)
    get_property(v GLOBAL PROPERTY ${name})
    set(${out_var} "${v}" PARENT_SCOPE)
endfunction()

function(mg_tier_entry test)
    cmake_parse_arguments(PARSE_ARGV 1 E "CONDITIONAL" "TIER;DISPOSITION" "")
    if(NOT E_TIER MATCHES "^(fast|extended|release)$")
        message(SEND_ERROR "tiers: ${test}: TIER must be fast, extended or release (got '${E_TIER}')")
        return()
    endif()
    if(E_TIER MATCHES "^(extended|release)$" AND "${E_DISPOSITION}" STREQUAL "")
        message(SEND_ERROR "tiers: ${test}: an ${E_TIER} entry needs a DISPOSITION (the OD-R8-15 audit row)")
        return()
    endif()
    _mg_tiers_list(MG_TIER_ENTRY_NAMES names)
    if(test IN_LIST names)
        get_property(prev GLOBAL PROPERTY "MG_TIER_ENTRY_${test}")
        if(prev STREQUAL E_TIER)
            message(SEND_ERROR "tiers: ${test}: duplicate entry (TIER ${E_TIER} twice)")
        else()
            message(SEND_ERROR "tiers: ${test}: duplicate entry puts the test in two primary tiers (${prev}, ${E_TIER})")
        endif()
        return()
    endif()
    set_property(GLOBAL APPEND PROPERTY MG_TIER_ENTRY_NAMES "${test}")
    set_property(GLOBAL PROPERTY "MG_TIER_ENTRY_${test}" "${E_TIER}")
    set_property(GLOBAL PROPERTY "MG_TIER_DISPOSITION_${test}" "${E_DISPOSITION}")  # MG-1163: tiers/entries.tsv
    if(E_CONDITIONAL)
        set_property(GLOBAL APPEND PROPERTY MG_TIER_CONDITIONAL "${test}")
    endif()
endfunction()

function(mg_tier_unavailable name)
    cmake_parse_arguments(PARSE_ARGV 1 U "" "REASON;FOLLOWUP" "")
    if("${U_REASON}" STREQUAL "" OR "${U_FOLLOWUP}" STREQUAL "")
        message(SEND_ERROR "tiers: ${name}: mg_tier_unavailable needs a REASON and a FOLLOWUP")
        return()
    endif()
    string(REGEX REPLACE "[\t\r\n;]+" " " U_REASON "${U_REASON}")
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -E false)
    set_tests_properties(${name} PROPERTIES DISABLED TRUE LABELS "tier_extended;tier_unavailable")
    set_property(GLOBAL APPEND PROPERTY MG_TIER_UNAVAILABLE "${name}\t${U_REASON}\t${U_FOLLOWUP}")
endfunction()

function(mg_tier_family prefix)
    cmake_parse_arguments(PARSE_ARGV 1 F "CONDITIONAL" "TIER;DISPOSITION" "")
    if(NOT (F_TIER STREQUAL "extended" OR F_TIER STREQUAL "release"))
        message(SEND_ERROR "tiers: family ${prefix}: TIER must be extended or release (got '${F_TIER}')")
        return()
    endif()
    if("${F_DISPOSITION}" STREQUAL "")
        message(SEND_ERROR "tiers: family ${prefix}: an ${F_TIER} family needs a DISPOSITION")
        return()
    endif()
    set_property(GLOBAL APPEND PROPERTY MG_TIER_FAMILY_PREFIXES "${prefix}")
    set_property(GLOBAL PROPERTY "MG_TIER_FAMILY_${prefix}" "${F_TIER}")
    if(F_CONDITIONAL)
        set_property(GLOBAL APPEND PROPERTY MG_TIER_CONDITIONAL_FAMILIES "${prefix}")
    endif()
endfunction()

# _mg_tiers_family_of(<test> <prefixes var> <out var>): the first family prefix the test name starts with, or empty
function(_mg_tiers_family_of test prefixes_var out_var)
    set(found "")
    foreach(prefix IN LISTS ${prefixes_var})
        string(FIND "${test}" "${prefix}" at)
        if(at EQUAL 0)
            set(found "${prefix}")
            break()
        endif()
    endforeach()
    set(${out_var} "${found}" PARENT_SCOPE)
endfunction()

# _mg_tiers_dirs(<dir> <out var>): dir and every subdirectory below it
function(_mg_tiers_dirs dir out_var)
    set(all "${dir}")
    get_property(subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(s IN LISTS subs)
        _mg_tiers_dirs("${s}" more)
        list(APPEND all ${more})
    endforeach()
    set(${out_var} "${all}" PARENT_SCOPE)
endfunction()

function(_mg_tiers_apply)
    _mg_tiers_list(MG_TIER_ENTRY_NAMES entries)
    _mg_tiers_list(MG_TIER_CONDITIONAL conditional)
    _mg_tiers_list(MG_TIER_FAMILY_PREFIXES families)
    set(families_used "")
    _mg_tiers_dirs("${CMAKE_SOURCE_DIR}" dirs)
    set(seen "")
    foreach(d IN LISTS dirs)
        get_property(tests DIRECTORY "${d}" PROPERTY TESTS)
        foreach(t IN LISTS tests)
            list(APPEND seen "${t}")
            get_property(labels TEST "${t}" DIRECTORY "${d}" PROPERTY LABELS)
            if("paid" IN_LIST labels)
                message(SEND_ERROR "tiers: ${t}: the label paid is refused; paid runs are never tests")
                continue()
            endif()
            # MG-1622: an agent-session marker in the shell that runs ctest (an agent's own terminal) never reaches a test,
            # so every test sees the same caller wherever it runs; a test that sets a marker itself keeps it.
            get_property(env TEST "${t}" DIRECTORY "${d}" PROPERTY ENVIRONMENT)
            if(NOT env MATCHES "(MIDIGENESIS_AGENT_SESSION|CLAUDECODE|CODEX_SANDBOX)=")
                set_property(TEST "${t}" DIRECTORY "${d}" APPEND PROPERTY ENVIRONMENT_MODIFICATION
                             "MIDIGENESIS_AGENT_SESSION=unset:" "CLAUDECODE=unset:" "CODEX_SANDBOX=unset:")
            endif()
            mg_gate_scope("${t}" scope)
            if(scope STREQUAL "unlisted")
                message(SEND_ERROR "tiers: ${t}: a governance or docs test on no list of tests/gate_scope.cmake; add it to "
                                   "MG_GATE_GOVERNANCE or MG_GATE_DOCS (a product guard, in the gate) or to the registered-run or full list")
            elseif(scope)
                set_property(TEST "${t}" DIRECTORY "${d}" APPEND PROPERTY LABELS ${scope})
                # The registered-run suite is opt-in. Validate the shared preflight
                # before running the downstream statistics, reporting and transcript cases.
                if(scope STREQUAL "registered_run" AND TARGET mg_evidence)
                    if(t STREQUAL "evidence.run_preflight_selftest")
                        set_property(TEST "${t}" DIRECTORY "${d}" APPEND PROPERTY FIXTURES_SETUP mg_preflight)
                    else()
                        set_property(TEST "${t}" DIRECTORY "${d}" APPEND PROPERTY FIXTURES_REQUIRED mg_preflight)
                    endif()
                endif()
            endif()
            set(primary "")
            foreach(p tier_gate tier_extended tier_release)
                if(p IN_LIST labels)
                    list(APPEND primary ${p})
                endif()
            endforeach()
            set(tier "")
            if(t IN_LIST entries)
                get_property(tier GLOBAL PROPERTY "MG_TIER_ENTRY_${t}")
            else()
                _mg_tiers_family_of("${t}" families family)
                if(family)
                    get_property(tier GLOBAL PROPERTY "MG_TIER_FAMILY_${family}")
                    list(APPEND families_used "${family}")
                endif()
            endif()
            if(primary)
                # already tiered (an mg_tier_unavailable check); an entry must not add a second primary tier
                if(tier)
                    message(SEND_ERROR "tiers: ${t}: in two primary tiers (${primary} and an entry for ${tier})")
                endif()
                continue()
            endif()
            set(add "")
            if(tier STREQUAL "extended")
                set(add tier_extended)
            elseif(tier STREQUAL "release")
                set(add tier_release)
            elseif(tier STREQUAL "fast" OR t MATCHES "^(governance|docs|build)[.]")
                set(add tier_gate tier_fast)
            else()
                set(add tier_gate)
            endif()
            set_property(TEST "${t}" DIRECTORY "${d}" APPEND PROPERTY LABELS ${add})
        endforeach()
    endforeach()
    foreach(e IN LISTS entries)
        if(NOT e IN_LIST seen AND NOT e IN_LIST conditional)
            message(SEND_ERROR "tiers: ${e}: entry names a test that is not registered (mark it CONDITIONAL if it "
                               "exists only in some configurations)")
        endif()
    endforeach()
    _mg_tiers_list(MG_TIER_CONDITIONAL_FAMILIES conditional_families)
    foreach(f IN LISTS families)
        if(NOT f IN_LIST families_used AND NOT f IN_LIST conditional_families)
            message(SEND_ERROR "tiers: family ${f}: names no registered test")
        endif()
    endforeach()
    _mg_tiers_list(MG_TIER_UNAVAILABLE unavailable)
    set(text "")
    foreach(u IN LISTS unavailable)
        string(APPEND text "${u}\n")
    endforeach()
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/tiers")
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/tiers/unavailable.txt" CONTENT "${text}" @ONLY)
    # MG-1163: every entry as `test<TAB>tier<TAB>disposition` (`-` when none), read by `mg_repo_check test-audit --tiers`
    set(entries_text "test\ttier\tdisposition\n")
    foreach(e IN LISTS entries)
        get_property(etier GLOBAL PROPERTY "MG_TIER_ENTRY_${e}")
        get_property(edisp GLOBAL PROPERTY "MG_TIER_DISPOSITION_${e}")
        if("${edisp}" STREQUAL "")
            set(edisp "-")
        endif()
        string(APPEND entries_text "${e}\t${etier}\t${edisp}\n")
    endforeach()
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/tiers/entries.tsv" CONTENT "${entries_text}" @ONLY)
endfunction()

# Tier map (entries filled by the refactor owner decision 15 audit; at delivery every test was in tier_gate).
#
# Extended tier (owner, PM session 2026-12-10 18:22 EST, "Pull it forward (Rec.)"; amendments/001.md of MG-1014 and
# MG-1087): the historical old-versus-new comparisons of the Paper v2 plan experiments and the platform plan Python-to-C++ moves.
# They leave the default test presets and the gate's default steps and run on demand (`ctest --preset
# windows-msvc-tier-extended` or `windows-msvc-ninja-tier-extended`, or the gate option `-DGATE_EXTENDED=ON`), and must
# run with a logged result before T6 on the X06 candidate, before the 400 study's H2 hash, before the RP-222
# reproduction and before the rc.2 tag.
# CONDITIONAL: the families are absent from builds that do not register them (governance.r8_extended_tier checks the
# membership on the full build).
mg_tier_family(research.r6_e TIER extended DISPOSITION "MG-1014 amendments/001.md (owner 2026-12-10 18:22 EST)"
               CONDITIONAL)
mg_tier_family(research.r7_equiv_ TIER extended DISPOSITION "MG-1014 amendments/001.md (owner 2026-12-10 18:22 EST)"
               CONDITIONAL)
# DISPOSITION names the refactor owner decision 15 audit row (tests/test-audit.tsv, MG-1163 FR-005); the reason is MG-1014 amendments/001.md
# (owner 2026-12-10 18:22 EST).
mg_tier_entry(research.r7_runner_slim TIER extended DISPOSITION AUDIT-01817 CONDITIONAL)
# MG-1199: the leak check of research.r6_e51 (extended-tier above) runs in the same tier; the default
# governance.temp_leak no longer re-runs it (refactor owner decision 15 row in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence).
# Audit row AUDIT-02380 (MG-1163 FR-005): MG-1199, research.r6_e51 is extended-tier since MG-1014/1087.
mg_tier_entry(governance.temp_leak_extended TIER extended DISPOSITION AUDIT-02380 CONDITIONAL)

get_property(_mg_tiers_deferred GLOBAL PROPERTY MG_TIERS_DEFERRED)
if(NOT _mg_tiers_deferred)
    set_property(GLOBAL PROPERTY MG_TIERS_DEFERRED TRUE)
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg_tiers_apply)
endif()
unset(_mg_tiers_deferred)
