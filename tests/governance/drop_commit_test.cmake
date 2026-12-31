# MG-4111 governance.drop_commit: cmake/drop_commit.cmake on planted drop folders built from copies of this build's
# Qt-free programs.
#   cmake -DMIDIGENESIS=<exe> -DMG_EVIDENCE=<exe> -DSOURCE=<repo> -DWORK=<dir> -P tests/governance/drop_commit_test.cmake
# Cases: a folder named after another commit (exit 1, both programs named); a folder named after the build's own
# commit (exit 0 when the build is clean, exit 1 naming the changed tree or the unknown commit otherwise); a folder
# without a commit in its name (exit 3); a drop whose bin/ is empty (exit 3).
cmake_minimum_required(VERSION 3.29)

set(_fails "")
macro(dct_fail msg)
    list(APPEND _fails "${msg}")
endmacro()

# Runs the check on <folder>; sets _rc and _out.
function(dct_run folder)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DDROP=${folder}" -P "${SOURCE}/cmake/drop_commit.cmake"
                    RESULT_VARIABLE _r OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 300)
    set(_rc "${_r}" PARENT_SCOPE)
    set(_out "${_o}${_e}" PARENT_SCOPE)
endfunction()

# Makes <folder>/bin with copies of both programs.
function(dct_plant folder)
    file(REMOVE_RECURSE "${folder}")
    file(MAKE_DIRECTORY "${folder}/bin")
    foreach(_exe IN ITEMS "${MIDIGENESIS}" "${MG_EVIDENCE}")
        file(COPY "${_exe}" DESTINATION "${folder}/bin")
    endforeach()
endfunction()

foreach(_v IN ITEMS MIDIGENESIS MG_EVIDENCE SOURCE WORK)
    if("${${_v}}" STREQUAL "")
        message(FATAL_ERROR "drop_commit_test: -D${_v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# The build's own commit, as the copied programs will report it.
execute_process(COMMAND "${MIDIGENESIS}" --version --json OUTPUT_VARIABLE _vj RESULT_VARIABLE _vr TIMEOUT 60)
string(JSON _own ERROR_VARIABLE _jerr GET "${_vj}" sourceCommit)
if(NOT _vr EQUAL 0 OR _jerr)
    message(FATAL_ERROR "drop_commit_test: midigenesis --version --json gave no sourceCommit (exit ${_vr})")
endif()

# 1. another commit: both programs are named, exit 1.
dct_plant("${WORK}/build-proto-0000000000")
dct_run("${WORK}/build-proto-0000000000")
if(NOT _rc EQUAL 1 OR NOT _out MATCHES "drop-commit: differs" OR NOT _out MATCHES "midigenesis: names"
   OR NOT _out MATCHES "mg_evidence: names")
    dct_fail("another commit: want exit 1 naming midigenesis and mg_evidence, got ${_rc}: ${_out}")
endif()

# 2. the build's own commit.
if(_own MATCHES "^([0-9a-f]+)(-dirty)?$")
    string(SUBSTRING "${_own}" 0 10 _short)
    dct_plant("${WORK}/build-proto-${_short}")
    dct_run("${WORK}/build-proto-${_short}")
    if(_own MATCHES "-dirty$")
        if(NOT _rc EQUAL 1 OR NOT _out MATCHES "uncommitted changes")
            dct_fail("own commit of a changed tree: want exit 1 naming the changes, got ${_rc}: ${_out}")
        endif()
    elseif(NOT _rc EQUAL 0 OR NOT _out MATCHES "drop-commit: match 2 programs")
        dct_fail("own commit: want exit 0 'match 2 programs', got ${_rc}: ${_out}")
    endif()
else()
    dct_plant("${WORK}/build-proto-0123456789")
    dct_run("${WORK}/build-proto-0123456789")
    if(NOT _rc EQUAL 1 OR NOT _out MATCHES "the commit is unknown")
        dct_fail("unknown commit: want exit 1 naming unknown, got ${_rc}: ${_out}")
    endif()
endif()

# 3. a folder without a commit in its name: refused, exit 3.
dct_plant("${WORK}/drop-without-commit")
dct_run("${WORK}/drop-without-commit")
if(NOT _rc EQUAL 3 OR NOT _out MATCHES "drop-commit: refused")
    dct_fail("folder without a commit: want exit 3, got ${_rc}: ${_out}")
endif()

# 4. an empty bin/: refused, exit 3.
file(REMOVE_RECURSE "${WORK}/build-proto-1111111111")
file(MAKE_DIRECTORY "${WORK}/build-proto-1111111111/bin")
dct_run("${WORK}/build-proto-1111111111")
if(NOT _rc EQUAL 3 OR NOT _out MATCHES "no program of the drop")
    dct_fail("empty bin: want exit 3, got ${_rc}: ${_out}")
endif()

if(_fails)
    string(REPLACE ";" "\n  " _f "${_fails}")
    message(FATAL_ERROR "drop_commit_test: FAIL\n  ${_f}")
endif()
message("drop commit test: OK (4 cases, own commit ${_own})")
