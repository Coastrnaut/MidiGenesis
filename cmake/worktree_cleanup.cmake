# Guarded worktree cleanup (MG-1836, MG-4730): removes a worktree only when no song would be lost with it. A song is safe
# when Git has exactly its bytes in a commit that a branch or tag keeps, or when the backup (MG-1807) has them at the same
# path (SHA-256). It doesn't matter whether the song is tracked, untracked or ignored, or listed in a song index (MG-3456).
#
#   cmake -DWORKTREE=<worktree folder> -DBACKUP=<backup folder> -DCHECK=<path of mg_repo_check> [-DGIT=<git>]
#         -P cmake/worktree_cleanup.cmake
#   cmake -DCHECK_ONLY=ON -DWORKTREE=<worktree folder> [-DBACKUP=<backup folder>] -DCHECK=<path of mg_repo_check> ...
#
# CHECK_ONLY gives the same answer and removes nothing. Everything that removes a worktree by itself calls it first and
# keeps the worktree on any answer other than 0, also with `git worktree remove --force`. Without BACKUP each song that
# isn't in Git counts as absent.
#
# Runs `mg_repo_check song-backup-guard` once, with Git's list of the songs in the commit that stays. Folders and song files
# with a closed name are never opened or named: Git says yes or no whether it has all of them. Only when everything is
# safe does it run the normal removal `git worktree remove WORKTREE` (never --force) from the main checkout that owns the
# worktree. When git refuses it (uncommitted or untracked changes, for example): `REFUSED remove_refused`. When git says
# that it is done and the folder is still there (git leaves a junction where it is): `REFUSED remove_incomplete`.
# Exit codes: 0 removed, or safe with CHECK_ONLY; 1 a song isn't safe (every one named); 2 refused.
# The backup is only read. Nothing outside WORKTREE is removed, except this script's own temporary folder. No network.
# Contracts: specs/1836-mg-1836-song-workspace-operator-persist/contracts/cleanup.md and
# specs/4730-mg-4730-unindexed-songs-block-worktree-removal/contracts/guard.md. Tests:
# CTest repo_check.cleanup_requires_song_backup and repo_check.cleanup_unindexed_songs.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/song_folders.cmake")

set(tmp "")
function(clean_up)
    if(NOT tmp STREQUAL "")
        file(REMOVE_RECURSE "${tmp}")
    endif()
endfunction()
function(refuse text)
    clean_up()
    message("REFUSED ${text}")
    cmake_language(EXIT 2)
endfunction()

set(needed WORKTREE CHECK)
if(NOT CHECK_ONLY)
    list(APPEND needed BACKUP)
endif()
foreach(var IN LISTS needed)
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

foreach(base "$ENV{TEMP}" "$ENV{TMPDIR}" "/tmp")
    if(NOT base STREQUAL "" AND IS_DIRECTORY "${base}")
        file(TO_CMAKE_PATH "${base}" base)
        string(RANDOM LENGTH 12 name)
        set(tmp "${base}/mg-worktree-check-${name}")
        break()
    endif()
endforeach()
if(tmp STREQUAL "")
    refuse("bad_args (no temporary folder)")
endif()
file(MAKE_DIRECTORY "${tmp}")

# ask(<out> <rc> <git arguments...>): runs git in the worktree; it writes nothing there, not even its index.
function(ask out rc)
    execute_process(COMMAND "${GIT}" --no-optional-locks -C "${WORKTREE}" ${ARGN}
        RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(${out} "${o}" PARENT_SCOPE)
    set(${rc} "${r}" PARENT_SCOPE)
endfunction()

# The commit that stays when the worktree goes: its own when a branch or tag contains it, otherwise the nearest ancestor
# that one of them contains. Empty when the folder isn't a worktree of its own; then no song counts as in Git.
set(commit "")
ask(top rc rev-parse --show-toplevel)
if(rc EQUAL 0 AND NOT top STREQUAL "")
    file(REAL_PATH "${top}" top)
    file(REAL_PATH "${WORKTREE}" own)
    if(CMAKE_HOST_WIN32)
        string(TOLOWER "${top}" top)
        string(TOLOWER "${own}" own)
    endif()
    ask(head rc rev-parse --verify --quiet "HEAD^{commit}")
    if(rc EQUAL 0 AND top STREQUAL own)
        ask(ref rc for-each-ref --count=1 --contains "${head}" refs/heads refs/remotes refs/tags)
        if(rc EQUAL 0 AND NOT ref STREQUAL "")
            set(commit "${head}")
        else()
            ask(lines rc rev-list --boundary --topo-order "${head}" --not --branches --remotes --tags)
            if(rc EQUAL 0 AND lines MATCHES "(^|\n)-([0-9a-f]+)")
                set(commit "${CMAKE_MATCH_2}")
            endif()
        endif()
    endif()
endif()

get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}" DIRECTORY)  # the check needs one; it may be called from any folder
set(args song-backup-guard --root "${root}" --worktree "${WORKTREE}" --closed-out "${tmp}/closed.txt")
if(NOT DEFINED BACKUP OR BACKUP STREQUAL "")
    list(APPEND args --no-backup)
