# Shared helpers for the MG-842 (R6-266) slot tests: private scratch git repositories under the build tree with a copy
# of cmake/agent_slot.cmake and a tiny configure preset. The real .claude/worktrees slots are never touched.
cmake_minimum_required(VERSION 3.25)
set(failures 0)
find_program(GIT git REQUIRED)

# Fixed identity and dates: commit ids are reproducible and no user configuration is needed.
set(ENV{GIT_AUTHOR_NAME} fixture)
set(ENV{GIT_AUTHOR_EMAIL} fixture@example.invalid)
set(ENV{GIT_COMMITTER_NAME} fixture)
set(ENV{GIT_COMMITTER_EMAIL} fixture@example.invalid)
set(ENV{GIT_AUTHOR_DATE} "2026-12-04T00:00:00Z")
set(ENV{GIT_COMMITTER_DATE} "2026-12-04T00:00:00Z")

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(_ok ON)\nelse()\n set(_ok OFF)\nendif()")
    if(_ok)
        message("PASS ${msg}")
    else()
        message("FAIL ${msg}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    endif()
endfunction()

function(git_in dir)
    execute_process(COMMAND "${GIT}" -c core.autocrlf=false -c commit.gpgsign=false ${ARGN}
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} failed: ${err}")
    endif()
endfunction()

function(git_out dir out)
    execute_process(COMMAND "${GIT}" ${ARGN} WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_VARIABLE o
                    ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(${out} "${o}" PARENT_SCOPE)
endfunction()

# new_repo(<dir>): main with the slot script, a NONE-language project and a `slotprobe` configure preset that writes
# build/windows-msvc (so `list` reports the slot as built).
function(new_repo dir)
    file(REMOVE_RECURSE "${dir}")
    file(MAKE_DIRECTORY "${dir}/cmake")
    if(EXISTS "${ROOT}/cmake/agent_slot.cmake")
        file(COPY "${ROOT}/cmake/agent_slot.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" DESTINATION "${dir}/cmake")
    endif()
    file(WRITE "${dir}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)\nproject(slotprobe NONE)\n")
    file(WRITE "${dir}/CMakePresets.json" [=[{
  "version": 6,
  "configurePresets": [
    { "name": "slotprobe", "binaryDir": "${sourceDir}/build/windows-msvc" },
    { "name": "slotbroken", "binaryDir": "${sourceDir}/build/broken", "cacheVariables": { "SLOTPROBE_FAIL": "ON" } }
  ]
}
]=])
    file(APPEND "${dir}/CMakeLists.txt" "if(SLOTPROBE_FAIL)\n  message(FATAL_ERROR \"planted configure failure\")\nendif()\n")
    file(WRITE "${dir}/.gitignore" ".claude/\nbuild/\n")
    file(WRITE "${dir}/file.txt" "one\n")
    git_in("${dir}" init -q -b main)
    git_in("${dir}" add -A)
    git_in("${dir}" commit -q -m c1)
endfunction()

# slot(<dir> <out_rc> <out_stdout> <out_stderr> <-D args...>): runs the slot script in <dir>; write "|" for ";".
function(slot dir out_rc out_o out_e)
    set(args "")
    foreach(a IN LISTS ARGN)
        # "|" stands for a list separator inside one -D value (PREMERGE_COMMAND)
        string(REPLACE "|" "\;" a "${a}")
        list(APPEND args "-D${a}")
    endforeach()
    execute_process(COMMAND "${CMAKE_COMMAND}" ${args} -P "${dir}/cmake/agent_slot.cmake"
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    # FATAL_ERROR messages are wrapped at about 80 columns: join wrapped lines so messages match as one line
    string(REGEX REPLACE "[\r\n]+  +" " " e "${e}")
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_o} "${o}" PARENT_SCOPE)
    set(${out_e} "${e}" PARENT_SCOPE)
endfunction()

# state(<dir> <n> <out>): "<branch or HEAD> <commit> <clean|DIRTY>" of slot n, or "absent".
function(state dir n out)
    set(p "${dir}/.claude/worktrees/slot-${n}")
    if(NOT EXISTS "${p}")
        set(${out} "absent" PARENT_SCOPE)
        return()
    endif()
    git_out("${p}" b rev-parse --abbrev-ref HEAD)
    git_out("${p}" h rev-parse HEAD)
    git_out("${p}" s status --porcelain --untracked-files=normal)
    if(s STREQUAL "")
        set(c clean)
    else()
        set(c DIRTY)
    endif()
    set(${out} "${b} ${h} ${c}" PARENT_SCOPE)
endfunction()

function(worktree_count dir out)
    git_out("${dir}" wl worktree list --porcelain)
    string(REGEX MATCHALL "(^|\n)worktree " m "${wl}")
    list(LENGTH m n)
    set(${out} ${n} PARENT_SCOPE)
endfunction()

function(finish name)
    if(failures EQUAL 0)
        message("${name}: OK")
    else()
        message("${name}: ${failures} failure(s)")
        message(FATAL_ERROR "${name} failed")
    endif()
endfunction()
