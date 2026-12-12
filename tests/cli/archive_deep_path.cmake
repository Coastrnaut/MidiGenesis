# MG-1282 cli.archive_deep_path: a portable archive export either works or is refused up front with
# ws.archive.path_too_long, never failing midway, whatever the depth of the export folder and the temporary folder
# (cmake -P, offline, 0 USD). On Windows (260-character limit):
#  - short export folder: exports;
#  - deep export folder, short TEMP: exports (staging in TEMP, MG-1139) with the same archive manifest entries as the
#    short export (archive id and creation time aside);
#  - deep export folder and equally deep TEMP: exit 7, error code ws.archive.path_too_long, a message naming the
#    length, the 259 limit and the folder, and no new entry in the export folder or TEMP;
#  - a sweep of depths across the limit (TEMP as deep as the export folder): each run exports or refuses with that
#    code, one depth each side of the boundary included.
# Elsewhere (no path limit) every case exports. Inputs: -DWS= -DSONG= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# A folder below WORK whose absolute path is exactly LENGTH characters (one padded component after PREFIX).
function(deep_dir prefix length out_var)
    set(_base "${WORK}/${prefix}")
    string(LENGTH "${_base}" _have)
    math(EXPR _pad "${length} - ${_have}")
    if(_pad LESS 1)
        message(FATAL_ERROR "WORK is too deep for a ${length}-character folder")
    endif()
    string(REPEAT "d" ${_pad} _tail)
    set(_dir "${_base}${_tail}")
    file(MAKE_DIRECTORY "${_dir}")
    set(${out_var} "${_dir}" PARENT_SCOPE)
endfunction()

# Runs the archive export of the project into OUT with TEMP and TMP set to TEMPDIR; sets <prefix>_rc, _code, _msg.
function(export_archive prefix out tempdir)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "TEMP=${tempdir}" "TMP=${tempdir}" "TMPDIR=${tempdir}"
                            "${WS}" studio export --project "${WORK}/p" --format archive --out "${out}" --json
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(JSON _code ERROR_VARIABLE _e GET "${_out}" error code)
    if(_e)
        set(_code "")
    endif()
    string(JSON _msg ERROR_VARIABLE _e GET "${_out}" error message)
    if(_e)
        set(_msg "${_err}")
    endif()
    set(${prefix}_rc "${_rc}" PARENT_SCOPE)
    set(${prefix}_code "${_code}" PARENT_SCOPE)
    set(${prefix}_msg "${_msg}" PARENT_SCOPE)
endfunction()

# The manifest entries of an archive as "name sha256 bytes" lines (archive id and creation time are per export).
function(archive_entries archive scratch out_var)
    file(REMOVE_RECURSE "${scratch}")
    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${scratch}" PATTERNS mgarchive.json)
    file(READ "${scratch}/mgarchive.json" _json)
    string(JSON _n LENGTH "${_json}" entries)
    set(_lines "")
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            string(JSON _name GET "${_json}" entries ${_i} name)
            string(JSON _sha GET "${_json}" entries ${_i} sha256)
            string(JSON _bytes GET "${_json}" entries ${_i} bytes)
            # The snapshot's backup manifest carries the snapshot time: its name only.
            if(_name STREQUAL "backup/manifest.json")
                list(APPEND _lines "${_name}")
            else()
                list(APPEND _lines "${_name} ${_sha} ${_bytes}")
            endif()
        endforeach()
    endif()
    set(${out_var} "${_lines}" PARENT_SCOPE)
endfunction()

function(entry_count dir out_var)
    file(GLOB _all LIST_DIRECTORIES true "${dir}/*" "${dir}/.*")
    list(LENGTH _all _n)
    set(${out_var} ${_n} PARENT_SCOPE)
endfunction()

execute_process(COMMAND "${WS}" import "${SONG}" --into "${WORK}/p" --json RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "import the fixture song: exit ${_rc} ${_err}")
endif()
file(MAKE_DIRECTORY "${WORK}/t")

# 1. short export folder
file(MAKE_DIRECTORY "${WORK}/o1")
export_archive(short "${WORK}/o1" "${WORK}/t")
if(NOT short_rc EQUAL 0)
    fail("short export: exit ${short_rc} ${short_code} ${short_msg}")
endif()

# Depths: the staging folder needs 1 + 27 (.mgarchive-staging-xxxxxxxx) + 75 (verify/renders/<48>.notes.json) more
# characters, so it fits below a folder of at most 155 characters; 180 forces it into TEMP.
# 2. deep export folder, short TEMP
deep_dir("a" 180 _deepOut)
export_archive(deep "${_deepOut}" "${WORK}/t")
if(NOT deep_rc EQUAL 0)
    fail("deep export folder with a short TEMP: exit ${deep_rc} ${deep_code} ${deep_msg}")
elseif(NOT short_rc EQUAL 0)
else()
    archive_entries("${WORK}/o1/song.mgarchive" "${WORK}/x1" _e1)
    archive_entries("${_deepOut}/song.mgarchive" "${WORK}/x2" _e2)
    if(NOT _e1 STREQUAL _e2)
        fail("the deep export's archive entries differ from the short export's:\n${_e1}\n${_e2}")
    endif()
endif()

# 3. deep export folder and equally deep TEMP
deep_dir("b" 180 _deepOut2)
deep_dir("c" 180 _deepTemp)
export_archive(both "${_deepOut2}" "${_deepTemp}")
entry_count("${_deepOut2}" _outN)
entry_count("${_deepTemp}" _tempN)
if(CMAKE_HOST_WIN32)
    if(NOT both_rc EQUAL 7 OR NOT both_code STREQUAL "ws.archive.path_too_long")
        fail("deep export folder and TEMP: exit ${both_rc} code '${both_code}', want 7 ws.archive.path_too_long (${both_msg})")
    endif()
    if(NOT both_msg MATCHES "[0-9]+ characters" OR NOT both_msg MATCHES "259" OR NOT both_msg MATCHES "folder")
        fail("refusal message does not name the length, the limit and the folder: ${both_msg}")
    endif()
    if(NOT _outN EQUAL 0 OR NOT _tempN EQUAL 0)
        fail("refusal left ${_outN} entries in the export folder and ${_tempN} in TEMP")
    endif()
elseif(NOT both_rc EQUAL 0)
    fail("deep export folder and TEMP (no path limit): exit ${both_rc} ${both_code} ${both_msg}")
endif()

# 4. sweep across the limit, TEMP as deep as the export folder; 155 and 156 are the two sides of the boundary
set(_refused 0)
set(_exported 0)
foreach(_len 140 150 155 156 160 170 190 210 230)
    deep_dir("s${_len}o" ${_len} _o)
    deep_dir("s${_len}t" ${_len} _t)
    export_archive(sw "${_o}" "${_t}")
    if(sw_rc EQUAL 0)
        math(EXPR _exported "${_exported} + 1")
        if(CMAKE_HOST_WIN32 AND _len GREATER 155)
            fail("sweep ${_len}: exported past the staging bound (the check is not conservative)")
        endif()
    elseif(sw_rc EQUAL 7 AND sw_code STREQUAL "ws.archive.path_too_long")
        math(EXPR _refused "${_refused} + 1")
        if(_len LESS 156)
            fail("sweep ${_len}: refused below the bound: ${sw_msg}")
        endif()
    else()
        fail("sweep ${_len}: failed midway: exit ${sw_rc} code '${sw_code}' ${sw_msg}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "archive_deep_path: ${_failures} failure(s)")
endif()
message(STATUS "archive_deep_path: OK (exported ${_exported}, refused ${_refused} in the sweep)")
