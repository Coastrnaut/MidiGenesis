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

# MG-1156 / MG-1090: the REAPER settings folder of one run, copied from an operator-supplied template (a working REAPER
# config folder, for example Music's a21 setup/cfg; lead, 2026-12-16: a fresh scratch config never ran the Lua, with or
# without plug-in paths). The template is copied whole, recursively, into `dst`, except licence and credential files
# (any *.rk file and any file whose name contains "license" or "licence"), which are skipped and listed. Plug-in paths
# and caches are copied unchanged. In the copied reaper.ini:
#   - every key that opens or points at a project, a project template or a render/save path is removed, with its value
#     (lastproject, projecttabs, projecttab<N>, recent<N>, lastrenderpath<N>, lastcwd, defrenderpath, autosavedir,
#     loadlastproj, newprojtmpl, saveundostatesproj; lead, 2026-12-16: Music's template pointed at the frozen
#     kit-funk2.RPP), so nothing can reopen and none of those paths reaches the run folder;
#   - autosavemode, autosaveint and autosaveonrender are 0 (nothing is ever saved);
#   - `midiimport` (the MIDI File Import answers under test; its bit layout is not published) and `defsavepath` (the
#     run's own out folder) are set.
# Results:
#   <files_out>   JSON array [{"name": <relative path>, "sha256": <of the template file>}] of the copied files
#   <skipped_out> JSON array of the skipped relative paths
# Returns with <files_out> set to "ERROR: <reason>" when the template has no reaper.ini.
function(owner_reaper_config_from_template template dst midiimport outdir files_out skipped_out)
    if(NOT EXISTS "${template}/reaper.ini")
        set(${files_out} "ERROR: TEMPLATE_CONFIG has no reaper.ini" PARENT_SCOPE)
        return()
    endif()
    file(GLOB_RECURSE rels LIST_DIRECTORIES false RELATIVE "${template}" "${template}/*")
    list(SORT rels)
    set(files "")
    set(skipped "")
    foreach(rel IN LISTS rels)
        get_filename_component(base "${rel}" NAME)
        string(TOLOWER "${base}" lower)
        owner_json_string(jn "${rel}")
        if(lower MATCHES "\\.rk$" OR lower MATCHES "licen[cs]e")
            if(NOT skipped STREQUAL "")
                string(APPEND skipped ", ")
            endif()
            string(APPEND skipped "${jn}")
            continue()
        endif()
        get_filename_component(sub "${dst}/${rel}" DIRECTORY)
        file(MAKE_DIRECTORY "${sub}")
        file(COPY_FILE "${template}/${rel}" "${dst}/${rel}")
        file(SHA256 "${template}/${rel}" sha)
        if(NOT files STREQUAL "")
            string(APPEND files ", ")
        endif()
        string(APPEND files "{\"name\": ${jn}, \"sha256\": \"${sha}\"}")
    endforeach()
    file(READ "${dst}/reaper.ini" ini)
    string(REGEX REPLACE "(^|\n)(lastproject|projecttabs|projecttab[0-9]+|recent[0-9]+|lastrenderpath[0-9]*|lastcwd|defsavepath|defrenderpath|autosavedir|autosavemode|autosaveint|autosaveonrender|loadlastproj|newprojtmpl|saveundostatesproj)=[^\n]*"
           "\\1" ini "${ini}")
    string(REGEX REPLACE "\n(\r?\n)+" "\n" ini "${ini}")
    file(TO_NATIVE_PATH "${outdir}" out_native)
    _owner_ini_set(ini "autosavemode" "0")
    _owner_ini_set(ini "autosaveint" "0")
    _owner_ini_set(ini "autosaveonrender" "0")
    _owner_ini_set(ini "midiimport" "${midiimport}")
    _owner_ini_set(ini "defsavepath" "${out_native}")
    file(WRITE "${dst}/reaper.ini" "${ini}")
    set(${files_out} "[${files}]" PARENT_SCOPE)
    set(${skipped_out} "[${skipped}]" PARENT_SCOPE)
