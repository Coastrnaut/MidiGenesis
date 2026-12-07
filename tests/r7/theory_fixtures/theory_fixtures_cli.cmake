# Round 7 G5a (MG-924) cli.r7_theory_fixtures_generate (cmake -P, offline): `studio theory fixtures generate` through
# both hosts.
#  - midigenesis_ws generate --split dev: exit 0, outcome generated, 1,605 files under <out>/dev each with the manifest's
#    sha256, set_sha256 equal to the manifest's dev.set_sha256; the Qt-free host gives the same result object;
#  - --definitions <frozen file> gives the same result; a missing definitions file is 3 studio.io.definitions;
#  - a second run into the same folder is 7 studio.output.exists (nothing changed); --overwrite is 0;
#  - --dry-run reports the result with output.written false and writes nothing;
#  - usage: no --split, an unknown split -> 2 studio.usage.params; a missing --out folder -> 3 studio.io.output;
#  - no result carries the scratch folder path.
# Inputs: -DWS=<midigenesis_ws> -DCORE=<midigenesis_studio_core> -DFIXTURES=<tests/r6/theory/fixtures>
#         -DDEFINITIONS=<theory-definitions.md> -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.25)
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
function(run exe out_var rc_var)
    execute_process(COMMAND "${exe}" studio theory fixtures generate ${ARGN} --json
                    OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    set(${out_var} "${_o}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()
macro(expect_error label exit code)
    run("${WS}" _eo _erc ${ARGN})
    string(JSON _ec ERROR_VARIABLE _ee GET "${_eo}" error code)
    if(NOT _erc EQUAL ${exit} OR NOT _ec STREQUAL "${code}")
        fail("${label}: exit ${_erc} code '${_ec}', expected ${exit} ${code}")
    endif()
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/ws" "${WORK}/core" "${WORK}/defs" "${WORK}/dry")
file(READ "${FIXTURES}/manifest.json" _man)
string(JSON _dev_set GET "${_man}" dev set_sha256)

run("${WS}" _o _rc --split dev --out "${WORK}/ws")
string(JSON _res ERROR_VARIABLE _e GET "${_o}" result)
if(NOT _rc EQUAL 0 OR _e)
    fail("ws generate dev: exit ${_rc} ${_o}")
else()
    string(JSON _outcome GET "${_res}" outcome)
    string(JSON _set GET "${_res}" set_sha256)
    string(JSON _n GET "${_res}" files)
    if(NOT _outcome STREQUAL "generated" OR NOT _set STREQUAL _dev_set OR NOT _n EQUAL 1605)
        fail("ws generate dev: outcome ${_outcome}, files ${_n}, set ${_set} (manifest ${_dev_set})")
    endif()
    string(FIND "${_o}" "${WORK}" _leak)
    if(NOT _leak EQUAL -1)
        fail("the result carries the scratch folder path")
    endif()
    # every written file has the manifest's sha256
    string(JSON _files GET "${_man}" dev files)
    string(JSON _count LENGTH "${_files}")
    math(EXPR _last "${_count} - 1")
    set(_bad 0)
    foreach(_i RANGE ${_last})
        string(JSON _p MEMBER "${_files}" ${_i})
        string(JSON _want GET "${_files}" "${_p}")
        if(NOT EXISTS "${WORK}/ws/${_p}")
            math(EXPR _bad "${_bad} + 1")
            continue()
        endif()
        file(SHA256 "${WORK}/ws/${_p}" _got)
        if(NOT _got STREQUAL _want)
            math(EXPR _bad "${_bad} + 1")
        endif()
    endforeach()
    file(GLOB _written "${WORK}/ws/dev/*")
    list(LENGTH _written _nw)
    if(_bad OR NOT _nw EQUAL _count)
        fail("written dev files: ${_bad} differ from the manifest, ${_nw} written, ${_count} listed")
    endif()
    message(STATUS "ws dev: ${_count} files equal the manifest, set ${_set}")
endif()

run("${CORE}" _oc _rcc --split dev --out "${WORK}/core")
string(JSON _resc ERROR_VARIABLE _e GET "${_oc}" result)
if(NOT _rcc EQUAL 0 OR NOT _resc STREQUAL _res)
    fail("the Qt-free host's result differs from midigenesis_ws (exit ${_rcc})")
endif()

run("${WS}" _od _rcd --split dev --out "${WORK}/defs" --definitions "${DEFINITIONS}")
string(JSON _resd ERROR_VARIABLE _e GET "${_od}" result)
if(NOT _rcd EQUAL 0 OR NOT _resd STREQUAL _res)
    fail("--definitions <frozen file> changes the result (exit ${_rcd})")
endif()
expect_error("missing definitions" 3 studio.io.definitions --split dev --out "${WORK}/dry" --definitions "${WORK}/none.md")

expect_error("existing output" 7 studio.output.exists --split dev --out "${WORK}/ws")
run("${WS}" _oo _rco --split dev --out "${WORK}/ws" --overwrite)
if(NOT _rco EQUAL 0)
    fail("--overwrite: exit ${_rco}")
endif()

run("${WS}" _ody _rcdy --split dev --out "${WORK}/dry" --dry-run)
string(JSON _wr ERROR_VARIABLE _e GET "${_ody}" result output written)
if(NOT _rcdy EQUAL 0 OR NOT _wr STREQUAL "OFF" OR EXISTS "${WORK}/dry/dev")
    fail("--dry-run: exit ${_rcdy}, written '${_wr}', or files were written")
endif()

expect_error("no --split" 2 studio.usage.params --out "${WORK}/dry")
expect_error("unknown split" 2 studio.usage.params --split train --out "${WORK}/dry")
expect_error("missing --out folder" 3 studio.io.output --split dev --out "${WORK}/missing")

if(_failures)
    message(FATAL_ERROR "r7_theory_fixtures_generate: ${_failures} failure(s)")
endif()
message(STATUS "r7_theory_fixtures_generate: OK")
