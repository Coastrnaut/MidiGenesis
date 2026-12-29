# Round 7 G5a (MG-926) cli.r7_theory_fixtures (cmake -P, offline): `studio theory fixtures check | check-definitions |
# write-manifest` through both hosts.
#  - check --root <repo> --no-regenerate --self-test: exit 0, outcome pass, no problems; the Qt-free host agrees;
#  - check on a copy of the fixtures with one byte appended to a dev .mid: exit 0, outcome fail, problems include
#    "fixture file changed: dev/<name>";
#  - check-definitions --root <repo> --self-test: exit 0, outcome pass;
#  - a root without the inputs: 3 studio.io.inputs (all three commands); write-manifest without --out: 2 studio.usage.params;
#  - MG-1022: --definitions FILE is required by all three (2 studio.usage.input_missing without it);
#  - MG-5064: write-manifest never replaces the manifest that it reads (2 studio.usage.output_is_input, no file changed);
#    into its own folder with nothing to change it is 0;
#  - no result carries the scratch folder or repository path.
# write-manifest's byte identity is proved in core.r7_theory_fixtures_check (it regenerates the test split).
# Inputs: -DWS=<midigenesis_ws> -DCORE=<midigenesis_studio_core> -DREPO=<source root> -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.25)
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
function(run exe action out_var rc_var)
    execute_process(COMMAND "${exe}" studio theory fixtures ${action} ${ARGN} --json
                    OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    set(${out_var} "${_o}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()
macro(expect_error label action exit code)
    run("${WS}" ${action} _eo _erc ${ARGN})
    string(JSON _ec ERROR_VARIABLE _ee GET "${_eo}" error code)
    if(NOT _erc EQUAL ${exit} OR NOT _ec STREQUAL "${code}")
        fail("${label}: exit ${_erc} code '${_ec}', expected ${exit} ${code}")
    endif()
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/empty")
# MG-1022: the frozen definitions are a research input named explicitly (--definitions), here at their historical place
set(DEFS "${REPO}/docs/lab/engineering/rounds/round6/contracts/theory-definitions.md")

run("${WS}" check _o _rc --root "${REPO}" --definitions "${DEFS}" --no-regenerate --self-test)
string(JSON _res ERROR_VARIABLE _e GET "${_o}" result)
if(NOT _rc EQUAL 0 OR _e)
    fail("check: exit ${_rc} ${_o}")
else()
    string(JSON _outcome GET "${_res}" outcome)
    string(JSON _n GET "${_res}" problem_count)
    if(NOT _outcome STREQUAL "pass" OR NOT _n EQUAL 0)
        fail("check on the committed tree: outcome ${_outcome}, ${_n} problem(s): ${_res}")
    endif()
    string(FIND "${_o}" "${REPO}" _leak)
    if(NOT _leak EQUAL -1)
        fail("the check result carries the repository path")
    endif()
endif()
run("${CORE}" check _oc _rcc --root "${REPO}" --definitions "${DEFS}" --no-regenerate --self-test)
string(JSON _resc ERROR_VARIABLE _e GET "${_oc}" result)
if(NOT _rcc EQUAL 0 OR NOT _resc STREQUAL _res)
    fail("check: the Qt-free host's result differs (exit ${_rcc})")
endif()

# planted: a copy of the fixtures and the definitions with one byte appended to a dev .mid
set(_copy "${WORK}/copy")
file(COPY "${REPO}/tests/r6/theory/fixtures" DESTINATION "${_copy}/tests/r6/theory")
file(COPY "${REPO}/docs/lab/engineering/rounds/round6/contracts/theory-definitions.md"
     DESTINATION "${_copy}/docs/lab/engineering/rounds/round6/contracts")
file(GLOB _mids RELATIVE "${_copy}/tests/r6/theory/fixtures/dev" "${_copy}/tests/r6/theory/fixtures/dev/*.mid")
list(SORT _mids)
list(GET _mids 0 _mid)
file(APPEND "${_copy}/tests/r6/theory/fixtures/dev/${_mid}" "x")
run("${WS}" check _op _rcp --root "${_copy}" --definitions "${_copy}/docs/lab/engineering/rounds/round6/contracts/theory-definitions.md"
    --no-regenerate)
string(JSON _resp ERROR_VARIABLE _e GET "${_op}" result)
string(JSON _outp ERROR_VARIABLE _e2 GET "${_resp}" outcome)
string(FIND "${_op}" "fixture file changed: dev/${_mid}" _hit)
if(NOT _rcp EQUAL 0 OR NOT _outp STREQUAL "fail" OR _hit EQUAL -1)
    fail("planted byte: exit ${_rcp}, outcome '${_outp}', reason present ${_hit}")
else()
    message(STATUS "planted: fixture file changed: dev/${_mid}")
endif()
string(FIND "${_op}" "${WORK}" _leakp)
if(NOT _leakp EQUAL -1)
    fail("the planted check result carries the scratch folder path")
endif()

run("${WS}" check-definitions _od _rcd --root "${REPO}" --definitions "${DEFS}" --self-test)
string(JSON _outd ERROR_VARIABLE _e GET "${_od}" result outcome)
if(NOT _rcd EQUAL 0 OR NOT _outd STREQUAL "pass")
    fail("check-definitions: exit ${_rcd} ${_od}")
endif()

expect_error("check missing inputs" check 3 studio.io.inputs --root "${WORK}/empty" --definitions "${DEFS}" --no-regenerate)
expect_error("check-definitions missing inputs" check-definitions 3 studio.io.inputs --root "${WORK}/empty" --definitions "${DEFS}")
expect_error("write-manifest missing inputs" write-manifest 3 studio.io.inputs --root "${WORK}/empty" --definitions "${DEFS}"
             --out "${WORK}/empty")
expect_error("write-manifest without --out" write-manifest 2 studio.usage.params --root "${REPO}" --definitions "${DEFS}")
# MG-5064: the manifest under --root says the same with one line end more, so it would be replaced; a dev file is changed
# too, which would be written before it
set(_own "${WORK}/own/tests/r6/theory/fixtures")
file(COPY "${REPO}/tests/r6/theory/fixtures" DESTINATION "${WORK}/own/tests/r6/theory")
run("${WS}" write-manifest _om _rcm --root "${WORK}/own" --definitions "${DEFS}" --out "${_own}" --overwrite)
file(SHA256 "${_own}/manifest.json" _same)
file(SHA256 "${REPO}/tests/r6/theory/fixtures/manifest.json" _committed)
if(NOT _rcm EQUAL 0 OR NOT _same STREQUAL _committed)
    fail("write-manifest in place with nothing to change: exit ${_rcm} ${_om}")
endif()
file(APPEND "${_own}/manifest.json" "\n")
file(APPEND "${_own}/dev/${_mid}" "x")
file(SHA256 "${_own}/manifest.json" _manifest)
file(SHA256 "${_own}/dev/${_mid}" _changed)
expect_error("write-manifest over the manifest it reads" write-manifest 2 studio.usage.output_is_input --root "${WORK}/own"
             --definitions "${DEFS}" --out "${_own}" --overwrite)
file(SHA256 "${_own}/manifest.json" _manifest_now)
file(SHA256 "${_own}/dev/${_mid}" _changed_now)
if(NOT _manifest STREQUAL _manifest_now OR NOT _changed STREQUAL _changed_now)
    fail("the refused write-manifest changed a file")
endif()

foreach(_a check check-definitions)
    expect_error("${_a} without --definitions" ${_a} 2 studio.usage.input_missing --root "${REPO}")
endforeach()
expect_error("write-manifest without --definitions" write-manifest 2 studio.usage.input_missing --root "${REPO}" --out "${WORK}/empty")

if(_failures)
    message(FATAL_ERROR "r7_theory_fixtures: ${_failures} failure(s)")
endif()
message(STATUS "r7_theory_fixtures: OK")
