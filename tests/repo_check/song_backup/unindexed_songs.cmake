# MG-4730: the worktree cleanup and songs that no index lists (CTest repo_check.cleanup_unindexed_songs).
#
#   cmake -DCHECK=<mg_repo_check> -DROOT=<source root> -DWORK=<empty work folder> [-DGIT=<git>] -P unindexed_songs.cmake
#
# WORK (removed first and at the end) holds a made-up repository of its own; every worktree and backup lies below WORK, and
# nothing else is ever looked at or removed. One case for each row of the contract
# (specs/4730-mg-4730-unindexed-songs-block-worktree-removal/contracts/guard.md). Each case runs the check-only mode first:
# it must give the same answer as the cleanup and change nothing. The backups are the same before and after.
# The protected word is put together at run time, so no such path is ever committed. Prints "cleanup_unindexed_songs: OK".
cmake_minimum_required(VERSION 3.25)

foreach(var CHECK ROOT WORK)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "unindexed_songs: -D${var} is required")
    endif()
endforeach()
if(NOT DEFINED GIT OR GIT STREQUAL "")
    find_program(GIT NAMES git REQUIRED)
endif()
include("${ROOT}/tests/evidence/folder_link.cmake")
include("${ROOT}/tests/repo_check/stand_in_program.cmake")
string(CONCAT SEALED "Hold" "OUT")

# set_listing(<folder> <ON|OFF>): allows or forbids listing the folder (Windows: a deny entry for everyone; elsewhere: no
# permissions).
function(set_listing dir allow)
    file(TO_NATIVE_PATH "${dir}" native)
    if(CMAKE_HOST_WIN32)
        if(allow)
            execute_process(COMMAND icacls "${native}" /remove:d "*S-1-1-0" OUTPUT_QUIET ERROR_QUIET)
        else()
            execute_process(COMMAND icacls "${native}" /deny "*S-1-1-0:(RD)" OUTPUT_QUIET ERROR_QUIET)
        endif()
    elseif(allow)
        execute_process(COMMAND chmod 755 "${dir}" OUTPUT_QUIET ERROR_QUIET)
    else()
        execute_process(COMMAND chmod 000 "${dir}" OUTPUT_QUIET ERROR_QUIET)
    endif()
endfunction()
if(IS_DIRECTORY "${WORK}/wt-unreadable/out/shut")  # left by a run that broke off
    set_listing("${WORK}/wt-unreadable/out/shut" ON)
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/repo" "${WORK}/temp" "${WORK}/outside")
file(WRITE "${WORK}/empty.gitconfig" "")
set(ENV{GIT_CONFIG_NOSYSTEM} 1)
set(ENV{GIT_CONFIG_GLOBAL} "${WORK}/empty.gitconfig")
set(ENV{TEMP} "${WORK}/temp")  # the script's own temporary folder: must be empty after every run
set(ENV{TMPDIR} "${WORK}/temp")

function(git)
    execute_process(COMMAND "${GIT}" -c user.name=test -c user.email=test@invalid -c commit.gpgsign=false
                            -c core.autocrlf=false ${ARGN}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "unindexed_songs: git ${ARGN} failed: ${err}")
    endif()
    set(git_out "${out}" PARENT_SCOPE)
endfunction()

git(-C "${WORK}/repo" init -q -b main)
file(WRITE "${WORK}/repo/.gitignore" "out/\nbuild/\n*.log\n")
file(WRITE "${WORK}/repo/songs/tracked.mid" "MThd-tracked")
# As in the real repository: a committed test fixture that is named like a song index and isn't one. It is in the worktree of
# every case, so each "removed" below also says that such a file doesn't hold a fresh worktree back.
file(WRITE "${WORK}/repo/tests/pair/songs/index.csv" "file,kind,experiment\nA/u1_s7.mid,midi,E90\n")
file(WRITE "${WORK}/repo/fix/${SEALED}-a/x.txt" "tracked and closed\n")
file(WRITE "${WORK}/repo/fix/${SEALED}.mid" "MThd-closed-name")
git(-C "${WORK}/repo" add -A)
git(-C "${WORK}/repo" commit -q -m base)

