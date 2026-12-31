# MG-2710 backlog.r8_437.ac01 (cmake -P, offline): the cadence options of `studio theory check`.
#  - without options the families equal the MG-757 golden of main-01 and carry no definitions_version (PF-2);
#  - a performed copy of main-06, whose notes give a cadence (notes moved +10, -15, +15 ticks by mg2710_audition_check write-performed) read on
#    version 1 has the realised scope diagnostic_unquantised; version 2 with --preprocessing pre/1 records preprocessing
#    pre/1, no note start left off the grid and the realised subtypes of main-06.mgl (PF-1); version 2 without it reports
#    theory.preprocessing_missing as the cadence family error while the voice family still reports;
#    a copy with one note 35 ticks after a beat stays diagnostic_unquantised and counts 1;
#  - version 2 on the MGL plan is read as a score, with and without --preprocessing (definitions_version 2, no preprocessing);
#  - --audition adds one row per phrase end and changes nothing else;
#  - --voice-separation sep/1 records voice_separation;
#  - options without cad.type and --preprocessing without version 2 are refused with studio.usage.cadence_options, an
#    unknown value by the parameter schema with studio.usage.params (exit 2).
# Inputs: -DWS=<midigenesis_ws> -DRUNNER=<mg_core_tests> -DSONG=<main-01.mgl> -DPLAYED=<main-06.mgl> -DGOLDENS=<goldens dir> -DWORK=<dir>
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/theory_cli_common.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# the realised finding subtypes of a check result, as one ;-list
function(realised_subtypes out_var result)
    set(_l "")
    string(JSON _n ERROR_VARIABLE _e LENGTH "${result}" families cadence realised_notes findings)
    if(NOT _e AND _n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            string(JSON _s GET "${result}" families cadence realised_notes findings ${_i} subtype)
            list(APPEND _l "${_s}")
        endforeach()
    endif()
    set(${out_var} "${_l}" PARENT_SCOPE)
endfunction()

# 1. no option: the golden families, no version field
run_studio(_plain _rc theory check --input "${SONG}" --rules all --json)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "theory check: exit ${_rc}: ${_plain}")
endif()
string(JSON _plainRes GET "${_plain}" result)
string(JSON _plainFam GET "${_plainRes}" families)
file(READ "${GOLDENS}/main-01.check.json" _gold)
string(JSON _same ERROR_VARIABLE _ge EQUAL "${_plainFam}" "${_gold}")
if(_ge OR NOT _same)
    fail("without options the families differ from goldens/main-01.check.json (PF-2)")
endif()
string(JSON _v ERROR_VARIABLE _noV GET "${_plainRes}" families cadence definitions_version)
string(JSON _a ERROR_VARIABLE _noA GET "${_plainRes}" families cadence cadence_audition)
if(NOT _noV OR NOT _noA)
    fail("without options the cadence family carries definitions_version or cadence_audition")
endif()
run_studio(_written _rc theory check --input "${PLAYED}" --rules cad.type --json)
string(JSON _writtenRes ERROR_VARIABLE _e GET "${_written}" result)
realised_subtypes(_scoreSubtypes "${_writtenRes}")
if(_scoreSubtypes STREQUAL "")
    fail("the written song gives no realised cadence, so nothing would be compared")
endif()

# 2. the performed copy
set(_perf "${WORK}/performed.mid")
execute_process(COMMAND "${RUNNER}" mg2710_audition_check write-performed "${PLAYED}" "${_perf}" RESULT_VARIABLE _wr)
if(NOT _wr EQUAL 0 OR NOT EXISTS "${_perf}")
    message(FATAL_ERROR "write-performed exit ${_wr}")
endif()
run_studio(_v1 _rc theory check --input "${_perf}" --rules cad.type --json)
string(JSON _v1Scope ERROR_VARIABLE _e GET "${_v1}" result families cadence realised_notes scope)
if(NOT _rc EQUAL 0 OR NOT _v1Scope STREQUAL "diagnostic_unquantised")
    fail("version 1 on the performed copy: exit ${_rc}, realised scope '${_v1Scope}', expected diagnostic_unquantised")
endif()
run_studio(_v2 _rc theory check --input "${_perf}" --rules cad.type --cadence-definitions 2 --preprocessing pre/1 --json)
string(JSON _v2Res ERROR_VARIABLE _e GET "${_v2}" result)
string(JSON _pre ERROR_VARIABLE _e1 GET "${_v2Res}" families cadence preprocessing)
string(JSON _off ERROR_VARIABLE _e2 GET "${_v2Res}" families cadence off_grid_notes_after_pre1)
string(JSON _ver ERROR_VARIABLE _e3 GET "${_v2Res}" families cadence definitions_version)
if(NOT _rc EQUAL 0 OR NOT _pre STREQUAL "pre/1" OR NOT _off EQUAL 0 OR NOT _ver EQUAL 2)
    fail("version 2 pre/1 on the performed copy: exit ${_rc}, preprocessing '${_pre}', off grid '${_off}', version '${_ver}' (PF-1)")
endif()
string(JSON _v2Scope ERROR_VARIABLE _e GET "${_v2Res}" families cadence realised_notes scope)
if(_v2Scope STREQUAL "diagnostic_unquantised")
    fail("version 2 pre/1 on the performed copy is still diagnostic_unquantised (PF-1)")
endif()
realised_subtypes(_perfSubtypes "${_v2Res}")
if(NOT _perfSubtypes STREQUAL _scoreSubtypes)
    fail("version 2 pre/1 realised subtypes '${_perfSubtypes}' differ from main-06.mgl '${_scoreSubtypes}'")
