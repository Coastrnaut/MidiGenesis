# MG-1014 (Round 8 F27-D / F26): test tier labels, refusals and the membership reconciliation
# (specs/1014-mg-1014-test-tiers/contracts/tiers.md, build.tiers).
#   cmake -DSOURCE=<repo> -DWORK=<dir> [-DMAKE_PROGRAM=<ninja>] [-DBUILD_DIR=<build under test> -DCONFIG=<cfg>]
#         [-DPART=labels|t1-t6|t7-t13|real] -P tiers_test.cmake
# PART runs one part, so the parts run side by side as tests of their own (build.tiers_labels, build.tiers_t1_t6,
# build.tiers_t7_t13, build.tiers_real), each with its own WORK: labels = clean + family, t1-t6 = T1..T6, t7-t13 =
# T7..T13, real = the reconciliation of the real build (BUILD_DIR). Without PART every part runs, one after the other.
# Planted projects (LANGUAGES NONE, so no compiler is needed) include ${SOURCE}/tests/tiers.cmake:
#   clean  unlisted test -> tier_gate; governance./docs./build. names -> tier_gate + tier_fast; an existing label is
#          kept; a CONDITIONAL entry for an absent test is skipped; the reconciliation passes (gate == all). The
#          scope labels (tests/gate_scope.cmake): a run check gets registered_run, a
#          listed full name and an evidence. name get full, a listed gate name gets neither.
#   T1..T6 configure refusals: extended entry without DISPOSITION, unregistered entry, duplicate entry, test in two
#          primary tiers, label `paid`, mg_tier_unavailable without FOLLOWUP. Each must stop configure with `tiers:`
#          and the test name.
#   T7     a test whose command names real_validation fails cmake/tier_manifest.cmake.
#   T8, T9 a test whose executable is mg_real_run(.exe) fails cmake/tier_manifest.cmake (MG-1081, paid program).
#   family a prefix family moves its tests to tier_extended, an entry wins, a CONDITIONAL family may match nothing;
#          T10 a family without DISPOSITION and T11 a non-CONDITIONAL family that names no test are refused.
#   T12, T13 a governance.* or docs.* name on no list of tests/gate_scope.cmake is refused at configure, also one that
#          starts like a listed family (governance.r6_bundle_new_check).
# With BUILD_DIR: the reconciliation on the real build must print `tiers: OK` with release=0 and gate + extended == all
# (the extended tier holds the historical comparisons since MG-1014 amendments/001.md, owner 2026-12-10 18:22 EST).
# Everything is written under WORK. Prints `tiers_test: OK` last.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "tiers_test: ${v} is required")
    endif()
endforeach()
if(NOT PART)
    set(PART all)
endif()
if(NOT PART MATCHES "^(all|labels|t1-t6|t7-t13|real)$")
    message(FATAL_ERROR "tiers_test: PART must be labels, t1-t6, t7-t13 or real (got ${PART})")
endif()
# _tt_part(<part> <out var>): TRUE when this run holds <part>
function(_tt_part part out_var)
    if(PART STREQUAL "all" OR PART STREQUAL part)
        set(${out_var} TRUE PARENT_SCOPE)
    else()
        set(${out_var} FALSE PARENT_SCOPE)
    endif()
