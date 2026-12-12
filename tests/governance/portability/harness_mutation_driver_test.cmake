# MG-966 (platform and tooling HA) governance.r7_harness_mutation_driver (cmake -P; equivalence-checklist.md section 6, T2).
# Runs every mode of tests/harness/mutation_driver.cmake on the planted inputs under tests/harness/planted/mutation/:
#   run           agree.cases passes with one log line per case; mismatch.cases (new passes while old fails) and
#                 notrun.cases (old side cannot start) fail without the OK line
#   map-lint      map_good.md passes; a missing row, an unknown new id and a group without an inverted case fail
#   props-compare equal snapshots and an allowed added name pass; a changed RUN_SERIAL and a missing name fail
# Prints `r7_harness_mutation_driver: OK` only when every expectation held.
# Usage: cmake -DROOT=<repo root> -DWORK=<scratch dir> -P tests/governance/portability/harness_mutation_driver_test.cmake
cmake_minimum_required(VERSION 3.25)
if(NOT ROOT OR NOT WORK)
    message(FATAL_ERROR "r7_harness_mutation_driver: pass -DROOT=<repo root> -DWORK=<scratch dir>")
endif()
get_filename_component(ROOT "${ROOT}" ABSOLUTE)
set(DRIVER "${ROOT}/tests/harness/mutation_driver.cmake")
set(P "${ROOT}/tests/harness/planted/mutation")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)

# expect(<label> <pass|fail> <regex the output must match> [<regex it must not match>] -- <driver -D args>...)
function(expect label want must)
    cmake_parse_arguments(PARSE_ARGV 3 E "" "NOT" "ARGS")
    execute_process(COMMAND "${CMAKE_COMMAND}" ${E_ARGS} -P "${DRIVER}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _o
                    ERROR_VARIABLE _e TIMEOUT 110)
    set(_out "${_o}${_e}")
    set(_ok TRUE)
    if(want STREQUAL "pass" AND NOT _rc EQUAL 0)
        set(_ok FALSE)
    endif()
    if(want STREQUAL "fail" AND _rc EQUAL 0)
        set(_ok FALSE)
    endif()
    if(NOT _out MATCHES "${must}")
        set(_ok FALSE)
    endif()
    if(E_NOT AND _out MATCHES "${E_NOT}")
        set(_ok FALSE)
    endif()
    if(_ok)
        message("ok ${label}")
    else()
        message("FAIL ${label}: rc=${_rc} expected ${want}, output:\n${_out}")
        math(EXPR _f "${_failures} + 1")
        set(_failures ${_f} PARENT_SCOPE)
    endif()
endfunction()

# ---- run
expect(run-agree pass "mutation run: OK cases=5" NOT "FAILED"
       ARGS -DMODE=run -DCASES=${P}/agree.cases -DLOG=${WORK}/agree.log -DWORK=${WORK}/agree -DSRC=${ROOT} -DTIMEOUT=60)
if(EXISTS "${WORK}/agree.log")
    file(STRINGS "${WORK}/agree.log" _log)
    set(_want_log
        "case base-1 kind=baseline old=pass new=pass agree=yes"
        "case base-2 kind=baseline old=pass new=pass agree=yes"
        "case value-inv-1 kind=mutation old=fail new=fail agree=yes"
        "case presence-inv-1 kind=mutation old=fail new=fail agree=yes"
        "case willfail-1 kind=mutation old=fail new=fail agree=yes"
        "mutation run: OK cases=5")
    if(NOT "${_log}" STREQUAL "${_want_log}")
        message("FAIL run-agree-log: log is\n${_log}")
        math(EXPR _failures "${_failures} + 1")
    else()
        message("ok run-agree-log (one line per case with both verdicts)")
    endif()
else()
    message("FAIL run-agree-log: no log written")
    math(EXPR _failures "${_failures} + 1")
endif()
expect(run-mismatch fail "case value-inv-1 kind=mutation old=fail new=pass agree=no" NOT "mutation run: OK"
       ARGS -DMODE=run -DCASES=${P}/mismatch.cases -DLOG=${WORK}/mismatch.log -DWORK=${WORK}/mismatch -DSRC=${ROOT} -DTIMEOUT=60)
expect(run-notrun fail "case value-inv-1 kind=mutation old=not_run new=fail agree=no" NOT "mutation run: OK"
       ARGS -DMODE=run -DCASES=${P}/notrun.cases -DLOG=${WORK}/notrun.log -DWORK=${WORK}/notrun -DSRC=${ROOT} -DTIMEOUT=60)

# ---- map-lint
expect(map-good pass "assertion map: OK rows=2 declared=2"
       ARGS -DMODE=map-lint -DMAP=${P}/map_good.md -DSRC=${ROOT} -DCASES=${P}/agree.cases)
expect(map-missing-row fail "ERROR 2 rows for 3 declared old assertions" NOT "assertion map: OK"
       ARGS -DMODE=map-lint -DMAP=${P}/map_missing_row.md -DSRC=${ROOT})
expect(map-unknown-id fail "ERROR row 2 \\(old line 6\\): new id TINY-404 not found" NOT "assertion map: OK"
       ARGS -DMODE=map-lint -DMAP=${P}/map_unknown_id.md -DSRC=${ROOT})
expect(map-no-inverted-case fail "ERROR group orphan: no inverted-condition case" NOT "assertion map: OK"
       ARGS -DMODE=map-lint -DMAP=${P}/map_no_inv.md -DSRC=${ROOT} -DCASES=${P}/agree.cases)

# ---- props-compare
expect(props-equal pass "properties: OK tests=2"
       ARGS -DMODE=props-compare -DBEFORE=${P}/snap_before.txt -DAFTER=${P}/snap_before.txt)
expect(props-changed fail "DIFF gov.beta RUN_SERIAL: ON -> OFF" NOT "properties: OK"
       ARGS -DMODE=props-compare -DBEFORE=${P}/snap_before.txt -DAFTER=${P}/snap_changed.txt)
expect(props-missing fail "MISSING gov.beta" NOT "properties: OK"
       ARGS -DMODE=props-compare -DBEFORE=${P}/snap_before.txt -DAFTER=${P}/snap_missing.txt)
expect(props-added pass "properties: OK tests=2"
       ARGS -DMODE=props-compare -DBEFORE=${P}/snap_before.txt -DAFTER=${P}/snap_added.txt -DADDED=gov.gamma)
expect(props-extra-unlisted fail "EXTRA gov.gamma" NOT "properties: OK"
       ARGS -DMODE=props-compare -DBEFORE=${P}/snap_before.txt -DAFTER=${P}/snap_added.txt)

if(_failures GREATER 0)
    message("r7_harness_mutation_driver: FAILED ${_failures}")
    message(FATAL_ERROR "r7_harness_mutation_driver: ${_failures} expectation(s) not met")
endif()
message("r7_harness_mutation_driver: OK")
