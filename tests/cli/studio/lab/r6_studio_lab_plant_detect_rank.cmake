# MG-720 (R6-011) cli.r6_studio_lab_plant_detect_rank: `studio lab plant|detect|rank` through midigenesis_ws (cmake -P,
# offline):
#  - plant transpose level 2 (seed 7) on a development song copied in as main-01 twice, in two folders:
#    identical JSON, identical .mgproj and label files, labels {type, track, bar, beat};
#  - detect --detector motif --labels on the planted output finds a match on the labelled track at the labelled bar,
#    identical twice; --detector development prints matches and its threshold, identical twice;
#  - rank a pool of main-01..03 with pareto, composite, chebyshev and sweep, each identical twice, with ranking and
#    missing_objectives;
#  - an unknown transform, detector or ranker and level 9 exit 2; a missing song exits 3; an empty pool exits 5.
# Inputs: -DWS= -DREPO=<source root> -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_lab out_var rc_var)
    execute_process(COMMAND "${WS}" studio lab ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

macro(check_twice out label)
    run_lab(_a _ra ${ARGN})
    run_lab(_b _rb ${ARGN})
    if(NOT _ra EQUAL 0 OR NOT _rb EQUAL 0)
        fail("${label}: exit ${_ra}/${_rb}: ${_a}")
    elseif(NOT _a STREQUAL _b)
        fail("${label}: two runs differ")
    endif()
    set(${out} "${_a}")
endmacro()

macro(expect_exit want label)
    run_lab(_o _rc ${ARGN})
    if(NOT _rc EQUAL ${want})
        fail("${label}: exit ${_rc}, want ${want}: ${_o}")
    endif()
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/a" "${WORK}/b" "${WORK}/pool" "${WORK}/empty")
# Development songs only (research finding 2026-12-08): pop, rock and rnb from tests/fixtures/mgl/genres copied in as
# main-01..03, and plant seed 7 (outside the registered planted-transform seed rule), so no registered plan item 004 song or
# E04 planted unit is evaluated by this route test.
set(_songs "${WORK}/songs")
file(MAKE_DIRECTORY "${_songs}")
file(COPY_FILE "${REPO}/tests/fixtures/mgl/genres/pop.mgl" "${_songs}/main-01.mgl")
file(COPY_FILE "${REPO}/tests/fixtures/mgl/genres/rock.mgl" "${_songs}/main-02.mgl")
file(COPY_FILE "${REPO}/tests/fixtures/mgl/genres/rnb.mgl" "${_songs}/main-03.mgl")

# ---- plant ----
run_lab(_p1 _r1 plant --song "${_songs}/main-01.mgl" --transform transpose --level 2 --seed 7 --out "${WORK}/a/planted.mgproj" --labels-out "${WORK}/a/labels.json")
run_lab(_p2 _r2 plant --song "${_songs}/main-01.mgl" --transform transpose --level 2 --seed 7 --out "${WORK}/b/planted.mgproj" --labels-out "${WORK}/b/labels.json")
if(NOT _r1 EQUAL 0 OR NOT _r2 EQUAL 0)
    fail("plant: exit ${_r1}/${_r2}: ${_p1}")
else()
    if(NOT _p1 STREQUAL _p2)
        fail("plant: two runs differ")
    endif()
    foreach(f planted.mgproj labels.json)
        file(SHA256 "${WORK}/a/${f}" _ha)
        file(SHA256 "${WORK}/b/${f}" _hb)
        if(NOT _ha STREQUAL _hb)
            fail("plant: ${f} differs between runs")
        endif()
    endforeach()
    string(JSON _lt ERROR_VARIABLE _e GET "${_p1}" result labels 0 type)
    string(JSON _ltrack ERROR_VARIABLE _e1 GET "${_p1}" result labels 0 track)
    string(JSON _lbar ERROR_VARIABLE _e2 GET "${_p1}" result labels 0 bar)
    string(JSON _lbeat ERROR_VARIABLE _e3 GET "${_p1}" result labels 0 beat)
    if(NOT _lt STREQUAL "transpose" OR _e1 OR _e2 OR _e3)
        fail("plant: labels {type, track, bar, beat} missing: ${_p1}")
    endif()
endif()

# ---- detect ----
check_twice(_dm "detect motif" detect --song "${WORK}/a/planted.mgproj" --detector motif --labels "${WORK}/a/labels.json")
string(JSON _n ERROR_VARIABLE _e LENGTH "${_dm}" result matches)
set(_found 0)
if(NOT _e AND _n GREATER 0)
    math(EXPR _last "${_n} - 1")
    foreach(i RANGE ${_last})
        string(JSON _mt GET "${_dm}" result matches ${i} track)
        string(JSON _mb GET "${_dm}" result matches ${i} bar)
        string(JSON _ms GET "${_dm}" result matches ${i} source)
        if(_mt STREQUAL "${_ltrack}" AND _mb EQUAL "${_lbar}" AND NOT _ms)
            set(_found 1)
        endif()
    endforeach()
endif()
if(NOT _found)
    fail("detect motif: no match on track ${_ltrack} at bar ${_lbar}: ${_dm}")
endif()
check_twice(_dd "detect development" detect --song "${WORK}/a/planted.mgproj" --detector development --labels "${WORK}/a/labels.json")
string(JSON _th ERROR_VARIABLE _e TYPE "${_dd}" result threshold)
string(JSON _mm ERROR_VARIABLE _e2 TYPE "${_dd}" result matches)
if(NOT _th STREQUAL "OBJECT" OR NOT _mm STREQUAL "ARRAY")
    fail("detect development: matches and threshold missing: ${_dd}")
endif()
string(JSON _sbar ERROR_VARIABLE _e GET "${_p1}" result label source bar)
string(JSON _strack ERROR_VARIABLE _e GET "${_p1}" result label source track)
check_twice(_dw "detect window" detect --song "${_songs}/main-01.mgl" --detector motif --motif-track "${_strack}" --motif-bar ${_sbar} --motif-bars 1)

# ---- rank ----
foreach(s main-01 main-02 main-03)
    file(COPY "${_songs}/${s}.mgl" DESTINATION "${WORK}/pool")
endforeach()
foreach(ranker pareto composite chebyshev sweep)
    check_twice(_rk "rank ${ranker}" rank --pool "${WORK}/pool" --ranker ${ranker})
    string(JSON _ro ERROR_VARIABLE _e TYPE "${_rk}" result ranking)
    string(JSON _mo ERROR_VARIABLE _e2 TYPE "${_rk}" result missing_objectives)
    string(JSON _nc ERROR_VARIABLE _e3 LENGTH "${_rk}" result candidates)
    if(NOT _ro STREQUAL "OBJECT" OR NOT _mo STREQUAL "ARRAY" OR NOT _nc EQUAL 3)
        fail("rank ${ranker}: ranking, missing_objectives or 3 candidates missing: ${_rk}")
    endif()
endforeach()

# ---- usage, io and validation errors ----
expect_exit(2 "unknown transform" plant --song "${_songs}/main-01.mgl" --transform nosuch --level 1 --seed 1)
expect_exit(2 "level 9" plant --song "${_songs}/main-01.mgl" --transform transpose --level 9 --seed 1)
expect_exit(2 "unknown detector" detect --song "${_songs}/main-01.mgl" --detector nosuch --labels "${WORK}/a/labels.json")
expect_exit(2 "unknown ranker" rank --pool "${WORK}/pool" --ranker nosuch)
expect_exit(3 "missing song" plant --song "${WORK}/missing.mgl" --transform transpose --level 1 --seed 1)
expect_exit(5 "empty pool" rank --pool "${WORK}/empty" --ranker pareto)

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.r6_studio_lab_plant_detect_rank: ${_failures} failure(s)")
endif()
message(STATUS "cli.r6_studio_lab_plant_detect_rank: OK")
