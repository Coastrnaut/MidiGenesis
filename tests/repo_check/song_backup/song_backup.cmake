# MG-1836 end-to-end test of the guarded worktree cleanup (CTest repo_check.cleanup_requires_song_backup).
#
#   cmake -DCHECK=<mg_repo_check> -DROOT=<source root> -DWORK=<empty work folder> [-DGIT=<git>] -P song_backup.cmake
#
# In WORK (removed first and at the end) a temporary git repository whose .gitignore ignores out/, so the songs are in no
# index, as in a real agent worktree. Each case adds a worktree holding out/experiments/E01/songs/index.csv and three
# synthetic .mid files, and a backup folder, then runs cmake/worktree_cleanup.cmake:
#   absent       one song missing from the backup     -> exit 1, that song named, worktree byte-identical
#   changed      one backed-up song with other bytes  -> exit 1, "sha256 differs", worktree byte-identical
#   several      one absent and one changed           -> exit 1, both named
#   all          every song backed up                 -> exit 0, "OK 3 songs", worktree removed
#   noindex      no song index                        -> exit 0, "OK 0 songs", worktree removed
#   uncommitted  a tracked file changed, all backed up -> exit 2, "REFUSED remove_refused", worktree kept (never forced)
# The backup's files and hashes are identical before and after every case. Git runs with -c user.name/-c user.email and
# no global or system configuration. No network. Prints "cleanup_requires_song_backup: OK".
cmake_minimum_required(VERSION 3.25)

foreach(var CHECK ROOT WORK)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "song_backup: -D${var} is required")
    endif()
endforeach()
if(NOT DEFINED GIT OR GIT STREQUAL "")
    find_program(GIT NAMES git REQUIRED)
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/repo")
file(WRITE "${WORK}/empty.gitconfig" "")
set(ENV{GIT_CONFIG_NOSYSTEM} 1)
set(ENV{GIT_CONFIG_GLOBAL} "${WORK}/empty.gitconfig")

function(git)
    execute_process(COMMAND "${GIT}" -c user.name=test -c user.email=test@invalid -c commit.gpgsign=false
                            -c core.autocrlf=false ${ARGN}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "song_backup: git ${ARGN} failed: ${err}")
    endif()
endfunction()

git(-C "${WORK}/repo" init -q)
file(WRITE "${WORK}/repo/README.txt" "test repository\n")
file(WRITE "${WORK}/repo/.gitignore" "out/\n")
git(-C "${WORK}/repo" add README.txt .gitignore)
git(-C "${WORK}/repo" commit -q -m base)

set(entry "out/experiments/E01")
set(songs "a.mid" "b.mid" "c.mid")
set(body_a "MThd-song-a")
set(body_b "MThd-song-bb")
set(body_c "MThd-song-ccc")

