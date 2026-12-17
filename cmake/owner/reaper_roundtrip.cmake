# MG-1090 T011 (programme item F27): one scripted REAPER edit roundtrip, no person involved.
#
#   cmake -DREAPER=<reaper.exe> -DTEMPLATE_CONFIG=<working REAPER config folder> -DINPUT=<song .mid> -DOUT_DIR=<new dir>
#         -DDELTA=<mg_oracle_daw_delta.exe> [-DIMPORT_METHOD=auto|open|insert]
#         [-DMIDIIMPORT=<value>] [-DTIMEOUT=300] [-DFIRST_TIMEOUT=180] [-DDRY_RUN=ON] -P cmake/owner/reaper_roundtrip.cmake
#
# Steps, each REAPER run in its own instance (-newinst) on OUT_DIR/config, a copy of TEMPLATE_CONFIG made by
# owner_reaper_config_from_template (licence/credential files skipped, only midiimport and defsavepath changed; the
# template and the user's projects are never written; nothing is saved):
#   1. pass1: import INPUT (report pass1/before.json), make the deterministic edit of tools/daw/reaper_import_check.lua
#      (note 0 of the first track with notes, pitch +1, -1 at 127), write pass1/after.json and pass1/edited.mid (the SMF
#      the script writes from REAPER's take events; REAPER's Export project MIDI needs a dialog) and pass1/edit.txt.
#   2. pass2: import pass1/edited.mid (report pass2/reimport.json).
#   3. DELTA before after <edit> must say "edit agree"; DELTA after reimport none must say "edit agree".
#   4. roundtrip-record.json (mg.daw.roundtrip-record/1): host version, edit, export method, midiimport, sha256 of the
#      input, the export and the three reports, lua_started per pass (start heartbeat), both delta results and
#      edit_roundtrip agree|differ|not-run. The first REAPER start gets max(TIMEOUT, FIRST_TIMEOUT).
# Without -DREAPER: SKIPPED, exit 4, nothing written. DRY_RUN lists the steps and writes nothing. An existing OUT_DIR is
# refused. A REAPER run that blocks (a dialog) ends at TIMEOUT and the roundtrip is not-run (exit 1). Never run in a
# gate, CI or the paid window. Exit 0 only when edit_roundtrip is agree.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/owner_common.cmake")

owner_paths(REAPER INPUT OUT_DIR DELTA TEMPLATE_CONFIG)
if(NOT DEFINED TIMEOUT OR TIMEOUT STREQUAL "")
    set(TIMEOUT 300)
endif()
if(NOT DEFINED IMPORT_METHOD OR IMPORT_METHOD STREQUAL "")
    set(IMPORT_METHOD "auto")  # per file: Insert > Media for one track, File > Open for multitrack (see reaper_sandbox)
endif()
if(NOT DEFINED FIRST_TIMEOUT OR FIRST_TIMEOUT STREQUAL "")
    set(FIRST_TIMEOUT 180)
endif()
if(NOT DEFINED MIDIIMPORT OR MIDIIMPORT STREQUAL "")
    list(GET OWNER_MIDIIMPORT_CANDIDATES 0 MIDIIMPORT)
endif()
if(DRY_RUN)
    owner_say("reaper_roundtrip: DRY RUN: would copy INPUT to OUT_DIR/inputs, copy TEMPLATE_CONFIG to OUT_DIR/config (midiimport=${MIDIIMPORT}),")
    owner_say("  start REAPER twice (import + edit + SMF export, then reimport; timeout ${TIMEOUT} s each),")
    owner_say("  run mg_oracle_daw_delta twice and write OUT_DIR/roundtrip-record.json; nothing written now")
    owner_exit(0)
    return()
endif()
if(NOT DEFINED REAPER OR REAPER STREQUAL "" OR NOT EXISTS "${REAPER}" OR IS_DIRECTORY "${REAPER}")
    owner_say("reaper_roundtrip: SKIPPED (REAPER not given or not found; nothing started, nothing written)")
    owner_exit(4)
    return()
endif()
if(NOT DEFINED INPUT OR NOT EXISTS "${INPUT}" OR IS_DIRECTORY "${INPUT}" OR NOT DEFINED OUT_DIR OR OUT_DIR STREQUAL ""
   OR NOT DEFINED DELTA OR NOT EXISTS "${DELTA}" OR NOT DEFINED TEMPLATE_CONFIG OR NOT EXISTS "${TEMPLATE_CONFIG}/reaper.ini")
    owner_say("reaper_roundtrip: INPUT (a .mid file), OUT_DIR, DELTA (mg_oracle_daw_delta) and TEMPLATE_CONFIG (a working REAPER config folder) are required")
    owner_exit(1)
    return()
endif()
get_filename_component(out "${OUT_DIR}" ABSOLUTE)
if(EXISTS "${out}")
    owner_say("reaper_roundtrip: OUT_DIR exists already; nothing overwritten")
    owner_exit(1)
    return()
endif()
file(MAKE_DIRECTORY "${out}/inputs" "${out}/config" "${out}/pass1" "${out}/pass2")
get_filename_component(TEMPLATE_CONFIG "${TEMPLATE_CONFIG}" ABSOLUTE)
owner_reaper_config_from_template("${TEMPLATE_CONFIG}" "${out}/config" "${MIDIIMPORT}" "${out}" tpl_files tpl_skipped)
get_filename_component(name "${INPUT}" NAME)
file(COPY "${INPUT}" DESTINATION "${out}/inputs")
file(SHA256 "${out}/inputs/${name}" in_sha)

