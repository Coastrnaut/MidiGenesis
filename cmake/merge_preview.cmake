# Merge preview before a join (owner decision 446, dialogue A, item A4 / P3; build engineer 2026-12-23).
#
#   cmake -DTIP=<ref> -DREADY=<file> -DOUT=<file.tsv> [-DREPO=<repo>] [-DPAIRS=ON|OFF] [-DGIT=<git>] -P cmake/merge_preview.cmake
#
# READY names the branches waiting to join, one ref per line (empty lines and lines starting with # are skipped).
# For each of them the script asks git what a merge into TIP would give (`git merge-tree --write-tree`), and with
# PAIRS=ON (the default) also for every pair of ready branches, so two parts that collide with each other are found
# before either joins. Nothing is built and no token is taken.
#
# OUT is a tab-separated table with a header line and one row per merge:
#   left  right  left_sha  right_sha  result  files
# result is clean, conflict or error; files lists the conflicting paths, separated by spaces (empty when clean).
# The script prints one line per merge and a last line "merge preview: N merges, C conflicts, E errors".
#
# Exit codes: 0 every merge is clean, 1 at least one conflict (and no error), 2 an error: an unknown ref, git failed,
# a merge took longer than 30 s, or the whole run more than 120 s. A usage error also exits 2, before any merge.
#
# Writes: only OUT. `git merge-tree --write-tree` stores the merged trees as loose objects in the repository's object
# store; it moves no ref and touches no index or work tree, so it is safe while others work in the same repository.
# Portable rule: standard CMake only (execute_process); no shell.

cmake_minimum_required(VERSION 3.29)

function(_mp_usage msg)
    message("merge preview: usage error: ${msg}")
    cmake_language(EXIT 2)
endfunction()

foreach(_v TIP READY OUT)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        _mp_usage("-D${_v} is required")
    endif()
endforeach()
if(NOT DEFINED REPO)
    set(REPO "${CMAKE_CURRENT_LIST_DIR}/..")
endif()
if(NOT DEFINED PAIRS)
    set(PAIRS ON)
endif()
if(NOT DEFINED GIT)
    find_program(GIT git)
    if(NOT GIT)
        _mp_usage("git not found (pass -DGIT=<git>)")
    endif()
endif()
if(NOT EXISTS "${READY}")
    _mp_usage("ready list ${READY} not found")
endif()

string(TIMESTAMP _mp_start "%s" UTC)

# _mp_sha(out ref): the commit a ref names, or empty
function(_mp_sha out ref)
    execute_process(COMMAND "${GIT}" -C "${REPO}" rev-parse --verify --quiet "${ref}^{commit}"
        RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 30)
    if(NOT r EQUAL 0)
        set(o "")
    endif()
    set(${out} "${o}" PARENT_SCOPE)
endfunction()

file(STRINGS "${READY}" _mp_lines ENCODING UTF-8)
set(_mp_ready "")
foreach(_l IN LISTS _mp_lines)
    string(STRIP "${_l}" _l)
    if(_l STREQUAL "" OR _l MATCHES "^#")
        continue()
    endif()
    list(APPEND _mp_ready "${_l}")
endforeach()
if(_mp_ready STREQUAL "")
    _mp_usage("the ready list ${READY} names no branch")
endif()

set(_mp_rows "left\tright\tleft_sha\tright_sha\tresult\tfiles\n")
set(_mp_n 0)
set(_mp_conflicts 0)
set(_mp_errors 0)

# _mp_merge(left right): one merge, one row
macro(_mp_merge left right)
    math(EXPR _mp_n "${_mp_n} + 1")
    _mp_sha(_ls "${left}")
    _mp_sha(_rs "${right}")
    set(_files "")
    string(TIMESTAMP _now "%s" UTC)
    math(EXPR _spent "${_now} - ${_mp_start}")
    if(_ls STREQUAL "" OR _rs STREQUAL "")
        set(_res error)
        set(_files "unknown ref")
    elseif(_spent GREATER 120)
        set(_res error)
        set(_files "not run: the whole preview passed 120 s")
    else()
        execute_process(COMMAND "${GIT}" -C "${REPO}" merge-tree --write-tree --name-only --no-messages "${_ls}" "${_rs}"
            RESULT_VARIABLE _r OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 30)
        string(REPLACE "\r" "" _o "${_o}")
        string(REPLACE "\n" ";" _o "${_o}")
        list(REMOVE_ITEM _o "")
        if(_r STREQUAL "0")
            set(_res clean)
        elseif(_r STREQUAL "1")
            set(_res conflict)
            list(REMOVE_AT _o 0)  # the first line is the merged tree's id
            list(REMOVE_DUPLICATES _o)
            list(JOIN _o " " _files)
        else()
            set(_res error)
            string(STRIP "${_e}" _e)
            string(REPLACE "\n" " " _files "git exit ${_r}: ${_e}")
        endif()
    endif()
    if(_res STREQUAL "conflict")
        math(EXPR _mp_conflicts "${_mp_conflicts} + 1")
    elseif(_res STREQUAL "error")
        math(EXPR _mp_errors "${_mp_errors} + 1")
    endif()
    string(SUBSTRING "${_ls}" 0 12 _l12)
    string(SUBSTRING "${_rs}" 0 12 _r12)
    string(APPEND _mp_rows "${left}\t${right}\t${_ls}\t${_rs}\t${_res}\t${_files}\n")
    message("${_res}\t${left} (${_l12}) + ${right} (${_r12})\t${_files}")
endmacro()

foreach(_b IN LISTS _mp_ready)
    _mp_merge("${TIP}" "${_b}")
endforeach()
if(PAIRS)
    list(LENGTH _mp_ready _mp_count)
    math(EXPR _mp_last "${_mp_count} - 1")
    if(_mp_last GREATER 0)
        foreach(_i RANGE 0 ${_mp_last})
            math(EXPR _j_first "${_i} + 1")
            if(_j_first GREATER _mp_last)
                break()
            endif()
            foreach(_j RANGE ${_j_first} ${_mp_last})
                list(GET _mp_ready ${_i} _a)
                list(GET _mp_ready ${_j} _b)
                _mp_merge("${_a}" "${_b}")
            endforeach()
        endforeach()
    endif()
endif()

file(WRITE "${OUT}" "${_mp_rows}")
message("merge preview: ${_mp_n} merges, ${_mp_conflicts} conflicts, ${_mp_errors} errors (table: ${OUT})")
if(_mp_errors GREATER 0)
    cmake_language(EXIT 2)
elseif(_mp_conflicts GREATER 0)
    cmake_language(EXIT 1)
endif()
