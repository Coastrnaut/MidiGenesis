# Shared helpers of the owner CMake scripts in cmake/owner/ (MG-865); included, defines functions only.
# Successor of scripts/owner/owner-common.ps1. Nothing here downloads, installs or changes system settings. Evidence of
# real runs goes to .autonomy/evidence/<ID>/owner-<UTC timestamp>/ (a new folder per run; never overwritten).
#
# Exit codes of every owner script: 0 success or dry run, 1 refused or failed, 2 tools not built (pending),
# 3 refused Remote Desktop session, 4 skipped (the DAW is not installed). Codes 0-3 keep the meaning of the PowerShell
# scripts; 4 is the honest skip.
#
# Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard CMake only; no shell, Windows-only
# API or download. Programs run through execute_process with a TIMEOUT.
include_guard(GLOBAL)
cmake_minimum_required(VERSION 3.25)

get_filename_component(OWNER_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

# owner_paths(<var>...): rewrites each defined path option with forward slashes (a native path such as C:\a\b
# given on the command line must not reach JSON or regex text with its backslashes).
macro(owner_paths)
    foreach(_owner_v ${ARGN})
        if(DEFINED ${_owner_v} AND NOT "${${_owner_v}}" STREQUAL "")
            file(TO_CMAKE_PATH "${${_owner_v}}" ${_owner_v})
        endif()
    endforeach()
endmacro()

# owner_json_string(<out> <text>): <text> as a quoted JSON string (backslash, quote and control characters escaped).
function(owner_json_string out text)
    string(REPLACE "\\" "\\\\" t "${text}")
    string(REPLACE "\"" "\\\"" t "${t}")
    string(REPLACE "\n" "\\n" t "${t}")
    string(REPLACE "\r" "\\r" t "${t}")
    string(REPLACE "\t" "\\t" t "${t}")
    set(${out} "\"${t}\"" PARENT_SCOPE)
endfunction()

# One console line (message(NOTICE) prints the text unchanged, without a prefix).
function(owner_say text)
    message(NOTICE "${text}")
endfunction()

function(owner_exit code)
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
        cmake_language(EXIT ${code})
    endif()
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "exit code ${code}")
    endif()
endfunction()

# owner_bool(<out> <value>): ON for ON/1/TRUE/YES/Y (any case), else OFF.
function(owner_bool out value)
    string(TOUPPER "${value}" v)
    if(v MATCHES "^(ON|1|TRUE|YES|Y)$")
        set(${out} ON PARENT_SCOPE)
    else()
        set(${out} OFF PARENT_SCOPE)
    endif()
endfunction()

# Replace the user's profile folder and its application data folders by placeholders so logs can be committed.
function(owner_redact out text)
    set(t "${text}")
    foreach(pair "USERPROFILE" "LOCALAPPDATA" "APPDATA")
        set(v "$ENV{${pair}}")
        if(NOT v STREQUAL "")
            string(REPLACE "${v}" "%${pair}%" t "${t}")
            string(REPLACE "\\" "/" vs "${v}")
            string(REPLACE "${vs}" "%${pair}%" t "${t}")
        endif()
    endforeach()
    set(user "$ENV{USERNAME}")
    if(NOT user STREQUAL "")
        string(REPLACE "\\Users\\${user}" "\\Users\\%USERNAME%" t "${t}")
        string(REPLACE "/Users/${user}" "/Users/%USERNAME%" t "${t}")
    endif()
    set(${out} "${t}" PARENT_SCOPE)
endfunction()

# owner_log(<file> <text>): redacted line on the console and appended to the log file.
function(owner_log file text)
    owner_redact(line "${text}")
    message(NOTICE "${line}")
    file(APPEND "${file}" "${line}\n")
endfunction()

function(owner_utc_stamp out)
    string(TIMESTAMP s "%Y%m%dT%H%M%SZ" UTC)
    set(${out} "${s}" PARENT_SCOPE)
endfunction()

# owner_evidence_dir(<out> <id> <root> <stamp>): creates <root>/<id>/owner-<stamp>[-n] and returns it.
function(owner_evidence_dir out id root stamp)
    if(root STREQUAL "")
        set(root "${OWNER_REPO_ROOT}/.autonomy/evidence")
    endif()
    set(dir "${root}/${id}/owner-${stamp}")
    set(n 1)
    while(EXISTS "${dir}")
        math(EXPR n "${n} + 1")
        set(dir "${root}/${id}/owner-${stamp}-${n}")
    endwhile()
    file(MAKE_DIRECTORY "${dir}")
    set(${out} "${dir}" PARENT_SCOPE)
endfunction()