# Lists every file under dir (the worktree's .git file excepted) as rel=sha256, sorted.
function(snapshot dir result)
    set(rows "")
    if(EXISTS "${dir}")
        file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${dir}" "${dir}/*")
        list(SORT files)
        foreach(f IN LISTS files)
            if(f STREQUAL ".git")
                continue()
            endif()
            file(SHA256 "${dir}/${f}" h)
            list(APPEND rows "${f}=${h}")
        endforeach()
    endif()
    set(${result} "${rows}" PARENT_SCOPE)
endfunction()

# Makes worktree wt-<name> and backup bk-<name>. with_index OFF leaves the songs and the index out.
function(make_case name with_index)
    set(wt "${WORK}/wt-${name}")
    set(bk "${WORK}/bk-${name}")
    git(-C "${WORK}/repo" worktree add -q --detach "${wt}")
    file(MAKE_DIRECTORY "${bk}")
    if(with_index)
        set(index "path,sha256,bytes\n")
        foreach(song IN LISTS songs)
            string(REGEX REPLACE "\\.mid$" "" key "${song}")
            file(WRITE "${wt}/${entry}/songs/${song}" "${body_${key}}")
            file(WRITE "${bk}/${entry}/songs/${song}" "${body_${key}}")
            file(SHA256 "${wt}/${entry}/songs/${song}" h)
            file(SIZE "${wt}/${entry}/songs/${song}" n)
            string(APPEND index "songs/${song},${h},${n}\n")
        endforeach()
        file(WRITE "${wt}/${entry}/songs/index.csv" "${index}")
    else()
        file(WRITE "${wt}/out/notes.txt" "no songs here\n")
    endif()
endfunction()

set(failures "")

# Runs the cleanup on case <name>; sets rc and out in the caller.
macro(run_cleanup name)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DWORKTREE=${WORK}/wt-${name}" "-DBACKUP=${WORK}/bk-${name}"
                            "-DCHECK=${CHECK}" "-DGIT=${GIT}" -P "${ROOT}/cmake/worktree_cleanup.cmake"
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
    message(STATUS "case ${name}: exit ${rc}\n${out}")
endmacro()

# Expects: exit code, each needle in the output, and whether the worktree must be kept byte-identical or removed.
macro(check_case name want_rc keep)
    snapshot("${WORK}/wt-${name}" wt_before)
    snapshot("${WORK}/bk-${name}" bk_before)
    run_cleanup(${name})
    snapshot("${WORK}/wt-${name}" wt_after)
    snapshot("${WORK}/bk-${name}" bk_after)
    if(NOT rc STREQUAL "${want_rc}")
        list(APPEND failures "${name}: exit ${rc}, expected ${want_rc}")
    endif()
    foreach(needle IN ITEMS ${ARGN})
        string(FIND "${out}" "${needle}" at)
        if(at EQUAL -1)
            list(APPEND failures "${name}: output lacks '${needle}'")
        endif()
    endforeach()
    if(NOT bk_before STREQUAL bk_after)
        list(APPEND failures "${name}: the backup changed")
    endif()
    if(${keep})
        if(NOT EXISTS "${WORK}/wt-${name}" OR NOT wt_before STREQUAL wt_after)
            list(APPEND failures "${name}: the worktree was removed or changed")
        endif()
    elseif(EXISTS "${WORK}/wt-${name}")
        list(APPEND failures "${name}: the worktree still exists")
    endif()
endmacro()

set(c_rel "${entry}/songs/c.mid")
set(a_rel "${entry}/songs/a.mid")

make_case(absent ON)
file(REMOVE "${WORK}/bk-absent/${c_rel}")
check_case(absent 1 ON "MISSING ${c_rel} absent")
string(FIND "${out}" "MISSING ${a_rel}" at)
if(NOT at EQUAL -1)
    list(APPEND failures "absent: a backed-up song was named")
endif()

make_case(changed ON)
file(WRITE "${WORK}/bk-changed/${c_rel}" "MThd-song-xyz")  # same size, other bytes
check_case(changed 1 ON "MISSING ${c_rel} sha256 differs")

make_case(several ON)
file(REMOVE "${WORK}/bk-several/${c_rel}")
file(WRITE "${WORK}/bk-several/${a_rel}" "other")
check_case(several 1 ON "MISSING ${c_rel} absent" "MISSING ${a_rel} sha256 differs")

make_case(all ON)
check_case(all 0 OFF "song backup guard: OK 3 songs in 1 indexes" "worktree_cleanup: removed")

make_case(noindex OFF)
check_case(noindex 0 OFF "song backup guard: OK 0 songs in 0 indexes")

make_case(uncommitted ON)
file(APPEND "${WORK}/wt-uncommitted/README.txt" "an uncommitted change\n")
check_case(uncommitted 2 ON "REFUSED remove_refused")

file(REMOVE_RECURSE "${WORK}")
if(failures)
    string(REPLACE ";" "\n  " text "${failures}")
    message(FATAL_ERROR "cleanup_requires_song_backup: FAILED\n  ${text}")
endif()
message("cleanup_requires_song_backup: OK (6 cases)")
