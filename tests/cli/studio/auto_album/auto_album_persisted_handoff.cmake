# MG-2832 cli.auto_album_persisted_handoff (additions to MG-1111): a second command succeeds against the first command's
# exact persisted album and revision. Real studio binary midigenesis_ws, every command its own process (cmake -P,
# offline only, 0 USD):
#  H1 clean-4 `auto album` on a fresh project: album token T1 (result.album.revision).
#  H2 `album duplicates --album T1`, `album check --album-revision T1` and `album export --album-revision T1`: exit 0, all name T1, and the
#     song version of each track in duplicates equals the one export names (4 tracks).
#  H3 a copy of the project folder, made after the run exited: duplicates and check of T1 answer with the same report
#     and check result text.
#  H4 an unknown album token: exit 2.
#  H5 a second `auto album`: token T2 != T1; with no option duplicates names T2; `--album T1` still names T1 with the
#     same report, check result and versions.
# Inputs: -DWS= (midigenesis_ws) -DFIXTURES= (tests/fixtures) -DROOT= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run exe out_var rc_var)
    execute_process(COMMAND "${exe}" ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc WORKING_DIRECTORY "${WORK}")
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()
macro(expect_json env expected what)
    string(JSON _v ERROR_VARIABLE _e GET "${env}" ${ARGN})
    if(NOT _v STREQUAL "${expected}")
        fail("${what}: got '${_v}' want '${expected}' ${_e}")
    endif()
endmacro()
macro(expect_ok env rc what)
    if(NOT "${rc}" STREQUAL "0")
        fail("${what}: exit ${rc}: ${env}")
    endif()
endmacro()

set(_albums "${ROOT}/tests/r6/autonomy/album/albums")
set(_song "${FIXTURES}/r6/main/songs/main-01.mgl")
set(_stop "{\"max_iterations\":2}")
set(_p "${WORK}/p")
run("${WS}" _o _rc import "${_song}" --into "${_p}" --json)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "import: exit ${_rc}: ${_o}")
endif()

# The reads of one album token in project `dir`: sets <prefix>_report (duplicates report text), <prefix>_check (check
# result text) and <prefix>_versions (song versions of the tracks, from duplicates).
macro(read_album dir token prefix what)
    run("${WS}" _d _rc studio album duplicates --project "${dir}" --album "${token}" --json)
    expect_ok("${_d}" "${_rc}" "${what} album duplicates --album")
    expect_json("${_d}" "${token}" "${what} duplicates names the token" result album token)
    string(JSON ${prefix}_report ERROR_VARIABLE _e GET "${_d}" result report)
    set(${prefix}_versions "")
    foreach(_i RANGE 3)
        string(JSON _v ERROR_VARIABLE _e GET "${_d}" result tracks ${_i} song_revision)
        list(APPEND ${prefix}_versions "${_v}")
    endforeach()
    run("${WS}" _c _rc studio album check --project "${dir}" --album-revision "${token}" --json)
    expect_ok("${_c}" "${_rc}" "${what} album check --album-revision")
    expect_json("${_c}" "${token}" "${what} check names the token" result album token)
    string(JSON ${prefix}_check ERROR_VARIABLE _e GET "${_c}" result)
endmacro()

# ---- H1 ----
run("${WS}" a rc studio auto album --project "${_p}" --album-brief "${_albums}/clean-4.json" --provider offline --stop "${_stop}"
    --seed 1 --clock 2026-01-01T00:00:00Z --json)
expect_ok("${a}" "${rc}" "H1 first auto album")
string(JSON _t1 ERROR_VARIABLE _e GET "${a}" result album revision)
if(NOT _t1 MATCHES "^a1-[0-9a-f]+$")
    fail("H1 album token '${_t1}'")
endif()

# ---- H2 ----
read_album("${_p}" "${_t1}" first "H2")
set(_out "${WORK}/export")
file(MAKE_DIRECTORY "${_out}")
run("${WS}" x rc studio album export --project "${_p}" --album-revision "${_t1}" --out "${_out}" --json)
expect_ok("${x}" "${rc}" "H2 album export --album-revision")
expect_json("${x}" "${_t1}" "H2 export names the token" result album token)
foreach(_i RANGE 3)
    list(GET first_versions ${_i} _v)
    if(_v STREQUAL "" OR _v MATCHES "NOTFOUND$")
        fail("H2 duplicates names no version of track ${_i}")
    endif()
    expect_json("${x}" "${_v}" "H2 exported version of track ${_i}" result album track_sources ${_i} song_revision)
endforeach()
if(first_report STREQUAL "" OR first_check STREQUAL "")
    fail("H2 empty report or check result")
endif()

# ---- H3: a copy of the persisted project ----
set(_copy "${WORK}/copy")
file(COPY "${_p}/" DESTINATION "${_copy}")
read_album("${_copy}" "${_t1}" copied "H3")
if(NOT copied_report STREQUAL first_report)
    fail("H3 the copy's duplicates report differs")
endif()
if(NOT copied_check STREQUAL first_check)
    fail("H3 the copy's check result differs")
endif()
if(NOT copied_versions STREQUAL first_versions)
    fail("H3 the copy's versions differ: ${copied_versions} vs ${first_versions}")
endif()

# ---- H4: unknown token ----
run("${WS}" u rc studio album duplicates --project "${_p}" --album a9-0000 --json)
if(NOT rc EQUAL 2)
    fail("H4 unknown album token: exit ${rc}: ${u}")
endif()

# ---- H5: a later run does not move T1 ----
run("${WS}" b rc studio auto album --project "${_p}" --album-brief "${_albums}/clean-4.json" --provider offline --stop "${_stop}"
    --seed 1 --clock 2026-01-01T00:00:00Z --json)
expect_ok("${b}" "${rc}" "H5 second auto album")
string(JSON _t2 ERROR_VARIABLE _e GET "${b}" result album revision)
if(_t2 STREQUAL _t1 OR NOT _t2 MATCHES "^a2-[0-9a-f]+$")
    fail("H5 second album token '${_t2}' (first '${_t1}')")
endif()
run("${WS}" n rc studio album duplicates --project "${_p}" --json)
expect_ok("${n}" "${rc}" "H5 album duplicates with no option")
expect_json("${n}" "${_t2}" "H5 no option reads the newest album" result album token)
read_album("${_p}" "${_t1}" later "H5")
if(NOT later_report STREQUAL first_report)
    fail("H5 T1's duplicates report changed after the second run")
endif()
if(NOT later_check STREQUAL first_check)
    fail("H5 T1's check result changed after the second run")
endif()
if(NOT later_versions STREQUAL first_versions)
    fail("H5 T1's versions changed: ${later_versions} vs ${first_versions}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "auto_album_persisted_handoff: ${_failures} failure(s)")
endif()
message(STATUS "auto_album_persisted_handoff: OK")