# Qt bin folder of the configured build (CMakeCache MG_QT_BIN_DIR), or "" when not found.
function(owner_qt_bin out build_dir)
    set(r "")
    if(EXISTS "${build_dir}/CMakeCache.txt")
        file(STRINGS "${build_dir}/CMakeCache.txt" lines REGEX "^MG_QT_BIN_DIR:[A-Z]+=")
        if(lines)
            list(GET lines 0 l)
            string(REGEX REPLACE "^MG_QT_BIN_DIR:[A-Z]+=" "" r "${l}")
        endif()
    endif()
    set(${out} "${r}" PARENT_SCOPE)
endfunction()

if(CMAKE_HOST_WIN32)
    set(OWNER_EXE_SUFFIX ".exe")
    set(OWNER_PATH_SEP ";")
else()
    set(OWNER_EXE_SUFFIX "")
    set(OWNER_PATH_SEP ":")
endif()

# owner_find_runners(<out> <build_dir>): the Release consolidated test runners (mg_core_tests, mg_qt_tests,
# mg_studio_tests) found under the build folder, in that order. Looks only at files; starts no process.
function(owner_find_runners out build_dir)
    set(found "")
    foreach(runner mg_core_tests mg_qt_tests mg_studio_tests)
        set(exe "${build_dir}/Release/${runner}${OWNER_EXE_SUFFIX}")
        if(NOT EXISTS "${exe}" AND IS_DIRECTORY "${build_dir}")
            file(GLOB_RECURSE hits LIST_DIRECTORIES false "${build_dir}/${runner}${OWNER_EXE_SUFFIX}")
            set(exe "")
            foreach(h IN LISTS hits)
                if(h MATCHES "/Release/[^/]+$")
                    set(exe "${h}")
                    break()
                endif()
            endforeach()
        endif()
        if(NOT exe STREQUAL "" AND EXISTS "${exe}")
            list(APPEND found "${exe}")
        endif()
    endforeach()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

# owner_find_program(<out> <build_dir> <name>): the Release runner that holds the test program <name>, or "".
# Runs `<runner> --list` (real runs only; dry runs use owner_find_runners and start nothing).
function(owner_find_program out build_dir name)
    owner_find_runners(runners "${build_dir}")
    set(r "")
    foreach(exe IN LISTS runners)
        execute_process(COMMAND "${exe}" --list OUTPUT_VARIABLE o ERROR_QUIET RESULT_VARIABLE rc TIMEOUT 120)
        string(REPLACE "\r" "" o "${o}")
        string(REPLACE "\n" ";" names "${o}")
        if(name IN_LIST names)
            set(r "${exe}")
            break()
        endif()
    endforeach()
    set(${out} "${r}" PARENT_SCOPE)
endfunction()

# owner_run(<rc_out> <output_out> <timeout_s> <command...>): runs a program, returns its exit code (or the timeout
# text) and its combined output.
function(owner_run rc_out text_out timeout)
    execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT ${timeout})
    set(${rc_out} "${rc}" PARENT_SCOPE)
    set(${text_out} "${o}${e}" PARENT_SCOPE)
endfunction()

# MG-1156 / MG-1090: a scratch REAPER settings file for -cfgfile, seeded so REAPER asks nothing a person would have to
# answer: no splash, no start-up window, no version check (no network), no autosave, and the MIDI File Import answers
# (`midiimport`, the key REAPER stores the dialog's expand-tracks / tempo-map / markers choices and "don't ask again"
# under). The bit layout of `midiimport` is not published; callers pass candidate values and a run that still shows the
# dialog stops at its timeout (status timeout, never a pass). The user's own REAPER settings are never read.
# No plug-in scan (lead, 2026-12-16: a scratch config made REAPER rescan every installed VST3 at start): every plug-in
# search path (VST, VST3/64-bit, CLAP, LV2) points at an empty folder `no-plugins` beside the ini and vst_scan=0; the
# user's plug-in cache is not copied. The import needs no plug-in. REAPER's evaluation reminder is left alone.
function(owner_reaper_scratch_ini path midiimport)
    get_filename_component(dir "${path}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}/no-plugins")
    file(TO_NATIVE_PATH "${dir}/no-plugins" none)
    file(WRITE "${path}" "[REAPER]\nverchk=0\nsplash=0\nshowonstart=0\nautosavemode=0\nautosaveint=0\nundomaxmem=0\n"
                         "vst_scan=0\nvstpath=${none}\nvstpath64=${none}\nclap_path_win64=${none}\nlv2path_win64=${none}\n"
                         "midiimport=${midiimport}\n")
endfunction()

# Default candidates for `midiimport` (expand tracks, tempo map, markers and "don't ask again"; tried in order).
set(OWNER_MIDIIMPORT_CANDIDATES "15;7;23;39;71;135;263;519;1031;2055;4103")