endfunction()
_tt_part(labels run_labels)
_tt_part(t1-t6 run_t1_t6)
_tt_part(t7-t13 run_t7_t13)
_tt_part(real run_real)
file(TO_CMAKE_PATH "${SOURCE}" SOURCE)
file(TO_CMAKE_PATH "${WORK}" WORK)
# MAKE_PROGRAM selects Ninja only when it is a ninja program: under a Visual Studio build CMAKE_MAKE_PROGRAM is
# MSBuild.exe, and `-G Ninja` with MSBuild failed the probe, so every Visual Studio gate skipped this test.
# Any other host uses CMake's default generator; planted ctest runs pass `-C Debug` (tests are configure-only, and a
# multi-config generator lists them only for a named configuration; a single-config one ignores it).
set(gen_args "")
if(MAKE_PROGRAM AND EXISTS "${MAKE_PROGRAM}")
    get_filename_component(_mp_name "${MAKE_PROGRAM}" NAME_WE)
    string(TOLOWER "${_mp_name}" _mp_name)
    if(_mp_name STREQUAL "ninja")
        set(gen_args -G Ninja "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
    endif()
endif()
set(planted_cfg -C Debug)
file(REMOVE_RECURSE "${WORK}")
set(fails 0)
# No compiler is needed (planted projects are LANGUAGES NONE, so -DCXX/-DGENERATOR are not used); a host where no
# generator can configure one is SKIPPED, never a pass.
file(MAKE_DIRECTORY "${WORK}/probe")
file(WRITE "${WORK}/probe/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(probe LANGUAGES NONE)
")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${WORK}/probe" -B "${WORK}/probe/build" ${gen_args}
                RESULT_VARIABLE _probe_rc OUTPUT_QUIET ERROR_QUIET)
if(NOT _probe_rc EQUAL 0)
    message("SKIPPED: no CMake generator can configure a planted project on this host")
    return()
endif()

# _tt_project(<label> <body>): writes and configures a planted project; sets tt_rc and tt_out in the caller.
# A function, not a macro: a macro would expand ${CMAKE_COMMAND} in the body a second time.
function(_tt_project label body)
    set(_d "${WORK}/${label}")
    file(MAKE_DIRECTORY "${_d}/src")
    file(WRITE "${_d}/src/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(planted_tiers_${label} LANGUAGES NONE)
enable_testing()
include(\"${SOURCE}/tests/tiers.cmake\")
${body}
")
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${_d}/src" -B "${_d}/build" ${gen_args}
                    RESULT_VARIABLE rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    set(tt_rc "${rc}" PARENT_SCOPE)
    set(tt_out "${_o}${_e}" PARENT_SCOPE)
endfunction()

macro(_tt_fail text)
    message("tiers_test: FAIL ${text}")
    math(EXPR fails "${fails} + 1")
endmacro()

# _tt_labels(<build dir> <out var>): "name=label1,label2;..." from ctest --show-only=json-v1
function(_tt_labels bdir out_var)
    execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" ${planted_cfg} --show-only=json-v1 WORKING_DIRECTORY "${bdir}"
                    OUTPUT_VARIABLE j RESULT_VARIABLE rc)
    set(res "")
    string(JSON n LENGTH "${j}" tests)
    if(n GREATER 0)
        math(EXPR last "${n} - 1")
        foreach(i RANGE ${last})
            string(JSON name GET "${j}" tests ${i} name)
            set(labels "")
            string(JSON np ERROR_VARIABLE e LENGTH "${j}" tests ${i} properties)
            if(NOT e AND np GREATER 0)
                math(EXPR plast "${np} - 1")
                foreach(p RANGE ${plast})
                    string(JSON pn GET "${j}" tests ${i} properties ${p} name)
                    if(pn STREQUAL "LABELS")
                        string(JSON nl LENGTH "${j}" tests ${i} properties ${p} value)
                        math(EXPR llast "${nl} - 1")
                        foreach(l RANGE ${llast})
                            string(JSON lv GET "${j}" tests ${i} properties ${p} value ${l})
                            list(APPEND labels "${lv}")
                        endforeach()
                    endif()
                endforeach()
            endif()
            list(SORT labels)
            string(REPLACE ";" "," labels "${labels}")
            list(APPEND res "${name}=${labels}")
        endforeach()
    endif()
    set(${out_var} "${res}" PARENT_SCOPE)
endfunction()

if(run_labels)
# clean planted project
_tt_project(clean "add_test(NAME core.plain COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME governance.qt_free_core COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME docs.check COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME governance.ledger_batch COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME governance.r6_bundle_verify COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME build.check COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME evidence.labelled COMMAND \${CMAKE_COMMAND} -E true)
set_tests_properties(evidence.labelled PROPERTIES LABELS evidence)
add_subdirectory(sub)
mg_tier_entry(qt.only_here TIER fast CONDITIONAL)")
file(MAKE_DIRECTORY "${WORK}/clean/src/sub")
file(WRITE "${WORK}/clean/src/sub/CMakeLists.txt" "add_test(NAME sub.late COMMAND \${CMAKE_COMMAND} -E true)\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${WORK}/clean/src" -B "${WORK}/clean/build" ${gen_args}
                RESULT_VARIABLE tt_rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
if(NOT tt_rc EQUAL 0)
    _tt_fail("clean planted project did not configure (${tt_rc}): ${_o}${_e}")
else()
    _tt_labels("${WORK}/clean/build" got)
    # Owner decision 96: governance and docs names come from the lists of tests/gate_scope.cmake (gate, registered_run, full).
    set(want "build.check=tier_fast,tier_gate" "core.plain=tier_gate" "docs.check=tier_fast,tier_gate"
             "evidence.labelled=evidence,full,tier_gate" "governance.ledger_batch=full,tier_fast,tier_gate"
             "governance.qt_free_core=tier_fast,tier_gate" "governance.r6_bundle_verify=registered_run,tier_fast,tier_gate"
             "sub.late=tier_gate")
    list(SORT got)
    if(NOT "${got}" STREQUAL "${want}")
        _tt_fail("clean labels [${got}], expected [${want}]")
    else()
        message("tiers_test: clean labels ok (8 tests, unlisted and late tests in tier_gate, fast subset, existing label kept, gate scope labels registered_run and full)")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${WORK}/clean/build" -DCONFIG=Debug "-DOUT=${WORK}/clean/manifests"
                            -P "${SOURCE}/cmake/tier_manifest.cmake"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    if(NOT rc EQUAL 0 OR NOT "${o}${e}" MATCHES "tiers: OK gate=8 fast=5 extended=0 release=0 all=8")
        _tt_fail("clean reconciliation (${rc}): ${o}${e}")
    else()
        message("tiers_test: clean reconciliation ok")
    endif()
endif()

# family planted project (MG-1014 amendments/001.md): a name-prefix family moves its tests to the extended tier, an
# mg_tier_entry for one of them wins, other names stay in tier_gate, a CONDITIONAL family with no member is accepted.
_tt_project(family "add_test(NAME hist.a1 COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME hist.a2 COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME hist.b COMMAND \${CMAKE_COMMAND} -E true)
mg_tier_family(hist.a TIER extended DISPOSITION R8-AUDIT-4)
mg_tier_entry(hist.a2 TIER release DISPOSITION R8-AUDIT-5)
mg_tier_family(absent.here TIER extended DISPOSITION R8-AUDIT-6 CONDITIONAL)")
if(NOT tt_rc EQUAL 0)
    _tt_fail("family planted project did not configure (${tt_rc}): ${tt_out}")
else()
    _tt_labels("${WORK}/family/build" got)
    list(SORT got)
    set(want "hist.a1=tier_extended" "hist.a2=tier_release" "hist.b=tier_gate")
    if(NOT "${got}" STREQUAL "${want}")
        _tt_fail("family labels [${got}], expected [${want}]")
    else()
        message("tiers_test: family labels ok (prefix family to extended, entry wins, others in tier_gate)")
    endif()
endif()
endif()  # run_labels

# configure refusals: label @@ body @@ text that must appear
set(cases
    "T1@@add_test(NAME hist.parity COMMAND \${CMAKE_COMMAND} -E true)\nmg_tier_entry(hist.parity TIER extended)@@tiers:.*hist[.]parity.*DISPOSITION"
    "T2@@mg_tier_entry(gone.test TIER fast)@@tiers:.*gone[.]test.*not registered"
    "T3@@add_test(NAME dup.test COMMAND \${CMAKE_COMMAND} -E true)\nmg_tier_entry(dup.test TIER fast)\nmg_tier_entry(dup.test TIER fast)@@tiers:.*dup[.]test.*duplicate"
    "T4@@add_test(NAME two.tiers COMMAND \${CMAKE_COMMAND} -E true)\nmg_tier_entry(two.tiers TIER extended DISPOSITION R8-AUDIT-1)\nmg_tier_entry(two.tiers TIER release DISPOSITION R8-AUDIT-2)@@tiers:.*two[.]tiers.*(duplicate|two primary)"
    "T5@@add_test(NAME spend.run COMMAND \${CMAKE_COMMAND} -E true)\nset_tests_properties(spend.run PROPERTIES LABELS paid)@@tiers:.*spend[.]run.*paid"
    "T6@@mg_tier_unavailable(sanitizer.asan REASON \"no runtime\")@@tiers:.*sanitizer[.]asan.*FOLLOWUP"
    "T10@@add_test(NAME hist.c1 COMMAND \${CMAKE_COMMAND} -E true)\nmg_tier_family(hist.c TIER extended)@@tiers: family hist[.]c.*DISPOSITION"
    "T11@@mg_tier_family(gone.family TIER extended DISPOSITION R8-AUDIT-3)@@tiers: family gone[.]family.*no registered test"
    "T12@@add_test(NAME governance.r6_bundle_new_check COMMAND \${CMAKE_COMMAND} -E true)@@tiers: governance[.]r6_bundle_new_check: a governance or docs test on no list"
    "T13@@add_test(NAME docs.new_page COMMAND \${CMAKE_COMMAND} -E true)@@tiers: docs[.]new_page: a governance or docs test on no list")
foreach(c IN LISTS cases)
    string(FIND "${c}" "@@" p1)
    string(SUBSTRING "${c}" 0 ${p1} label)
    math(EXPR s1 "${p1} + 2")
    string(SUBSTRING "${c}" ${s1} -1 rest)
    string(FIND "${rest}" "@@" p2)
    string(SUBSTRING "${rest}" 0 ${p2} body)
    math(EXPR s2 "${p2} + 2")
    string(SUBSTRING "${rest}" ${s2} -1 want)
    string(REPLACE "\\n" "\n" body "${body}")
    if(label MATCHES "^T[1-6]$")
        set(_in ${run_t1_t6})
    else()
        set(_in ${run_t7_t13})
    endif()
    if(NOT _in)
        continue()
    endif()
    _tt_project(${label} "${body}")
    if(tt_rc EQUAL 0)
        _tt_fail("${label}: configure accepted the planted entry")
    elseif(NOT tt_out MATCHES "${want}")
        _tt_fail("${label}: refused without the expected message (${want}): ${tt_out}")
    else()
        message("tiers_test: ${label} refused")
    endif()
endforeach()

if(run_t7_t13)
# T7 paid command refused by the reconciliation
_tt_project(T7 "add_test(NAME cli.spend COMMAND \${CMAKE_COMMAND} -E echo real_validation)")
if(NOT tt_rc EQUAL 0)
    _tt_fail("T7: planted project did not configure: ${tt_out}")
else()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${WORK}/T7/build" -DCONFIG=Debug "-DOUT=${WORK}/T7/manifests"
                            -P "${SOURCE}/cmake/tier_manifest.cmake"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    if(rc EQUAL 0 OR NOT "${o}${e}" MATCHES "tiers: FAIL.*cli[.]spend.*real_validation")
        _tt_fail("T7: the paid command was not refused (${rc}): ${o}${e}")
    else()
        message("tiers_test: T7 refused")
    endif()
endif()

# T8/T9 (MG-1081) the paid-run client as a test's executable is refused by the reconciliation (paid program), with
# and without the .exe suffix; the executable is never started (the planted projects only configure and list).
foreach(_t8 "T8;mg_real_run.exe" "T9;mg_real_run")
    list(GET _t8 0 label)
    list(GET _t8 1 exe)
    # ctest lists a command only when its executable exists: a stand-in file (a copy of cmake, never started).
    file(MAKE_DIRECTORY "${WORK}/${label}-bin")
    file(COPY_FILE "${CMAKE_COMMAND}" "${WORK}/${label}-bin/${exe}")
    _tt_project(${label} "add_test(NAME cli.paid COMMAND \"${WORK}/${label}-bin/${exe}\" spend-total)")
    if(NOT tt_rc EQUAL 0)
        _tt_fail("${label}: planted project did not configure: ${tt_out}")
    else()
        execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${WORK}/${label}/build" -DCONFIG=Debug "-DOUT=${WORK}/${label}/manifests"
                                -P "${SOURCE}/cmake/tier_manifest.cmake"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
        if(rc EQUAL 0 OR NOT "${o}${e}" MATCHES "tiers: FAIL.*cli[.]paid.*paid program")
            _tt_fail("${label}: the paid program was not refused (${rc}): ${o}${e}")
        else()
            message("tiers_test: ${label} refused")
        endif()
    endif()
endforeach()
endif()  # run_t7_t13

# the real build
if(NOT run_real)
    # another part runs it
elseif(BUILD_DIR AND NOT EXISTS "${BUILD_DIR}/CTestTestfile.cmake")
    _tt_fail("BUILD_DIR ${BUILD_DIR} has no CTestTestfile.cmake")
elseif(BUILD_DIR)
    set(cfg_arg "")
    if(CONFIG)
        set(cfg_arg "-DCONFIG=${CONFIG}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${BUILD_DIR}" ${cfg_arg} "-DOUT=${WORK}/real"
                            -P "${SOURCE}/cmake/tier_manifest.cmake"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    if(NOT rc EQUAL 0 OR NOT "${o}${e}" MATCHES
       "tiers: OK gate=([0-9]+) fast=([0-9]+) extended=([0-9]+) release=0 all=([0-9]+)")
        _tt_fail("real build reconciliation (${rc}): ${o}${e}")
    else()
        set(real_gate ${CMAKE_MATCH_1})
        set(real_fast ${CMAKE_MATCH_2})
        set(real_extended ${CMAKE_MATCH_3})
        set(real_all ${CMAKE_MATCH_4})
        math(EXPR real_sum "${real_gate} + ${real_extended}")
        if(NOT real_sum EQUAL real_all)
            _tt_fail("real build: gate ${real_gate} + extended ${real_extended} != all ${real_all}")
        else()
            message("tiers_test: real build ok (gate=${real_gate} + extended=${real_extended} == all=${real_all}, "
                    "fast=${real_fast}, release=0)")
        endif()
    endif()
else()
    message("tiers_test: real build reconciliation not run (no BUILD_DIR)")
endif()

if(fails GREATER 0)
    message(FATAL_ERROR "tiers_test: ${fails} failure(s)")
endif()
file(REMOVE_RECURSE "${WORK}")
message("tiers_test: OK")