# Lists every file under dir (the worktree's .git file excepted) as rel=sha256, sorted. Links aren't followed.
function(snapshot dir result)
    set(rows "")
    file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${dir}" "${dir}/*")
    list(SORT files)
    foreach(f IN LISTS files)
        if(NOT f STREQUAL ".git" AND NOT IS_DIRECTORY "${dir}/${f}")
            file(SHA256 "${dir}/${f}" h)
            list(APPEND rows "${f}=${h}")
        endif()
    endforeach()
    set(${result} "${rows}" PARENT_SCOPE)
endfunction()

set(failures "")
set(cases 0)
function(fail text)
    list(APPEND failures "${name}: ${text}")
    set(failures "${failures}" PARENT_SCOPE)
endfunction()

# new_case(<name>): a worktree wt and a backup bk.
macro(new_case case_name)
    set(name "${case_name}")
    set(wt "${WORK}/wt-${name}")
    set(bk "${WORK}/bk-${name}")
    git(-C "${WORK}/repo" worktree add -q --detach "${wt}" main)
    file(WRITE "${bk}/README.txt" "backup")
    math(EXPR cases "${cases} + 1")
endmacro()

# run_script(<arguments...>): sets rc and out.
macro(run_script)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DWORKTREE=${wt}" "-DCHECK=${CHECK}" "-DGIT=${GIT}" ${ARGN}
                            -P "${ROOT}/cmake/worktree_cleanup.cmake"
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
    file(GLOB left "${WORK}/temp/*")
    if(NOT left STREQUAL "")
        fail("a temporary folder was left behind")
    endif()
    string(TOLOWER "${out}" low)
    if(low MATCHES "hold[o]ut" OR low MATCHES "--force")
        fail("the output names a closed folder or advises force: ${out}")
    endif()
endmacro()

# expect(<exit code> <texts that the output must hold...>)
macro(expect want)
    if(NOT rc STREQUAL "${want}")
        fail("exit ${rc}, expected ${want}")
    endif()
    foreach(needle IN ITEMS ${ARGN})
        string(FIND "${out}" "${needle}" at)
        if(at EQUAL -1)
            fail("the output lacks '${needle}': ${out}")
        endif()
    endforeach()
endmacro()

# finish(<exit code> <texts...>): check only, then the cleanup; both give this answer. 0: the worktree goes, otherwise
# it stays as it was.
macro(finish want)
    snapshot("${wt}" wt_before)
    snapshot("${bk}" bk_before)
    run_script(-DCHECK_ONLY=ON "-DBACKUP=${bk}")
    expect(${want} ${ARGN})
    snapshot("${wt}" wt_after)
    if(NOT wt_before STREQUAL wt_after)
        fail("the check-only mode changed the worktree")
    endif()
    if("${want}" EQUAL 0)
        expect(0 "worktree_cleanup: safe to remove ${wt} (checked only, nothing was removed)")
    endif()
    run_script("-DBACKUP=${bk}")
    expect(${want} ${ARGN})
    if("${want}" EQUAL 0)
        expect(0 "worktree_cleanup: removed ${wt}")
        if(EXISTS "${wt}")
            fail("the worktree is still there")
        endif()
    else()
        snapshot("${wt}" wt_after)
        if(NOT EXISTS "${wt}/.git" OR NOT wt_before STREQUAL wt_after)
            fail("the worktree was removed or changed")
        endif()
    endif()
    snapshot("${bk}" bk_after)
    if(NOT bk_before STREQUAL bk_after)
        fail("the backup changed")
    endif()
endmacro()

set(ADVICE "Copy the named files to the same path in the backup, then run the cleanup again.")

# --- story 1: songs in no index -------------------------------------------------------------------------------------
new_case(absent)
file(WRITE "${wt}/out/x/a b.mid" "MThd-a")
file(WRITE "${wt}/out/y/C.MGCHART" "chart")
finish(1 "MISSING out/x/a b.mid absent" "MISSING out/y/C.MGCHART absent" "2 of 2 songs not confirmed in the backup; nothing may be removed" "${ADVICE}")

new_case(backed-up)
file(WRITE "${wt}/out/x/a.mid" "MThd-a")
file(WRITE "${bk}/out/x/a.mid" "MThd-a")
finish(0 "song backup guard: OK 0 songs in 0 indexes, 1 songs in no index, 1 songs in Git")

new_case(other-bytes)
file(WRITE "${wt}/out/x/a.mid" "MThd-a")
file(WRITE "${bk}/out/x/a.mid" "MThd-b")
finish(1 "MISSING out/x/a.mid sha256 differs")

new_case(copy-broken-off)
file(WRITE "${wt}/out/x/a.mid" "MThd-a-long-song")
file(WRITE "${bk}/out/x/a.mid" "MThd-a-lo")
finish(1 "MISSING out/x/a.mid sha256 differs")

new_case(only-git)
finish(0 "song backup guard: OK 0 songs in 0 indexes, 0 songs in no index, 1 songs in Git")

new_case(index-in-git)  # Git keeps it, so its rows aren't asked for in the backup
git(-C "${wt}" checkout -q -b with-index)
string(SHA256 h "MThd-elsewhere")
file(WRITE "${wt}/tests/e/songs/index.csv" "path,sha256,bytes\nsongs/b.mid,${h},14\n")
git(-C "${wt}" add tests)
git(-C "${wt}" commit -q -m index)
finish(0 "song backup guard: OK 0 songs in 0 indexes")

new_case(index-in-git-changed)
file(APPEND "${wt}/tests/pair/songs/index.csv" "B/u1_s7.mid,midi,E90\n")
finish(2 "REFUSED malformed_index tests/pair/songs/index.csv")

new_case(index-in-git-changed-hidden)
git(-C "${wt}" update-index --assume-unchanged tests/pair/songs/index.csv)
file(APPEND "${wt}/tests/pair/songs/index.csv" "B/u1_s7.mid,midi,E90\n")
finish(2 "REFUSED malformed_index tests/pair/songs/index.csv")

new_case(same-index-not-in-git)  # the same bytes at a place that Git doesn't know
file(COPY "${wt}/tests/pair/songs/index.csv" DESTINATION "${wt}/out/pair/songs")
finish(2 "REFUSED malformed_index out/pair/songs/index.csv")

new_case(tracked-changed)
file(WRITE "${wt}/songs/tracked.mid" "MThd-changed")
finish(1 "MISSING songs/tracked.mid absent")

new_case(tracked-changed-hidden)  # git itself would notice nothing and delete the change without force
git(-C "${wt}" update-index --assume-unchanged songs/tracked.mid)
file(WRITE "${wt}/songs/tracked.mid" "MThd-changed")
git(-C "${wt}" status --porcelain)
if(NOT git_out STREQUAL "")
    fail("fixture: git notices the change: ${git_out}")
endif()
finish(1 "MISSING songs/tracked.mid absent")

new_case(commit-that-nothing-keeps)
file(WRITE "${wt}/songs/new.mid" "MThd-new")
git(-C "${wt}" add songs/new.mid)
git(-C "${wt}" commit -q -m "on no branch")
finish(1 "MISSING songs/new.mid absent")

new_case(commit-on-a-branch)
file(WRITE "${wt}/songs/new.mid" "MThd-new")
git(-C "${wt}" checkout -q -b kept)
git(-C "${wt}" add songs/new.mid)
git(-C "${wt}" commit -q -m "on a branch")
finish(0 "2 songs in Git")

new_case(line-ends)  # a checkout with CR LF is the same song; Git gives back these bytes
git(-C "${wt}" checkout -q -b with-mgl)
file(CONFIGURE OUTPUT "${wt}/songs/a.mgl" CONTENT "one\ntwo\n" @ONLY NEWLINE_STYLE LF)
git(-C "${wt}" add songs/a.mgl)
git(-C "${wt}" commit -q -m mgl)
git(-C "${wt}" update-index --assume-unchanged songs/a.mgl)
file(CONFIGURE OUTPUT "${wt}/songs/a.mgl" CONTENT "one\ntwo\n" @ONLY NEWLINE_STYLE CRLF)
finish(0 "2 songs in Git")

new_case(test-output)
file(WRITE "${wt}/build/ninja/CMakeCache.txt" "CMAKE_HOME_DIRECTORY:INTERNAL=${wt}\n")
file(WRITE "${wt}/build/ninja/tests/t1/a.mid" "MThd-test")
file(WRITE "${wt}/build/ninja/tests/${SEALED}_case/b.mid" "MThd-test")
finish(0 "0 songs in no index")

new_case(beside-test-output)
file(WRITE "${wt}/build/ninja/CMakeCache.txt" "CMAKE_HOME_DIRECTORY:INTERNAL=${wt}\n")
file(WRITE "${wt}/build/ninja/ctl-dev/a.mid" "MThd-by-hand")
file(WRITE "${wt}/build/copied/CMakeCache.txt" "CMAKE_HOME_DIRECTORY:INTERNAL=${WORK}/repo\n")
file(WRITE "${wt}/build/copied/tests/b.mid" "MThd-elsewhere")
finish(1 "MISSING build/copied/tests/b.mid absent" "MISSING build/ninja/ctl-dev/a.mid absent" "2 of 2 songs")

file(WRITE "${WORK}/outside/s.mid" "MThd-outside")
new_case(link)
file(MAKE_DIRECTORY "${wt}/out")
make_folder_link("${wt}/out/link" "${WORK}/outside" made)
if(NOT EXISTS "${wt}/out/link/s.mid")
    fail("fixture: the link doesn't lead outside")
endif()
if(CMAKE_HOST_WIN32)
    finish(2 "REFUSED link out/link (it is not followed; take the link itself away first)")
else()
    finish(0 "0 songs in no index")  # a symbolic link goes as a link
endif()
if(NOT EXISTS "${WORK}/outside/s.mid")
    fail("the song behind the link is gone")
endif()

if(CMAKE_HOST_WIN32)
    new_case(link-in-test-output)  # not seen by the guard: the target stays, and the leftover is said
    file(WRITE "${wt}/build/ninja/CMakeCache.txt" "CMAKE_HOME_DIRECTORY:INTERNAL=${wt}\n")
    file(MAKE_DIRECTORY "${wt}/build/ninja/tests")
    make_folder_link("${wt}/build/ninja/tests/link" "${WORK}/outside" made)
    run_script("-DBACKUP=${bk}")
    if(NOT EXISTS "${WORK}/outside/s.mid")
        fail("the song behind the link is gone")
    endif()
    if(EXISTS "${wt}")
        expect(2 "REFUSED remove_incomplete")
    else()  # a git that takes the link away
        expect(0 "worktree_cleanup: removed")
    endif()
endif()

# Something unreadable (contract row "something unreadable", FR-006): a folder that can't be listed is refused, the song
# beside it is still named, and nothing is removed. The worktree isn't listed by this test while the folder is shut (CMake's
# own listing would stop on it). Where it can still be listed (a super-user), the case can't be made, and that is said.
new_case(unreadable)
file(WRITE "${wt}/out/shut/b.mid" "MThd-b")
file(WRITE "${wt}/out/a.mid" "MThd-a")
snapshot("${bk}" bk_before)
set_listing("${wt}/out/shut" OFF)
listable("${wt}/out/shut" can_list)
if(can_list)
    message("unindexed_songs: case unreadable not made: the folder can still be listed (super-user)")
else()
    run_script(-DCHECK_ONLY=ON "-DBACKUP=${bk}")
    expect(2 "REFUSED unreadable out/shut" "MISSING out/a.mid absent")
    run_script("-DBACKUP=${bk}")
    expect(2 "REFUSED unreadable out/shut" "MISSING out/a.mid absent" "was not removed")
endif()
set_listing("${wt}/out/shut" ON)
if(NOT EXISTS "${wt}/.git" OR NOT EXISTS "${wt}/out/a.mid" OR NOT EXISTS "${wt}/out/shut/b.mid")
    fail("the worktree was removed or changed")
endif()
snapshot("${bk}" bk_after)
if(NOT bk_before STREQUAL bk_after)
    fail("the backup changed")
endif()

# --- story 2: closed names ------------------------------------------------------------------------------------------
new_case(closed-untracked)
file(WRITE "${wt}/out/r6-${SEALED}/s.mid" "MThd-closed")
finish(2 "REFUSED closed_name (this worktree holds a folder or song file that may not be opened")

foreach(kind untracked ignored changed hidden)
    new_case(closed-tracked-${kind})
    if(kind STREQUAL "untracked")
        file(WRITE "${wt}/fix/${SEALED}-a/new.txt" "new\n")
    elseif(kind STREQUAL "ignored")
        file(WRITE "${wt}/fix/${SEALED}-a/new.log" "new\n")
    else()
        if(kind STREQUAL "hidden")
            git(-C "${wt}" update-index --assume-unchanged "fix/${SEALED}-a/x.txt")
        endif()
        file(WRITE "${wt}/fix/${SEALED}-a/x.txt" "changed\n")
    endif()
    finish(2 "REFUSED closed_name (")
endforeach()

new_case(closed-song-file)
file(WRITE "${wt}/out/my-${SEALED}.mid" "MThd-closed")
finish(2 "REFUSED closed_name (")

new_case(closed-and-missing)  # both are said; the refusal wins
file(WRITE "${wt}/out/r6-${SEALED}/s.mid" "MThd-closed")
file(WRITE "${wt}/out/a.mid" "MThd-a")
finish(2 "REFUSED closed_name (" "MISSING out/a.mid absent" "${ADVICE}")

# The list that git is asked for holds no closed name: a stand-in for the check keeps a copy of what it is given.
new_case(git-list)
file(WRITE "${WORK}/spy.cmake" [=[
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(i RANGE 0 ${last})
    if(CMAKE_ARGV${i} STREQUAL "--tracked")
        math(EXPR i "${i} + 1")
        file(READ "${CMAKE_ARGV${i}}" hex HEX)
        file(WRITE "${CMAKE_CURRENT_LIST_DIR}/spy.txt" "${hex}")
    endif()
endforeach()
]=])
make_stand_in("${WORK}/spy" "${WORK}/spy.cmake" spy)
set(real_check "${CHECK}")
set(CHECK "${spy}")
run_script(-DCHECK_ONLY=ON)
expect(2 "is too old for this check")  # it wrote no list of closed names, so its exit 0 isn't believed
set(CHECK "${real_check}")
set(hex "")
if(EXISTS "${WORK}/spy.txt")
    file(READ "${WORK}/spy.txt" hex)
endif()
string(HEX "songs/tracked.mid" wanted)
string(TOLOWER "${SEALED}" low)
string(TOUPPER "${SEALED}" up)
string(HEX "${SEALED}" closed_1)
string(HEX "${low}" closed_2)
string(HEX "${up}" closed_3)
if(NOT hex MATCHES "${wanted}" OR hex MATCHES "${closed_1}|${closed_2}|${closed_3}")
    fail("Git's list lacks the song or holds a closed name")
endif()

# A check program from before Git's list was handed over refuses every worktree for the committed tests/pair/songs/index.csv.
# The answer must name the old program, not that file. The program of today gives its own reason (index-in-git-changed).
new_case(old-check-program)
file(WRITE "${WORK}/old.cmake" [=[
message("REFUSED malformed_index tests/pair/songs/index.csv")
cmake_language(EXIT 2)
]=])
make_stand_in("${WORK}/old" "${WORK}/old.cmake" old)
set(CHECK "${old}")
run_script(-DCHECK_ONLY=ON "-DBACKUP=${bk}")
expect(2 "is too old for this check; build mg_repo_check from the current source" "was not removed")
if(out MATCHES "malformed_index")
    fail("the answer names a file that isn't the cause: ${out}")
endif()
run_script("-DBACKUP=${bk}")
expect(2 "is too old for this check" "was not removed")
if(NOT EXISTS "${wt}/.git")
    fail("the worktree was removed")
endif()
set(CHECK "${real_check}")

# --- story 3: the check-only mode for other tools --------------------------------------------------------------------
new_case(no-backup)
run_script(-DCHECK_ONLY=ON)
expect(0 "worktree_cleanup: safe to remove")
file(WRITE "${wt}/out/a.mid" "MThd-a")
run_script(-DCHECK_ONLY=ON)
expect(1 "MISSING out/a.mid absent" "${wt} was not removed")
run_script()
expect(2 "REFUSED bad_args (-DBACKUP is required)")
run_script(-DCHECK_ONLY=ON "-DBACKUP=${WORK}/no-such-folder")
expect(2 "REFUSED missing_backup")
set(CHECK "${WORK}/no-such-program")
run_script(-DCHECK_ONLY=ON)
expect(2 "REFUSED check_failed (")
set(CHECK "${real_check}")

new_case(not-a-worktree)  # inside another worktree, but not one itself: nothing in it counts as in Git
set(outer "${wt}")
set(wt "${outer}/songs")
run_script(-DCHECK_ONLY=ON)
expect(1 "MISSING tracked.mid absent")

file(REMOVE_RECURSE "${WORK}")
if(failures)
    string(REPLACE ";" "\n  " text "${failures}")
    message(FATAL_ERROR "cleanup_unindexed_songs: FAILED\n  ${text}")
endif()
message("cleanup_unindexed_songs: OK (${cases} cases)")
