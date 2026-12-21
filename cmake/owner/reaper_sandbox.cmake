# MG-1156: one isolated, scripted REAPER import run with a writer receipt (programme item F27, owner decision 115).
#
#   cmake -DREAPER=<reaper.exe> -DTEMPLATE_CONFIG=<working REAPER config folder> -DINPUTS=<folder of .mid files>
#         -DSANDBOX_ROOT=<dir> [-DIMPORT_METHOD=auto|open|insert] [-DTIMEOUT=300]
#         [-DMIDIIMPORT=<value or ;-list>] [-DFIRST_TIMEOUT=180] [-DPROBE_TIMEOUT=60] -P cmake/owner/reaper_sandbox.cmake
#
# No person is ever asked anything. TEMPLATE_CONFIG (required with REAPER) is a working REAPER config folder chosen by the
# operator; each run copies it whole (owner_reaper_config_from_template: licence/credential files skipped and listed,
# plug-in paths and caches unchanged) and changes only `midiimport` (the MIDI File Import answers under test) and
# `defsavepath` (the run's out folder) in the copied reaper.ini, after removing every project, recent, render-path and
# autosave key. IMPORT_METHOD (default auto: insert for a fixture with one track of channel events, which run 3 imported
# at once, open for a multitrack one; each report names the mechanism used): open = reaper.Main_openProject("noprompt:" file), REAPER's File > Open of
# the MIDI file, which expands a multitrack file without the MIDI File Import question (that question blocked every
# insert run on the first multitrack fixture); insert = reaper.InsertMedia with the midiimport candidates below.
# With auto or open and no MIDIIMPORT given, one run with the first candidate is made. MIDIIMPORT defaults to the candidate list OWNER_MIDIIMPORT_CANDIDATES; with more than one value, each candidate
# gets its own run folder (suffix -m<value>); the first REAPER start gets FIRST_TIMEOUT (default 180 s, the first start of a
# fresh config is the slowest), each later one PROBE_TIMEOUT; the first run whose status is ok ends the search (its
# receipt records the value; pass it as -DMIDIIMPORT next time). A run that still blocks on a dialog ends at its timeout
# with status timeout, which `daw-sandbox-receipt` reports as a finding.
#
# REAPER is taken only from -DREAPER (never searched for, installed or downloaded); without it: SKIPPED, exit 4, nothing
# written. Each run makes a new folder <SANDBOX_ROOT>/<YYYYMMDD-HHMMSS local time of the host of record (EST)>-<first 8
# hex of the first input's sha256> (an existing folder is refused) holding:
#   inputs/        copies of the .mid files (only read afterwards)
#   config/        the copy of TEMPLATE_CONFIG, passed as -cfgfile (with -newinst); the template itself is only read
#   out/           the host reports (reaper_import.cmake with CFGFILE; each job carries the input sha256, which the
#                  import script copies into its report) plus the runner's own files
#   receipt.json   mg.daw.sandbox-receipt/2: host {version, exe_sha256}, script_sha256, inputs [{name, sha256}],
#                  outputs [{name, sha256, role}] (role host only for a report written inside REAPER that records
#                  reaper_version and an input's sha256; every other file is writer), config {import_mechanism, midiimport, template
#                  [{name, sha256}] (the template's files as copied), skipped [names] (licence/credential files not
#                  copied), template_added [names]; each template file also with sha256_after, its hash after the run
#                  ("" when it is gone)}, user_profile {checked, changed [names]} (the user's own REAPER folder, compared by
#                  name, size and time before and after; no file there is opened), instance {run, settings sandbox|other|unknown}
#                  (what the script inside REAPER said about itself), songs [{input, status loaded|load_timeout|no_report}],
#                  lua_started (start heartbeat), time_est, status ok|timeout|error.
# No project is saved, nothing is written outside the run folder and no network connection is made. Check the receipt
# with `mg_repo_check daw-sandbox-receipt <SANDBOX_ROOT>`. Exit 0 only for status ok.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/owner_common.cmake")

