# Guarded worktree cleanup (MG-1836): removes an agent worktree only after every experiment song listed in a song index
# under it (MG-3456) is confirmed in the backup (MG-1807) by size and SHA-256.
#
#   cmake -DWORKTREE=<worktree folder> -DBACKUP=<backup folder> -DCHECK=<path of mg_repo_check> [-DGIT=<git>]
#         -P cmake/worktree_cleanup.cmake
#
# Runs `mg_repo_check song-backup-guard --worktree WORKTREE --backup BACKUP`. Only when it exits 0 does it run the
# normal removal `git worktree remove WORKTREE` (never --force) from the main checkout that owns the worktree; on any
# other exit it prints the guard's lines and stops with the guard's exit, removing nothing. When git refuses the normal
# removal (uncommitted or untracked changes, for example) it prints `REFUSED remove_refused` and exits 2.
# Exit codes: 0 removed; 1 a listed song is absent from the backup or differs (every one named); 2 refused.
# The backup is only read. Nothing outside WORKTREE is removed. No network.
# Contract: specs/1836-mg-1836-song-workspace-operator-persist/contracts/cleanup.md. Test:
# CTest repo_check.cleanup_requires_song_backup.
cmake_minimum_required(VERSION 3.25)

function(refuse text)
    message("REFUSED ${text}")
    cmake_language(EXIT 2)
endfunction()

foreach(var WORKTREE BACKUP CHECK)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        refuse("bad_args (-D${var} is required)")
    endif()
endforeach()
if(NOT DEFINED GIT OR GIT STREQUAL "")
    find_program(GIT NAMES git)
    if(NOT GIT)
        refuse("bad_args (git not found; pass -DGIT)")
    endif()
endif()

execute_process(COMMAND "${CHECK}" song-backup-guard --worktree "${WORKTREE}" --backup "${BACKUP}"
    RESULT_VARIABLE guard_exit OUTPUT_VARIABLE guard_out ERROR_VARIABLE guard_out)
string(STRIP "${guard_out}" guard_out)
if(NOT guard_out STREQUAL "")
    message("${guard_out}")
endif()
if(NOT guard_exit STREQUAL "0")
    if(guard_exit STREQUAL "1")
        message("worktree_cleanup: stopped; ${WORKTREE} was not removed")
        cmake_language(EXIT 1)
    endif()
    message("worktree_cleanup: refused; ${WORKTREE} was not removed")
    cmake_language(EXIT 2)
endif()

# The main checkout that owns the worktree: the parent of its common git folder.
execute_process(COMMAND "${GIT}" -C "${WORKTREE}" rev-parse --path-format=absolute --git-common-dir
    RESULT_VARIABLE rc OUTPUT_VARIABLE common ERROR_VARIABLE err OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT rc EQUAL 0 OR common STREQUAL "")
    refuse("remove_refused (not a git worktree: ${err})")
endif()
get_filename_component(main_checkout "${common}" DIRECTORY)
execute_process(COMMAND "${GIT}" -C "${main_checkout}" worktree remove "${WORKTREE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    string(STRIP "${err}" err)
    refuse("remove_refused (${err})")
endif()
message("worktree_cleanup: removed ${WORKTREE}")
