# MG-3703 cli.metrics_batch: `studio metrics batch` on committed MIDI fixtures through the Qt-free studio host.
#   B1 every cell equals `midigenesis analyze FILE --all` (and `--melody-track NAME` for the mapped row), every empty cell
#      is explained, failed rows (missing file, unreadable song) keep their place (metrics_batch_check table);
#   B2 a rerun, a run from another working folder and a run with --jobs 4 are byte-identical;
#   B3 refusals: no --all, no --list, --jobs 0 and 17 (2); missing list (3); empty list, duplicate entry, map entry not in
#      the list, map entry twice (5); existing table without --overwrite (7, table unchanged); --overwrite replaces it;
#   B5 a lead map value `#N` selects the track at index N (equal to --melody-track on that track);
#   B4 the summary counts rows, scored and failed rows and names the scorer digest; no output holds the work folder path.
#   MG-3708 part mode (synthetic songs written by metrics_batch_check fixture, plus two MIDI fixtures):
#   B6 `--part drums` rows equal `analyze --all` on the drum-part extract saved as a project; a song without drums fails;
#   B7 `--window-bars 4 --drum-map` rows equal analyze on each window extract; a song shorter than a window fails;
#   B8 the part summary names the part, the map's sha256, the window length, the windows and the skipped partial windows;
#   B9 refusals of the part options; rerun and --jobs 4 byte-identical.
#   cmake -DANALYZE=<midigenesis> -DSTUDIO=<midigenesis_studio_core> -DRUNNER=<mg_core_tests> -DREPO=<repo> -DWORK=<dir>
#         -P metrics_batch_cli.cmake
cmake_minimum_required(VERSION 3.25)

foreach(_v ANALYZE STUDIO RUNNER REPO WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "metrics_batch_cli: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/songs" "${WORK}/analyze" "${WORK}/elsewhere")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

# Fixtures (repository files only): five songs, an unreadable MIDI and an MG Chart (not a song file).
set(FIX "${REPO}/tests/fixtures/r7")
set(_songs layered=smf/layered.mid reference=smf/reference.mid mixed=smf/mixed_meter.mid synthetic=form_score/synthetic-1.mid
           drums=lab/s1_drums_only.mid)
foreach(_s IN LISTS _songs)
    string(REPLACE "=" ";" _p "${_s}")
    list(GET _p 0 _name)
    list(GET _p 1 _rel)
    file(COPY_FILE "${FIX}/${_rel}" "${WORK}/songs/${_name}.mid")
endforeach()
file(WRITE "${WORK}/songs/broken.mid" "MThd this is not a MIDI file")