else()
    list(APPEND args --backup "${BACKUP}")
endif()
string(REPLACE ";" "," names "${MG_TEST_OUTPUT_FOLDERS}")
list(APPEND args --test-output "${names}")
if(NOT commit STREQUAL "")
    # All songs and song indexes of the commit, as the difference to Git's empty tree. Closed names aren't asked for.
    set(paths ":(top)songs/index.csv" ":(top)*/songs/index.csv")
    foreach(ending IN LISTS MG_SONG_ENDINGS)
        list(APPEND paths ":(top,icase)*.${ending}")
    endforeach()
    execute_process(COMMAND "${GIT}" --no-optional-locks -C "${WORKTREE}" diff-tree -r -z --no-renames
                            4b825dc642cb6eb9a060e54bf8d69288fbee4904 "${commit}" -- ${paths} ":(top,exclude,icase)*holdout*"
        RESULT_VARIABLE rc OUTPUT_FILE "${tmp}/tracked" ERROR_QUIET)
    if(rc EQUAL 0)
        list(APPEND args --tracked "${tmp}/tracked")
    endif()
endif()
execute_process(COMMAND "${CHECK}" ${args}
    RESULT_VARIABLE guard_exit OUTPUT_VARIABLE guard_out ERROR_VARIABLE guard_out)
string(STRIP "${guard_out}" guard_out)
# A program from before MG-4730 doesn't know Git's list: it refuses every worktree for a song index that Git keeps, and its
# reason names the wrong cause. A program of today writes the list of closed names for an empty folder; an old one can't.
if(guard_exit MATCHES "^[0-9]+$" AND NOT EXISTS "${tmp}/closed.txt")
    file(MAKE_DIRECTORY "${tmp}/empty")
    execute_process(COMMAND "${CHECK}" song-backup-guard --root "${root}" --worktree "${tmp}/empty" --no-backup
                            --closed-out "${tmp}/probe.txt"
        RESULT_VARIABLE probe_exit OUTPUT_QUIET ERROR_QUIET)
    if(NOT EXISTS "${tmp}/probe.txt")
        set(guard_out "REFUSED check_failed (${CHECK} is too old for this check; build mg_repo_check from the current source)")
        set(guard_exit 2)
    endif()
endif()
if(NOT guard_out STREQUAL "")
    message("${guard_out}")
elseif(NOT guard_exit STREQUAL "0")
    message("REFUSED check_failed (${CHECK}: ${guard_exit})")
endif()
if(guard_exit STREQUAL "0" AND NOT EXISTS "${tmp}/closed.txt")  # never believe an exit 0 without the list
    message("REFUSED check_failed (${CHECK} gave no list of closed names)")
    set(guard_exit 2)
endif()

# Does Git have all of each closed entry? Untracked: no, and git isn't asked to look into it. Otherwise nothing in it may be
# hidden from git's look, differ from the commit, or be unknown to git. Only yes or no is used of what git says.
if(EXISTS "${tmp}/closed.txt")
    file(STRINGS "${tmp}/closed.txt" closed ENCODING UTF-8)
    foreach(entry IN LISTS closed)
        set(all_in_git OFF)
        if(NOT commit STREQUAL "")
            set(path ":(top,literal)${entry}")
            ask(known rc ls-files -v -- "${path}")
            if(rc EQUAL 0 AND NOT known STREQUAL "" AND NOT "\n${known}" MATCHES "\n[^H]")
                ask(ignored rc diff --quiet --no-ext-diff --ignore-submodules=none "${commit}" -- "${path}")
                if(rc EQUAL 0)
                    ask(others rc ls-files --others -- "${path}")
                    if(rc EQUAL 0 AND others STREQUAL "")
                        set(all_in_git ON)
                    endif()
                endif()
            endif()
        endif()
        if(NOT all_in_git)
            message("REFUSED closed_name (this worktree holds a folder or song file that may not be opened, and Git doesn't "
                    "have all of it; it was not looked at)")
            set(guard_exit 2)
            break()
        endif()
    endforeach()
endif()
clean_up()

if(NOT guard_exit STREQUAL "0")
    if(guard_out MATCHES "MISSING ")
        message("Copy the named files to the same path in the backup, then run the cleanup again.")
    endif()
    if(guard_exit STREQUAL "1")
        message("worktree_cleanup: stopped; ${WORKTREE} was not removed")
        cmake_language(EXIT 1)
    endif()
    message("worktree_cleanup: refused; ${WORKTREE} was not removed")
    cmake_language(EXIT 2)
endif()
if(CHECK_ONLY)
    message("worktree_cleanup: safe to remove ${WORKTREE} (checked only, nothing was removed)")
    return()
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
if(EXISTS "${WORKTREE}")
    refuse("remove_incomplete (Git took the worktree off its list, but ${WORKTREE} is still there; look at what is left)")
endif()
message("worktree_cleanup: removed ${WORKTREE}")