owner_paths(REAPER INPUTS SANDBOX_ROOT TEMPLATE_CONFIG)
if(NOT DEFINED TIMEOUT OR TIMEOUT STREQUAL "")
    set(TIMEOUT 300)
endif()
if(NOT DEFINED REAPER OR REAPER STREQUAL "" OR NOT EXISTS "${REAPER}" OR IS_DIRECTORY "${REAPER}")
    owner_say("reaper_sandbox: SKIPPED (REAPER not given or not found; nothing started, nothing written)")
    owner_exit(4)
    return()
endif()
if(NOT DEFINED TEMPLATE_CONFIG OR NOT IS_DIRECTORY "${TEMPLATE_CONFIG}" OR NOT EXISTS "${TEMPLATE_CONFIG}/reaper.ini")
    owner_say("reaper_sandbox: TEMPLATE_CONFIG (a working REAPER config folder holding reaper.ini) is required")
    owner_exit(1)
    return()
endif()
get_filename_component(TEMPLATE_CONFIG "${TEMPLATE_CONFIG}" ABSOLUTE)
if(NOT DEFINED INPUTS OR NOT IS_DIRECTORY "${INPUTS}" OR NOT DEFINED SANDBOX_ROOT OR SANDBOX_ROOT STREQUAL "")
    owner_say("reaper_sandbox: INPUTS (a folder of .mid files) and SANDBOX_ROOT are required")
    owner_exit(1)
    return()
endif()
file(GLOB mids LIST_DIRECTORIES false "${INPUTS}/*.mid")
list(SORT mids)
list(LENGTH mids n)
if(n EQUAL 0)
    owner_say("reaper_sandbox: INPUTS holds no .mid file")
    owner_exit(1)
    return()
endif()
if(NOT DEFINED IMPORT_METHOD OR IMPORT_METHOD STREQUAL "")
    set(IMPORT_METHOD "auto")
endif()
if(NOT IMPORT_METHOD MATCHES "^(insert|open|auto)$")
    owner_say("reaper_sandbox: IMPORT_METHOD is auto, open or insert (got '${IMPORT_METHOD}')")
    owner_exit(1)
    return()
endif()
if(NOT DEFINED MIDIIMPORT OR MIDIIMPORT STREQUAL "")
    if(NOT IMPORT_METHOD STREQUAL "insert")
        list(GET OWNER_MIDIIMPORT_CANDIDATES 0 MIDIIMPORT)
    else()
        set(MIDIIMPORT "${OWNER_MIDIIMPORT_CANDIDATES}")
    endif()
endif()
if(NOT DEFINED PROBE_TIMEOUT OR PROBE_TIMEOUT STREQUAL "")
    set(PROBE_TIMEOUT 60)
endif()
if(NOT DEFINED FIRST_TIMEOUT OR FIRST_TIMEOUT STREQUAL "")
    set(FIRST_TIMEOUT 180)
endif()
list(LENGTH MIDIIMPORT ncand)

function(sandbox_run mi suffix run_timeout)
list(GET mids 0 first)
file(SHA256 "${first}" first_sha)
string(SUBSTRING "${first_sha}" 0 8 sha8)
string(TIMESTAMP stamp "%Y%m%d-%H%M%S")
string(TIMESTAMP time_est "%Y-%m-%d %H:%M:%S EST")
get_filename_component(root_abs "${SANDBOX_ROOT}" ABSOLUTE)
set(run "${root_abs}/${stamp}-${sha8}${suffix}")
if(EXISTS "${run}")
    owner_say("reaper_sandbox: run folder exists already; nothing overwritten")
    set(status "error" PARENT_SCOPE)
    return()
endif()
file(MAKE_DIRECTORY "${run}/inputs" "${run}/config" "${run}/out/reports")
get_filename_component(run_name "${run}" NAME)
file(TO_CMAKE_PATH "$ENV{APPDATA}" profile)
string(APPEND profile "/REAPER")
owner_folder_stamp("${profile}" profile_before)
owner_reaper_config_from_template("${TEMPLATE_CONFIG}" "${run}/config" "${mi}" "${run}/out" tpl_files tpl_skipped)
file(GLOB_RECURSE template_before LIST_DIRECTORIES false RELATIVE "${TEMPLATE_CONFIG}" "${TEMPLATE_CONFIG}/*")