endif()
execute_process(COMMAND "${RUNNER}" mg2710_audition_check write-late "${PLAYED}" "${WORK}/late.mid" RESULT_VARIABLE _wr)
run_studio(_late _rc theory check --input "${WORK}/late.mid" --rules cad.type --cadence-definitions 2 --preprocessing pre/1 --json)
string(JSON _lateScope ERROR_VARIABLE _e GET "${_late}" result families cadence realised_notes scope)
string(JSON _lateOff ERROR_VARIABLE _e GET "${_late}" result families cadence off_grid_notes_after_pre1)
if(NOT _wr EQUAL 0 OR NOT _rc EQUAL 0 OR NOT _lateScope STREQUAL "diagnostic_unquantised" OR NOT _lateOff EQUAL 1)
    fail("a note 35 ticks after a beat: writer ${_wr}, exit ${_rc}, scope '${_lateScope}', off grid '${_lateOff}', expected diagnostic_unquantised and 1")
endif()
run_studio(_miss _rc theory check --input "${_perf}" --rules all --cadence-definitions 2 --json)
string(JSON _code ERROR_VARIABLE _e GET "${_miss}" result families cadence error code)
string(JSON _voice ERROR_VARIABLE _ve GET "${_miss}" result families voice schema)
if(NOT _code STREQUAL "theory.preprocessing_missing" OR _ve)
    fail("version 2 without pre/1: cadence error '${_code}', voice family ${_ve}")
endif()

# 3. version 2 on the plan is a score
run_studio(_score _rc theory check --input "${SONG}" --rules cad.type --cadence-definitions 2 --json)
string(JSON _sv ERROR_VARIABLE _e GET "${_score}" result families cadence definitions_version)
string(JSON _sp ERROR_VARIABLE _noPre GET "${_score}" result families cadence preprocessing)
if(NOT _rc EQUAL 0 OR NOT _sv EQUAL 2 OR NOT _noPre)
    fail("version 2 on the plan: exit ${_rc}, version '${_sv}', preprocessing present: ${_noPre}")
endif()

run_studio(_snap _rc theory check --input "${SONG}" --rules cad.type --cadence-definitions 2 --preprocessing pre/1 --json)
string(JSON _scoreFam GET "${_score}" result families)
string(JSON _snapFam ERROR_VARIABLE _e GET "${_snap}" result families)
string(JSON _same ERROR_VARIABLE _e EQUAL "${_snapFam}" "${_scoreFam}")
if(NOT _rc EQUAL 0 OR NOT _same)
    fail("--preprocessing pre/1 on the plan is not read as the score it is: exit ${_rc}")
endif()

# the two readings side by side: the family is the plain one plus cadence_audition
run_studio(_aud _rc theory check --input "${SONG}" --rules cad.type --audition --json)
string(JSON _audFam ERROR_VARIABLE _e GET "${_aud}" result families cadence)
string(JSON _schema ERROR_VARIABLE _e GET "${_audFam}" cadence_audition schema)
string(JSON _rows ERROR_VARIABLE _e LENGTH "${_audFam}" cadence_audition rows)
string(JSON _rule ERROR_VARIABLE _e GET "${_audFam}" cadence_audition rows 0 closure_rule)
if(NOT _rc EQUAL 0 OR NOT "${_schema} ${_rule}" STREQUAL "mg.theory.cadence_audition/1 tonic/1" OR NOT _rows GREATER 0)
    fail("--audition: exit ${_rc}, schema '${_schema}', ${_rows} rows, closure rule '${_rule}'")
endif()
string(JSON _rest ERROR_VARIABLE _e REMOVE "${_audFam}" cadence_audition)
string(JSON _plainCad GET "${_plainFam}" cadence)
string(JSON _same ERROR_VARIABLE _e EQUAL "${_rest}" "${_plainCad}")
if(NOT _same)
    fail("--audition changes the cadence family beside cadence_audition")
endif()

# 4. sep/1
run_studio(_sep _rc theory check --input "${SONG}" --rules cad.type --voice-separation sep/1 --json)
string(JSON _vs ERROR_VARIABLE _e GET "${_sep}" result families cadence realised_notes voice_separation)
if(NOT _rc EQUAL 0 OR NOT _vs STREQUAL "sep/1")
    fail("--voice-separation sep/1: exit ${_rc}, voice_separation '${_vs}'")
endif()

# every new option at once, twice: the same bytes (US1 scenario 6)
foreach(_i 1 2)
    run_studio(_again${_i} _rc theory check --input "${_perf}" --rules cad.type --cadence-definitions 2 --preprocessing pre/1
               --voice-separation sep/1 --audition --json)
    string(JSON _res${_i} ERROR_VARIABLE _e GET "${_again${_i}}" result)
    if(NOT _rc EQUAL 0 OR _e)
        fail("every new option, run ${_i}: exit ${_rc}")
    endif()
endforeach()
if(NOT _res1 STREQUAL _res2)
    fail("two runs with every new option give different bytes")
endif()

# 5. refusals
check_error("--preprocessing without version 2" 2 studio.usage.cadence_options theory check --input "${SONG}" --rules cad.type --preprocessing pre/1 --json)
check_error("--audition without cad.type" 2 studio.usage.cadence_options theory check --input "${SONG}" --rules vl.range --audition --json)
check_error("--cadence-definitions 3" 2 studio.usage.params theory check --input "${SONG}" --rules cad.type --cadence-definitions 3 --json)

if(_failures GREATER 0)
    message(FATAL_ERROR "theory_mg2710_cli: ${_failures} failure(s)")
endif()
message(STATUS "theory_mg2710_cli: OK")