function(roundtrip_pass pass jobs edit_dir rc_out timeout)
    set(ENV{MG_REAPER_EDIT} "${edit_dir}")
    file(WRITE "${out}/${pass}/jobs.tsv" "${jobs}")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DREAPER=${REAPER}" "-DJOBS=${out}/${pass}/jobs.tsv" "-DOUT_DIR=${out}/${pass}"
                            "-DCFGFILE=${out}/config/reaper.ini" "-DTIMEOUT=${timeout}" "-DIMPORT_METHOD=${IMPORT_METHOD}"
                            -P "${CMAKE_CURRENT_LIST_DIR}/reaper_import.cmake"
                    RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    set(ENV{MG_REAPER_EDIT} "")
    set(${rc_out} "${rc}" PARENT_SCOPE)
endfunction()

function(sha_or_null out file)
    if(EXISTS "${file}")
        file(SHA256 "${file}" s)
        set(${out} "\"${s}\"" PARENT_SCOPE)
    else()
        set(${out} "null" PARENT_SCOPE)
    endif()
endfunction()

function(delta_run out before after edit)
    execute_process(COMMAND "${DELTA}" "${before}" "${after}" "${edit}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    if(rc EQUAL 0 AND o MATCHES "edit agree")
        set(${out} "agree" PARENT_SCOPE)
    else()
        string(REGEX REPLACE "\n.*" "" first "${o}${e}")
        owner_say("reaper_roundtrip: delta ${edit}: ${first}")
        set(${out} "differ" PARENT_SCOPE)
    endif()
endfunction()

set(t1 "${TIMEOUT}")
if(FIRST_TIMEOUT GREATER t1)
    set(t1 "${FIRST_TIMEOUT}")
endif()
roundtrip_pass(pass1 "${out}/inputs/${name}\t${out}/pass1/before.json\t${in_sha}\n" "${out}/pass1" rc1 "${t1}")
set(edit "")
set(d_edit "not-run")
set(d_reimport "not-run")
set(result "not-run")
if(rc1 EQUAL 0 AND EXISTS "${out}/pass1/edited.mid" AND EXISTS "${out}/pass1/after.json" AND EXISTS "${out}/pass1/edit.txt")
    file(STRINGS "${out}/pass1/edit.txt" edit LIMIT_COUNT 1)
    file(SHA256 "${out}/pass1/edited.mid" ex_sha)
    roundtrip_pass(pass2 "${out}/pass1/edited.mid\t${out}/pass2/reimport.json\t${ex_sha}\n" "" rc2 "${TIMEOUT}")
    delta_run(d_edit "${out}/pass1/before.json" "${out}/pass1/after.json" "${edit}")
    if(rc2 EQUAL 0 AND EXISTS "${out}/pass2/reimport.json")
        delta_run(d_reimport "${out}/pass1/after.json" "${out}/pass2/reimport.json" "none")
    endif()
    if(d_edit STREQUAL "agree" AND d_reimport STREQUAL "agree")
        set(result "agree")
    elseif(NOT d_reimport STREQUAL "not-run")
        set(result "differ")
    endif()
endif()

set(version "")
if(EXISTS "${out}/pass1/before.json")
    file(READ "${out}/pass1/before.json" before)
    string(JSON version ERROR_VARIABLE verr GET "${before}" reaper_version)
endif()
sha_or_null(s_export "${out}/pass1/edited.mid")
sha_or_null(s_before "${out}/pass1/before.json")
sha_or_null(s_after "${out}/pass1/after.json")
sha_or_null(s_reimport "${out}/pass2/reimport.json")
set(started_json "")
set(sep "")
foreach(p pass1 pass2)
    if(EXISTS "${out}/${p}/lua-started.txt")
        set(s "true")
    elseif(EXISTS "${out}/${p}/jobs.tsv")
        set(s "false")
    else()
        set(s "null")
    endif()
    string(APPEND started_json "${sep}\"${p}\": ${s}")
    set(sep ", ")
endforeach()
owner_json_string(vj "${version}")
owner_json_string(ej "${edit}")
owner_json_string(nj "${name}")
file(WRITE "${out}/roundtrip-record.json"
     "{\"schema\": \"mg.daw.roundtrip-record/1\", \"host_version\": ${vj}, \"edit\": ${ej}, "
     "\"export_method\": \"scripted: MIDI_GetAllEvts to SMF\", \"import_mechanism\": \"${IMPORT_METHOD}\", \"midiimport\": \"${MIDIIMPORT}\", \"template\": ${tpl_files}, \"skipped\": ${tpl_skipped}, "
     "\"input\": {\"name\": ${nj}, \"sha256\": \"${in_sha}\"}, \"export_sha256\": ${s_export}, "
     "\"reports\": {\"before\": ${s_before}, \"after\": ${s_after}, \"reimport\": ${s_reimport}}, "
     "\"lua_started\": {${started_json}}, \"delta_edit\": \"${d_edit}\", \"delta_reimport\": \"${d_reimport}\", \"edit_roundtrip\": \"${result}\"}\n")
owner_redact(shown "${out}")
owner_say("reaper_roundtrip: edit_roundtrip ${result}; record ${shown}/roundtrip-record.json")
if(NOT result STREQUAL "agree")
    owner_exit(1)
endif()