function(studio out_rc out_text)
    execute_process(COMMAND "${STUDIO}" studio metrics batch ${ARGN} --json WORKING_DIRECTORY "${WORK}"
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    set(${out_rc} "${_rc}" PARENT_SCOPE)
    set(${out_text} "${_out}${_err}" PARENT_SCOPE)
endfunction()

# The lead track for the mapped row: the first pitched track `analyze` names as the melody source of layered.mid.
execute_process(COMMAND "${ANALYZE}" analyze "${WORK}/songs/layered.mid" --all OUTPUT_VARIABLE _j RESULT_VARIABLE _rc ERROR_QUIET)
string(JSON MELODY_TRACK ERROR_VARIABLE _e GET "${_j}" melodySource tracks 0)
if(_e OR NOT _rc EQUAL 0)
    fail("B1 analyze layered.mid gave no melody source track: ${_e}")
endif()

# B5 lead by index (`#N`, clarification 2026-12-18): every pitched track's `#N` row equals its by-name row in core, and
# a `#N` map row of the CLI equals analyze --all --melody-track for the same track.
execute_process(COMMAND "${RUNNER}" metrics_batch_check index "${WORK}/songs/layered.mid" "${MELODY_TRACK}"
                OUTPUT_VARIABLE _io RESULT_VARIABLE _ir)
message("${_io}")
string(REGEX MATCH "index ([0-9]+)" _m "${_io}")
set(MELODY_INDEX "${CMAKE_MATCH_1}")
if(NOT _ir EQUAL 0 OR MELODY_INDEX STREQUAL "")
    fail("B5 lead by index: ${_io}")
endif()

# LIST: comments, a blank line, a CRLF line, an extra column, the same song under two names (one mapped), failures
# (missing file, unreadable song, a mapped track that does not exist).
file(WRITE "${WORK}/list.tsv" "# MG-3703 fixture list\n\nsongs/layered.mid\r\nsongs/reference.mid\tnote column\nsongs/mixed.mid\nsongs/synthetic.mid\nsongs/drums.mid\nsongs/missing.mid\nsongs/broken.mid\n./songs/layered.mid\nsongs/../songs/reference.mid\nsongs/./layered.mid\n")
file(WRITE "${WORK}/map.tsv" "# lead tracks\n./songs/layered.mid\t${MELODY_TRACK}\nsongs/../songs/reference.mid\tNO_SUCH_TRACK\nsongs/./layered.mid\t#${MELODY_INDEX}\n")

# Expected values: analyze --all per scored file (the mapped row with --melody-track).
set(_expect "")
foreach(_name layered reference mixed synthetic drums)
    execute_process(COMMAND "${ANALYZE}" analyze "${WORK}/songs/${_name}.mid" --all OUTPUT_FILE "${WORK}/analyze/${_name}.json"
                    RESULT_VARIABLE _rc ERROR_QUIET)
    if(NOT _rc EQUAL 0)
        fail("B1 analyze ${_name}.mid exited ${_rc}")
    endif()
    string(APPEND _expect "songs/${_name}.mid\t${WORK}/analyze/${_name}.json\n")
endforeach()
execute_process(COMMAND "${ANALYZE}" analyze "${WORK}/songs/layered.mid" --all --melody-track "${MELODY_TRACK}"
                OUTPUT_FILE "${WORK}/analyze/layered-lead.json" RESULT_VARIABLE _rc ERROR_QUIET)
if(NOT _rc EQUAL 0)
    fail("B1 analyze --melody-track exited ${_rc}")
endif()
string(APPEND _expect "songs/missing.mid\terror: io\nsongs/broken.mid\terror: parse\n./songs/layered.mid\t${WORK}/analyze/layered-lead.json\nsongs/../songs/reference.mid\terror: melody-track\nsongs/./layered.mid\t${WORK}/analyze/layered-lead.json\n")
file(WRITE "${WORK}/expect.tsv" "${_expect}")

# B1 and B4: the table and the summary.
studio(_rc _out --list list.tsv --all --lead-lane-from map.tsv --out t1.tsv)
if(NOT _rc EQUAL 0)
    fail("B1 batch exited ${_rc}: ${_out}")
endif()
foreach(_k rows=10 scored=7 failed=3 metric_count=133)
    string(REPLACE "=" ";" _p "${_k}")
    list(GET _p 0 _key)
    list(GET _p 1 _want)
    string(JSON _got ERROR_VARIABLE _e GET "${_out}" result ${_key})
    if(_key STREQUAL "metric_count")
        if(_e OR _got LESS 100)
            fail("B4 summary metric_count ${_got}")
        endif()
    elseif(_e OR NOT _got EQUAL _want)
        fail("B4 summary ${_key}: ${_got} (want ${_want})")
    endif()
endforeach()
string(JSON _scorer ERROR_VARIABLE _e GET "${_out}" result scorer_sha256)
string(LENGTH "${_scorer}" _len)
if(_e OR NOT _len EQUAL 64)
    fail("B4 summary scorer_sha256 '${_scorer}'")
endif()
file(TO_CMAKE_PATH "${WORK}" _workPath)
foreach(_text "${_out}")
    string(FIND "${_text}" "${_workPath}" _at)
    if(NOT _at EQUAL -1)
        fail("B4 the summary holds the work folder path")
    endif()
endforeach()
execute_process(COMMAND "${RUNNER}" metrics_batch_check table "${WORK}/t1.tsv" "${WORK}/expect.tsv" OUTPUT_VARIABLE _co RESULT_VARIABLE _cr)
message("${_co}")
if(NOT _cr EQUAL 0)
    fail("B1 the table differs from analyze --all")
endif()
file(READ "${WORK}/t1.tsv" _t1)
string(FIND "${_t1}" "${_workPath}" _at)
if(NOT _at EQUAL -1)
    fail("B4 the table holds the work folder path")
endif()

# B2: rerun, another working folder (absolute list path), --jobs 4.
studio(_rc _out --list list.tsv --all --lead-lane-from map.tsv --out t2.tsv)
execute_process(COMMAND "${STUDIO}" studio metrics batch --list "${WORK}/list.tsv" --all --lead-lane-from "${WORK}/map.tsv"
                        --out "${WORK}/t3.tsv" --json WORKING_DIRECTORY "${WORK}/elsewhere" OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rc3)
studio(_rc4 _out --list list.tsv --all --lead-lane-from map.tsv --jobs 4 --out t4.tsv)
file(SHA256 "${WORK}/t1.tsv" _h1)
foreach(_n 2 3 4)
    if(NOT EXISTS "${WORK}/t${_n}.tsv")
        fail("B2 t${_n}.tsv was not written")
        continue()
    endif()
    file(SHA256 "${WORK}/t${_n}.tsv" _h)
    if(NOT _h STREQUAL _h1)
        fail("B2 t${_n}.tsv differs from t1.tsv")
    endif()
endforeach()

# B3: refusals.
file(WRITE "${WORK}/empty.tsv" "# nothing\n\n")
file(WRITE "${WORK}/dup.tsv" "songs/layered.mid\nsongs/layered.mid\n")
file(WRITE "${WORK}/map-unknown.tsv" "songs/nowhere.mid\tLEAD\n")
file(WRITE "${WORK}/map-twice.tsv" "songs/layered.mid\tA\nsongs/layered.mid\tB\n")
set(_cases
    "2|--list,list.tsv,--out,r.tsv|no --all"
    "2|--all,--out,r.tsv|no --list"
    "2|--list,list.tsv,--all,--out,r.tsv,--jobs,0|--jobs 0"
    "2|--list,list.tsv,--all,--out,r.tsv,--jobs,17|--jobs 17"
    "3|--list,no-such-list.tsv,--all,--out,r.tsv|missing list"
    "5|--list,empty.tsv,--all,--out,r.tsv|empty list"
    "5|--list,dup.tsv,--all,--out,r.tsv|duplicate entry"
    "5|--list,list.tsv,--all,--lead-lane-from,map-unknown.tsv,--out,r.tsv|map entry not in the list"
    "5|--list,list.tsv,--all,--lead-lane-from,map-twice.tsv,--out,r.tsv|map entry twice"
    "7|--list,list.tsv,--all,--out,t1.tsv|existing table")
foreach(_c IN LISTS _cases)
    string(REPLACE "|" ";" _parts "${_c}")
    list(GET _parts 0 _want)
    list(GET _parts 1 _args)
    list(GET _parts 2 _label)
    string(REPLACE "," ";" _args "${_args}")
    studio(_rc _out ${_args})
    if(NOT _rc EQUAL _want)
        fail("B3 ${_label}: exit ${_rc} (want ${_want}): ${_out}")
    endif()
endforeach()
if(EXISTS "${WORK}/r.tsv")
    fail("B3 a refused run wrote r.tsv")
endif()
file(SHA256 "${WORK}/t1.tsv" _after)
if(NOT _after STREQUAL _h1)
    fail("B3 the refused run changed t1.tsv")
endif()
studio(_rc _out --list list.tsv --all --lead-lane-from map.tsv --out t1.tsv --overwrite)
file(SHA256 "${WORK}/t1.tsv" _again)
if(NOT _rc EQUAL 0 OR NOT _again STREQUAL _h1)
    fail("B3 --overwrite: exit ${_rc}, table equal: ${_again}")
endif()

# ---------------------------------------------------------------- MG-3708 part mode
file(MAKE_DIRECTORY "${WORK}/part" "${WORK}/extracts")
execute_process(COMMAND "${RUNNER}" metrics_batch_check fixture "${WORK}/part" OUTPUT_VARIABLE _fo RESULT_VARIABLE _fr)
if(NOT _fr EQUAL 0)
    fail("B6 fixture: ${_fo}")
endif()
file(WRITE "${WORK}/part-list.tsv" "part/kit.mgproj\npart/bass.mgproj\npart/short.mgproj\nsongs/layered.mid\nsongs/drums.mid\n")

# Appends the expected lines of one list entry: per extract `<entry><TAB><window><TAB><analyze json>`, or the failure.
function(expect_part var entry tag map bars)
    set(_dir "${WORK}/extracts/${tag}")
    execute_process(COMMAND "${RUNNER}" metrics_batch_check extract "${WORK}/${entry}" "${_dir}" ${map} ${bars}
                    OUTPUT_VARIABLE _o RESULT_VARIABLE _r)
    set(_text "${${var}}")
    if(NOT _r EQUAL 0)
        string(REGEX MATCH "error: [a-z-]+" _err "${_o}")
        if(_err STREQUAL "")
            message("FAIL B6 extract ${entry}: ${_o}")
            set_property(GLOBAL APPEND PROPERTY MB_PART_FAILS "${entry}")
        endif()
        string(APPEND _text "${entry}\t-\t${_err}\n")
        set(${var} "${_text}" PARENT_SCOPE)
        return()
    endif()
    string(REGEX MATCH "extracts ([0-9]+)" _m "${_o}")
    set(_k "${CMAKE_MATCH_1}")
    math(EXPR _last "${_k} - 1")
    foreach(_i RANGE 0 ${_last})
        execute_process(COMMAND "${ANALYZE}" analyze "${_dir}/${_i}.mgproj" --all OUTPUT_FILE "${_dir}/${_i}.json" RESULT_VARIABLE _ar ERROR_QUIET)
        if(NOT _ar EQUAL 0)
            message("FAIL B6 analyze ${tag}/${_i}.mgproj exited ${_ar}")
            set_property(GLOBAL APPEND PROPERTY MB_PART_FAILS "${tag}/${_i}")
        endif()
        if("${bars}" STREQUAL "")
            set(_w "")
        else()
            set(_w "${_i}")
        endif()
        string(APPEND _text "${entry}\t${_w}\t${_dir}/${_i}.json\n")
    endforeach()
    set(${var} "${_text}" PARENT_SCOPE)
endfunction()

# B6: the whole drum part, no map.
set(_pe "")
foreach(_e kit=part/kit.mgproj bass=part/bass.mgproj short=part/short.mgproj layered=songs/layered.mid drums=songs/drums.mid)
    string(REPLACE "=" ";" _p "${_e}")
    list(GET _p 0 _tag)
    list(GET _p 1 _entry)
    expect_part(_pe "${_entry}" "whole-${_tag}" "-" "")
endforeach()
file(WRITE "${WORK}/part-expect1.tsv" "${_pe}")
string(FIND "${_pe}" "part/bass.mgproj\t-\terror: drum-part" _at)
if(_at EQUAL -1)
    fail("B6 the song without drums is not expected to fail: ${_pe}")
endif()
studio(_rc _out --list part-list.tsv --all --part drums --out p1.tsv)
if(NOT _rc EQUAL 0)
    fail("B6 part batch exited ${_rc}: ${_out}")
endif()
execute_process(COMMAND "${RUNNER}" metrics_batch_check table "${WORK}/p1.tsv" "${WORK}/part-expect1.tsv" OUTPUT_VARIABLE _co RESULT_VARIABLE _cr)
message("${_co}")
if(NOT _cr EQUAL 0)
    fail("B6 the drum-part table differs from analyze --all on the extracts")
endif()

# B7: 4-bar windows with the drum map.
set(_pe "")
foreach(_e kit=part/kit.mgproj bass=part/bass.mgproj short=part/short.mgproj layered=songs/layered.mid drums=songs/drums.mid)
    string(REPLACE "=" ";" _p "${_e}")
    list(GET _p 0 _tag)
    list(GET _p 1 _entry)
    expect_part(_pe "${_entry}" "win-${_tag}" "${WORK}/part/roland.map" "4")
endforeach()
file(WRITE "${WORK}/part-expect2.tsv" "${_pe}")
foreach(_want "part/kit.mgproj\t1\t" "part/short.mgproj\t-\terror: window")
    string(FIND "${_pe}" "${_want}" _at)
    if(_at EQUAL -1)
        fail("B7 expected line missing: ${_want}")
    endif()
endforeach()
studio(_rc _out --list part-list.tsv --all --part drums --window-bars 4 --drum-map part/roland.map --out p2.tsv)
if(NOT _rc EQUAL 0)
    fail("B7 window batch exited ${_rc}: ${_out}")
endif()
execute_process(COMMAND "${RUNNER}" metrics_batch_check table "${WORK}/p2.tsv" "${WORK}/part-expect2.tsv" OUTPUT_VARIABLE _co RESULT_VARIABLE _cr)
message("${_co}")
if(NOT _cr EQUAL 0)
    fail("B7 the window table differs from analyze --all on the window extracts")
endif()
file(STRINGS "${WORK}/p2.tsv" _rows REGEX "^part/kit.mgproj\t")
list(LENGTH _rows _n)
list(GET _rows 1 _row1)
string(REPLACE "\t" ";" _row1 "${_row1}")
list(GET _row1 6 _start)
list(GET _row1 8 _dropped)
if(NOT _n EQUAL 2 OR NOT _start EQUAL 4 OR NOT _dropped EQUAL 4)
    fail("B7 kit windows ${_n}, window 1 start bar ${_start}, dropped ${_dropped} (want 2, 4, 4)")
endif()

# B8: the part summary.
file(SHA256 "${WORK}/part/roland.map" _maphash)
string(JSON _part ERROR_VARIABLE _e1 GET "${_out}" result part)
string(JSON _mh ERROR_VARIABLE _e2 GET "${_out}" result drum_map_sha256)
string(JSON _wb ERROR_VARIABLE _e3 GET "${_out}" result window_bars)
string(JSON _wn ERROR_VARIABLE _e4 GET "${_out}" result windows)
string(JSON _sc ERROR_VARIABLE _e5 GET "${_out}" result scored)
string(JSON _ps ERROR_VARIABLE _e6 GET "${_out}" result partial_windows_skipped)
if(_e1 OR _e2 OR _e3 OR _e4 OR _e5 OR _e6 OR NOT _part STREQUAL "drums" OR NOT _mh STREQUAL _maphash OR NOT _wb EQUAL 4
   OR NOT _wn EQUAL _sc OR _ps LESS 1)
    fail("B8 part summary: part ${_part}, map ${_mh}, window_bars ${_wb}, windows ${_wn}/${_sc}, partial ${_ps}")
endif()

# B9: rerun and --jobs 4 byte-identical; refusals.
studio(_rc _out --list part-list.tsv --all --part drums --window-bars 4 --drum-map part/roland.map --out p3.tsv)
studio(_rc _out --list part-list.tsv --all --part drums --window-bars 4 --drum-map part/roland.map --jobs 4 --out p4.tsv)
file(SHA256 "${WORK}/p2.tsv" _hp)
foreach(_n 3 4)
    if(NOT EXISTS "${WORK}/p${_n}.tsv")
        fail("B9 p${_n}.tsv was not written")
        continue()
    endif()
    file(SHA256 "${WORK}/p${_n}.tsv" _h)
    if(NOT _h STREQUAL _hp)
        fail("B9 p${_n}.tsv differs from p2.tsv")
    endif()
endforeach()
file(WRITE "${WORK}/bad.map" "36\t36\n36\t35\n")
set(_cases
    "2|--list,part-list.tsv,--all,--out,q.tsv,--window-bars,4|--window-bars without --part"
    "2|--list,part-list.tsv,--all,--out,q.tsv,--drum-map,part/roland.map|--drum-map without --part"
    "2|--list,part-list.tsv,--all,--out,q.tsv,--part,bass|--part bass"
    "2|--list,part-list.tsv,--all,--out,q.tsv,--part,drums,--lead-lane-from,map.tsv|--part with a lead map"
    "2|--list,part-list.tsv,--all,--out,q.tsv,--part,drums,--window-bars,0|--window-bars 0"
    "2|--list,part-list.tsv,--all,--out,q.tsv,--part,drums,--window-bars,65|--window-bars 65"
    "3|--list,part-list.tsv,--all,--out,q.tsv,--part,drums,--drum-map,no-such.map|missing drum map"
    "5|--list,part-list.tsv,--all,--out,q.tsv,--part,drums,--drum-map,bad.map|repeated drum map pitch")
foreach(_c IN LISTS _cases)
    string(REPLACE "|" ";" _parts "${_c}")
    list(GET _parts 0 _want)
    list(GET _parts 1 _args)
    list(GET _parts 2 _label)
    string(REPLACE "," ";" _args "${_args}")
    studio(_rc _out ${_args})
    if(NOT _rc EQUAL _want)
        fail("B9 ${_label}: exit ${_rc} (want ${_want}): ${_out}")
    endif()
endforeach()
if(EXISTS "${WORK}/q.tsv")
    fail("B9 a refused run wrote q.tsv")
endif()
get_property(_pf GLOBAL PROPERTY MB_PART_FAILS)
list(LENGTH _pf _pfn)
math(EXPR _failures "${_failures} + ${_pfn}")

if(_failures GREATER 0)
    message(FATAL_ERROR "metrics_batch_cli: ${_failures} failure(s)")
endif()
message("metrics_batch_cli: OK")
