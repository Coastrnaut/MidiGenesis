# MG-104 / MG-295 / MG-526: one REAPER run that imports every listed MIDI file (MG-865, R6-289; successor of
# scripts/daw/run_reaper_import.ps1).
#
#   cmake -DREAPER=<reaper.exe> -DJOBS=<jobs.tsv> -DOUT_DIR=<dir> [-DRENDER="<in.mid>\t<out.wav>"] [-DTIMEOUT=300]
#         [-DDRY_RUN=ON] -P cmake/owner/reaper_import.cmake
#
# Starts the given REAPER ONCE as `<reaper> -nosplash -new docs/lab/engineering/owner-tools/daw/reaper_import_check.lua`
# with the job list in the environment (MG_REAPER_JOBS, MG_REAPER_DONE, MG_REAPER_RENDER). The import script writes one report per job and
# a done marker, then quits REAPER itself without saving. The run ends when REAPER exits or after TIMEOUT seconds
# (at most 300), when CMake stops REAPER (nothing is saved). Exit 0 only when the done marker exists.
#
# No window handling: REAPER's question for multi-track MIDI files ("Expand N MIDI tracks to new REAPER tracks",
# "Import MIDI tempo map", "Import N MIDI markers") is answered by the owner once (tick all three and choose "Don't
# ask again"), or by hand while the run waits (docs/lab/reference/guides/daw-compatibility.md).
#
# Without REAPER (REAPER not given or not found) nothing is started: SKIPPED, exit 4. Nothing is downloaded and only
# the given REAPER program is run. Log: <OUT_DIR>/reaper-run.log (user profile path redacted).
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/owner_common.cmake")

if(NOT DEFINED TIMEOUT OR TIMEOUT STREQUAL "")
    set(TIMEOUT 300)
endif()
owner_bool(DRY_RUN "${DRY_RUN}")
owner_paths(REAPER JOBS OUT_DIR)
if(NOT TIMEOUT MATCHES "^[0-9]+$" OR TIMEOUT GREATER 300 OR TIMEOUT LESS 1)
    owner_say("reaper_import: TIMEOUT is capped at 300 seconds (got '${TIMEOUT}')")
    owner_exit(1)
endif()
if(NOT DEFINED REAPER OR REAPER STREQUAL "" OR NOT EXISTS "${REAPER}" OR IS_DIRECTORY "${REAPER}")
    owner_redact(shown "${REAPER}")
    if(shown STREQUAL "")
        set(shown "not given (-DREAPER=<reaper.exe>)")
    endif()
    owner_say("reaper_import: SKIPPED (REAPER not found: ${shown}; nothing started)")
    owner_exit(4)
endif()
if(NOT DEFINED JOBS OR JOBS STREQUAL "" OR NOT EXISTS "${JOBS}")
    owner_say("reaper_import: JOBS (a file of '<input .mid> TAB <output .json>' lines) is required and must exist")
    owner_exit(1)
endif()
if(NOT DEFINED OUT_DIR OR OUT_DIR STREQUAL "")
    owner_say("reaper_import: OUT_DIR is required")
    owner_exit(1)
endif()

set(script "${OWNER_REPO_ROOT}/docs/lab/engineering/owner-tools/daw/reaper_import_check.lua")
get_filename_component(jobs_abs "${JOBS}" ABSOLUTE)
get_filename_component(out_abs "${OUT_DIR}" ABSOLUTE)
set(done "${out_abs}/reaper-done.txt")
set(log "${out_abs}/reaper-run.log")
file(STRINGS "${jobs_abs}" job_lines REGEX "\t")
list(LENGTH job_lines njobs)

if(DRY_RUN)
    owner_redact(r "${REAPER}")
    owner_redact(o "${out_abs}")
    owner_say("DRY RUN: would start ${r} -nosplash -new docs/lab/engineering/owner-tools/daw/reaper_import_check.lua (timeout ${TIMEOUT} s)")
    owner_say("DRY RUN: ${njobs} job(s); reports, reaper-done.txt and reaper-run.log in ${o}")
    if(DEFINED RENDER AND NOT RENDER STREQUAL "")
        owner_say("DRY RUN: one render through ReaSynth requested")
    endif()
    owner_say("DRY RUN: REAPER quits itself after the done marker; the timeout stops it otherwise (nothing saved)")
    owner_say("reaper_import: DRY RUN OK")
    owner_exit(0)
endif()

file(MAKE_DIRECTORY "${out_abs}")
file(REMOVE "${done}")
function(_reaper_log text)
    string(TIMESTAMP t "%H:%M:%S" UTC)
    owner_log("${log}" "${t}Z ${text}")
endfunction()

set(ENV{MG_REAPER_JOBS} "${jobs_abs}")
set(ENV{MG_REAPER_DONE} "${done}")
if(DEFINED RENDER)
    set(ENV{MG_REAPER_RENDER} "${RENDER}")
else()
    set(ENV{MG_REAPER_RENDER} "")
endif()
_reaper_log("start ${REAPER} -nosplash -new ${script} (timeout ${TIMEOUT} s, ${njobs} job(s))")
string(TIMESTAMP t0 "%s" UTC)
execute_process(COMMAND "${REAPER}" -nosplash -new "${script}"
    WORKING_DIRECTORY "${out_abs}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT ${TIMEOUT})
string(TIMESTAMP t1 "%s" UTC)
math(EXPR secs "${t1} - ${t0}")
if(EXISTS "${done}")
    set(outcome "done")
elseif(rc MATCHES "^-?[0-9]+$")
    set(outcome "exited ${rc}")
elseif(rc MATCHES "timeout")
    set(outcome "timeout")
else()
    set(outcome "failed to start: ${rc}")
endif()
_reaper_log("outcome ${outcome} after ${secs} s")
if(NOT rc MATCHES "^-?[0-9]+$")
    _reaper_log("reaper stopped by the runner (${rc}; nothing saved)")
endif()
if(EXISTS "${done}")
    file(STRINGS "${done}" done_lines)
    foreach(l IN LISTS done_lines)
        _reaper_log("script: ${l}")
    endforeach()
endif()
if(NOT outcome STREQUAL "done")
    owner_exit(1)
endif()
owner_say("reaper_import: DONE (${njobs} job(s))")
owner_exit(0)