endfunction()

# MG-1156: one entry "<relative path>|<bytes>|<time of the last change>" for each file below `dir`, sorted; empty when there is
# no such folder. No file is opened.
function(owner_folder_stamp dir out)
    set(stamp "")
    if(IS_DIRECTORY "${dir}")
        file(GLOB_RECURSE rels LIST_DIRECTORIES false RELATIVE "${dir}" "${dir}/*")
        list(SORT rels)
        foreach(rel IN LISTS rels)
            file(SIZE "${dir}/${rel}" bytes)
            file(TIMESTAMP "${dir}/${rel}" changed "%s" UTC)
            list(APPEND stamp "${rel}|${bytes}|${changed}")
        endforeach()
    endif()
    set(${out} "${stamp}" PARENT_SCOPE)
endfunction()

# MG-1156: the file names of stamp `after` that are new, changed or gone since stamp `before`, as JSON strings with commas.
function(owner_stamp_changes before after out)
    set(names "")
    foreach(entry IN LISTS before)
        if(NOT entry IN_LIST after)
            list(APPEND names "${entry}")
        endif()
    endforeach()
    foreach(entry IN LISTS after)
        if(NOT entry IN_LIST before)
            list(APPEND names "${entry}")
        endif()
    endforeach()
    list(TRANSFORM names REPLACE "\\|[0-9]*\\|[0-9]*$" "")
    list(REMOVE_DUPLICATES names)
    set(json "")
    foreach(name IN LISTS names)
        owner_json_string(quoted "${name}")
        list(APPEND json "${quoted}")
    endforeach()
    list(JOIN json ", " json)
    set(${out} "${json}" PARENT_SCOPE)
endfunction()

# Sets KEY=VALUE in the [REAPER] section of the ini text in variable `var`: replaces an existing line, else inserts one
# right after the section header (any case), keeping the file's line ending.
function(_owner_ini_set var key value)
    set(ini "${${var}}")
    set(nl "\n")
    if(ini MATCHES "\r\n")
        set(nl "\r\n")
    endif()
    string(REGEX MATCH "(^|\n)${key}=[^\r\n]*" old "${ini}")
    if(NOT old STREQUAL "")
        # Literal replace (a value may hold backslashes, which a regex replacement would read as escapes).
        string(FIND "${ini}" "${old}" pos)
        string(LENGTH "${old}" len)
        string(SUBSTRING "${ini}" 0 ${pos} head)
        math(EXPR after "${pos} + ${len}")
        string(SUBSTRING "${ini}" ${after} -1 tail)
        if(old MATCHES "^\n")
            set(ini "${head}\n${key}=${value}${tail}")
        else()
            set(ini "${head}${key}=${value}${tail}")
        endif()
    else()
        string(TOLOWER "${ini}" lower)
        string(FIND "${lower}" "[reaper]" at)
        if(at LESS 0)
            set(ini "[REAPER]${nl}${key}=${value}${nl}${ini}")
        else()
            string(SUBSTRING "${ini}" ${at} -1 rest)
            string(FIND "${rest}" "\n" eol)
            if(eol LESS 0)
                set(ini "${ini}${nl}${key}=${value}${nl}")
            else()
                math(EXPR cut "${at} + ${eol} + 1")
                string(SUBSTRING "${ini}" 0 ${cut} head)
                string(SUBSTRING "${ini}" ${cut} -1 tail)
                set(ini "${head}${key}=${value}${nl}${tail}")
            endif()
        endif()
    endif()
    set(${var} "${ini}" PARENT_SCOPE)
endfunction()

# Default candidates for `midiimport` (expand tracks, tempo map, markers and "don't ask again"; tried in order).
set(OWNER_MIDIIMPORT_CANDIDATES "15;7;23;39;71;135;263;519;1031;2055;4103")