set(jobs "")
set(inputs_json "")
foreach(m IN LISTS mids)
    get_filename_component(name "${m}" NAME)
    get_filename_component(stem "${m}" NAME_WE)
    file(COPY "${m}" DESTINATION "${run}/inputs")
    file(SHA256 "${run}/inputs/${name}" sha)
    string(APPEND jobs "${run}/inputs/${name}\t${run}/out/reports/${stem}.json\t${sha}\n")
    owner_json_string(jn "inputs/${name}")
    if(NOT inputs_json STREQUAL "")
        string(APPEND inputs_json ", ")
    endif()
    string(APPEND inputs_json "{\"name\": ${jn}, \"sha256\": \"${sha}\"}")
endforeach()
file(WRITE "${run}/out/jobs.tsv" "${jobs}")

execute_process(COMMAND "${CMAKE_COMMAND}" "-DREAPER=${REAPER}" "-DJOBS=${run}/out/jobs.tsv" "-DOUT_DIR=${run}/out"
                        "-DCFGFILE=${run}/config/reaper.ini" "-DTIMEOUT=${run_timeout}" "-DRUN_ID=${run_name}" "-DIMPORT_METHOD=${IMPORT_METHOD}"
                        -P "${CMAKE_CURRENT_LIST_DIR}/reaper_import.cmake"
                RESULT_VARIABLE import_rc OUTPUT_VARIABLE import_out ERROR_VARIABLE import_err)
if(import_rc EQUAL 0)
    set(status "ok")
else()
    file(GLOB run_logs "${run}/out/*.log")
    set(log_text "")
    foreach(l IN LISTS run_logs)
        file(READ "${l}" lt)
        string(APPEND log_text "${lt}")
    endforeach()
    if("${import_out}${import_err}${log_text}" MATCHES "outcome timeout")
        set(status "timeout")
    else()
        set(status "error")
    endif()
endif()

# What must be as it was: the template (by content) and the user's own profile (by name, size and time).
string(JSON last LENGTH "${tpl_files}")
math(EXPR last "${last} - 1")
foreach(i RANGE 0 ${last})
    string(JSON rel GET "${tpl_files}" ${i} name)
    set(sha "")
    if(EXISTS "${TEMPLATE_CONFIG}/${rel}")
        file(SHA256 "${TEMPLATE_CONFIG}/${rel}" sha)
    endif()
    string(JSON tpl_files SET "${tpl_files}" ${i} sha256_after "\"${sha}\"")
endforeach()
string(REGEX REPLACE "[ \t]*\n[ \t]*" " " tpl_files "${tpl_files}")
file(GLOB_RECURSE template_after LIST_DIRECTORIES false RELATIVE "${TEMPLATE_CONFIG}" "${TEMPLATE_CONFIG}/*")
set(added_json "")
foreach(name IN LISTS template_after)
    if(NOT name IN_LIST template_before)
        owner_json_string(jn "${name}")
        list(APPEND added_json "${jn}")
    endif()
endforeach()
list(JOIN added_json ", " added_json)
owner_folder_stamp("${profile}" profile_after)
owner_stamp_changes("${profile_before}" "${profile_after}" touched_json)
set(profile_checked "false")
if(NOT "$ENV{APPDATA}" STREQUAL "")
    set(profile_checked "true")
endif()

# How each song went, and which REAPER said so.
set(songs_json "")
set(settings "unknown")
foreach(m IN LISTS mids)
    get_filename_component(name "${m}" NAME)
    get_filename_component(stem "${m}" NAME_WE)
    set(song "no_report")
    if(EXISTS "${run}/out/reports/${stem}.json")
        file(READ "${run}/out/reports/${stem}.json" rep)
        set(song "loaded")
        string(JSON late ERROR_VARIABLE e GET "${rep}" load_timeout)
        if(NOT e AND late)
            set(song "load_timeout")
        endif()
        string(JSON said ERROR_VARIABLE e GET "${rep}" instance settings)
        string(JSON said_run ERROR_VARIABLE e2 GET "${rep}" instance run)
        if(e OR e2)
            set(said "unknown")
        elseif(NOT said_run STREQUAL run_name)
            set(said "other")
        endif()
        if(settings STREQUAL "unknown" OR NOT said STREQUAL "sandbox")
            set(settings "${said}")
        endif()
    endif()
    owner_json_string(jn "inputs/${name}")
    list(APPEND songs_json "{\"input\": ${jn}, \"status\": \"${song}\"}")
