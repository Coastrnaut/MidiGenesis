# MG-722 (R6-139) cli.r6_validity_batch: batch mode of `studio validity metamorphic`.
#  - a 2 x 2 batch (two metrics, two relations, typed in reverse order) gives 4 rows: metrics in registry order, then
#    relations in declared key order;
#  - the same parameters as a request envelope (--request FILE, the form a `studio run --script` line will carry)
#    give byte-identical JSON to the word form;
#  - duplicates in a list run once.
# Inputs: -DWS=<midigenesis_ws> -DWORK=<dir>.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/validity_common.cmake")

run_ws(_w _rc validity metamorphic --metrics melody.stepwise_ratio,harmony.scale_alignment --relation velocity_scale,transpose --cases 10 --seed 11 --json)
if(NOT _rc EQUAL 0)
    fail("batch: exit ${_rc}")
endif()
set(_want "harmony.scale_alignment/transpose;harmony.scale_alignment/velocity_scale;melody.stepwise_ratio/transpose;melody.stepwise_ratio/velocity_scale")
set(_got "")
result_get(_runs "${_w}" runs)
string(JSON _n LENGTH "${_runs}")
if(_n GREATER 0)
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _m GET "${_runs}" ${_i} metric)
        string(JSON _r GET "${_runs}" ${_i} relation)
        list(APPEND _got "${_m}/${_r}")
    endforeach()
endif()
if(NOT _got STREQUAL _want)
    fail("batch order: got '${_got}', expected '${_want}'")
endif()

file(WRITE "${WORK}/request.json" "{\"schema\": \"mg.studio.cli/1\", \"command\": \"validity metamorphic\", \"params\": {\"metrics\": \"melody.stepwise_ratio,harmony.scale_alignment\", \"relation\": \"velocity_scale,transpose\", \"cases\": \"10\"}}")
run_ws(_q _rc --request "${WORK}/request.json" --seed 11 --json)
if(NOT _rc EQUAL 0 OR NOT _q STREQUAL _w)
    fail("request form: exit ${_rc} or JSON differs from the word form")
endif()

run_ws(_d _rc validity metamorphic --metrics melody.stepwise_ratio,melody.stepwise_ratio --relation transpose,transpose --cases 10 --seed 11 --json)
result_get(_druns "${_d}" runs)
string(JSON _dn LENGTH "${_druns}")
if(NOT _dn EQUAL 1)
    fail("duplicates: ${_dn} rows, expected 1")
endif()

finish(r6_validity_batch)