endforeach()
list(JOIN songs_json ", " songs_json)

# Outputs and roles.
set(version "")
set(outputs_json "")
file(GLOB_RECURSE outs LIST_DIRECTORIES false RELATIVE "${run}" "${run}/out/*")
list(SORT outs)
foreach(rel IN LISTS outs)
    file(SHA256 "${run}/${rel}" sha)
    set(role "writer")
    if(rel MATCHES "^out/reports/.*\\.json$")
        file(READ "${run}/${rel}" rep)
        string(JSON v ERROR_VARIABLE e1 GET "${rep}" reaper_version)
        string(JSON s ERROR_VARIABLE e2 GET "${rep}" input_sha256)
        if(NOT e1 AND NOT e2 AND NOT v STREQUAL "" AND inputs_json MATCHES "\"${s}\"")
            set(role "host")
            if(version STREQUAL "")
                set(version "${v}")
            endif()
        endif()
    endif()
    owner_json_string(jn "${rel}")
    if(NOT outputs_json STREQUAL "")
        string(APPEND outputs_json ", ")
    endif()
    string(APPEND outputs_json "{\"name\": ${jn}, \"sha256\": \"${sha}\", \"role\": \"${role}\"}")
endforeach()
file(SHA256 "${REAPER}" exe_sha)
if(EXISTS "${run}/out/lua-started.txt")
    set(lua_started "true")
else()
    set(lua_started "false")
endif()
file(SHA256 "${OWNER_REPO_ROOT}/tools/daw/reaper_import_check.lua" script_sha)
owner_json_string(vj "${version}")
file(WRITE "${run}/receipt.json"
     "{\"schema\": \"mg.daw.sandbox-receipt/2\", \"host\": {\"version\": ${vj}, \"exe_sha256\": \"${exe_sha}\"}, "
     "\"script_sha256\": \"${script_sha}\", \"inputs\": [${inputs_json}], \"outputs\": [${outputs_json}], "
     "\"config\": {\"import_mechanism\": \"${IMPORT_METHOD}\", \"midiimport\": \"${mi}\", \"template\": ${tpl_files}, \"skipped\": ${tpl_skipped}, \"template_added\": [${added_json}]}, "
     "\"user_profile\": {\"checked\": ${profile_checked}, \"changed\": [${touched_json}]}, "
     "\"instance\": {\"run\": \"${run_name}\", \"settings\": \"${settings}\"}, \"songs\": [${songs_json}], \"lua_started\": ${lua_started}, \"time_est\": \"${time_est}\", \"status\": \"${status}\"}\n")
    owner_redact(shown "${run}")
    owner_say("reaper_sandbox: midiimport=${mi}: ${status} (script started: ${lua_started}); receipt ${shown}/receipt.json")
    set(status "${status}" PARENT_SCOPE)
endfunction()

set(status "error")
set(first_start TRUE)
foreach(mi IN LISTS MIDIIMPORT)
    if(ncand GREATER 1)
        set(t "${PROBE_TIMEOUT}")
        if(first_start AND FIRST_TIMEOUT GREATER t)
            set(t "${FIRST_TIMEOUT}")
        endif()
        sandbox_run("${mi}" "-m${mi}" "${t}")
    else()
        set(t "${TIMEOUT}")
        if(FIRST_TIMEOUT GREATER t)
            set(t "${FIRST_TIMEOUT}")
        endif()
        sandbox_run("${mi}" "" "${t}")
    endif()
    set(first_start FALSE)
    if(status STREQUAL "ok")
        break()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)  # distinct run folder names
endforeach()
if(NOT status STREQUAL "ok")
    owner_exit(1)
endif()
