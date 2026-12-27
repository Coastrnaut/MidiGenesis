# Warm build slots in CMake (MG-842): the portable successor of the former PowerShell slot script (removed by MG-869).
#
# A slot is a persistent git worktree under .claude/worktrees/slot-<N> whose build trees are kept between agents.
# The next agent checks out its branch in the same slot, so git rewrites only the files that differ from the previous
# checkout and the Release build is incremental instead of cold.
#
#   cmake -DSLOT=2 -DBRANCH=feat/mg-612-x -P cmake/agent_slot.cmake    # prepare: create or reuse, branch from BASE, configure
#   cmake -DSLOT=2 -DACTION=release -P cmake/agent_slot.cmake          # after the merge: detach the slot at BASE
#   cmake -DSLOT=2 -DACTION=check -P cmake/agent_slot.cmake            # before merging: pre-merge check of the slot's branch
#   cmake -DACTION=list -P cmake/agent_slot.cmake                      # slots, their branch, clean or not, built or cold
#   cmake -DACTION=builds -P cmake/agent_slot.cmake                    # build trees nobody needs: folder, GB, reason (MG-4425)
#   cmake -DACTION=builds -DDELETE=ON -P cmake/agent_slot.cmake        # remove these trees; rules: cmake/idle_builds.cmake
#   cmake -DACTION=host -P cmake/agent_slot.cmake                      # host rule: default preset family, exe suffix
#
# agent-* worktrees: remove with cmake/worktree_cleanup.cmake (MG-1836: MG-4730: removes only when Git or the
# backup has every song in it, listed in an index or not; never forced). -DCHECK_ONLY=ON only answers.
#
# Options: BASE (default main), RESET_BRANCH=ON (MG-3441: allow moving an existing branch that has commits BASE does not
# contain back to BASE; without it such a branch is refused, a branch BASE contains is checked out as it is),
# NO_CONFIGURE=ON (skip the configure step), CORE=ON (deprecated: B6 warning only, the
# core preset is never configured here; gates and CI build the core), CONFIGURE_PRESET (default: the host's preset
# family from cmake/host_platform.cmake, windows-msvc on Windows and linux-gcc elsewhere (MG-988); tests only), PREMERGE_COMMAND (program and leading arguments of the pre-merge check; default `<mg_ledger>;premerge` (MG-869)
# with <mg_ledger> from the MG_LEDGER variable or environment variable, else the repository's Release build
# (build/windows-msvc/Release/mg_ledger[.exe]), else the PATH; none found: refused before any git change). The
# script appends `check --repo <slot> --branch HEAD --base <BASE>` and `--feature MG-NNN` for a feat/mg-NNN-... branch.
#
# Same refusals, messages, exit codes and git state as the former PowerShell script (parity: .autonomy/evidence/MG-842/parity.md):
# a slot with uncommitted or untracked changes is refused, never cleaned; release refuses when the pre-merge check
# fails and the slot stays on its branch. Exit codes: 0 success, 1 refusal, `check` returns the check's own code.
#
# Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard CMake only; no shell or
# operating-system API calls, no process priority changes (job limits come from the presets), no network, no download.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/msvc_flags_guard.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/host_platform.cmake" OPTIONAL RESULT_VARIABLE _mg_host_rule)
if(NOT _mg_host_rule)
    # Copied without its sibling host_platform.cmake (test fixtures copy single scripts): the real host's values.
    if(CMAKE_HOST_WIN32)
        set(MG_HOST_WINDOWS ON)
        set(MG_HOST_EXE ".exe")
        set(MG_HOST_PRESET_FAMILY "windows-msvc")
    else()
        set(MG_HOST_WINDOWS OFF)
        set(MG_HOST_EXE "")
        set(MG_HOST_PRESET_FAMILY "linux-gcc")
    endif()
endif()

function(_slot_fail msg)
    message(FATAL_ERROR "${msg}")
endfunction()

function(_slot_exit code)
    if(code EQUAL 0)
        return()
    endif()
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
        cmake_language(EXIT ${code})
    endif()
    message(FATAL_ERROR "exit code ${code}")
endfunction()

# Standard output line (message() writes to standard error; the ps1 status lines go to standard output).
function(_slot_say text)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${text}")
endfunction()

function(_slot_is_on out value)
    string(TOUPPER "${value}" v)
    if(v MATCHES "^(ON|1|TRUE|YES|Y)$")
        set(${out} ON PARENT_SCOPE)
    else()
        set(${out} OFF PARENT_SCOPE)
    endif()
endfunction()

find_program(_SLOT_GIT NAMES git)
if(NOT _SLOT_GIT)
    _slot_fail("agent_slot: git not found on PATH")
endif()

# _slot_git(<out> <args...>): runs git, stops with git's error text on failure (the ps1 stops on the same failures).
function(_slot_git out)
    execute_process(COMMAND "${_SLOT_GIT}" ${ARGN} OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc
                    OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0)
        string(STRIP "${e}" e)
        _slot_fail("agent_slot: git ${ARGN} failed (exit ${rc}): ${e}")
    endif()
    set(${out} "${o}" PARENT_SCOPE)
endfunction()

# After the slot moves from <old> to its new HEAD: when a .gitattributes file changed, rewrite the files whose
# line-ending attributes changed. git checkout leaves a file alone when its index entry is unchanged, so a file checked
# out with CRLF keeps those bytes after "-text" is added and git status still shows clean (gate 3, 2026-12-24: 5 mg2304
# fixtures; the same check runs in cmake/gate.cmake). Only those files are rewritten, so the build stays incremental.
function(_slot_refresh_attr_paths path old)
    _slot_git(new -C "${path}" rev-parse HEAD)
    if(old STREQUAL "" OR old STREQUAL new)
        return()
    endif()
    _slot_git(chg -C "${path}" diff --name-only "${old}" "${new}")
    string(REPLACE "\n" ";" chg "${chg}")
    set(any OFF)
    foreach(p IN LISTS chg)
        if(p MATCHES "(^|/)\\.gitattributes$")
            set(any ON)
        endif()
    endforeach()
    if(NOT any)
        return()
    endif()
    _slot_git(gd -C "${path}" rev-parse --absolute-git-dir)
    execute_process(COMMAND "${_SLOT_GIT}" -C "${path}" ls-files OUTPUT_FILE "${gd}/mg-attr-files.txt" RESULT_VARIABLE rc0)
    set(attrs text eol crlf filter ident working-tree-encoding)
    execute_process(COMMAND "${_SLOT_GIT}" -C "${path}" check-attr "--source=${old}" --stdin ${attrs}
                    INPUT_FILE "${gd}/mg-attr-files.txt" OUTPUT_FILE "${gd}/mg-attr-old.txt" RESULT_VARIABLE rc1)
    execute_process(COMMAND "${_SLOT_GIT}" -C "${path}" check-attr --stdin ${attrs}
                    INPUT_FILE "${gd}/mg-attr-files.txt" OUTPUT_FILE "${gd}/mg-attr-new.txt" RESULT_VARIABLE rc2)
    execute_process(COMMAND "${_SLOT_GIT}" -c core.autocrlf=false diff --no-index --no-color -U0
                            "${gd}/mg-attr-old.txt" "${gd}/mg-attr-new.txt"
                    OUTPUT_VARIABLE d ERROR_QUIET RESULT_VARIABLE rc3)
    file(REMOVE "${gd}/mg-attr-files.txt" "${gd}/mg-attr-old.txt" "${gd}/mg-attr-new.txt")
    if(NOT rc0 EQUAL 0 OR NOT rc1 EQUAL 0 OR NOT rc2 EQUAL 0 OR rc3 GREATER 1)
        _slot_fail("agent_slot: comparing file attributes failed (${rc0}, ${rc1}, ${rc2}, ${rc3}) in ${path}")
    endif()
    string(REPLACE "\n" ";" d "${d}")
    set(paths)
    foreach(line IN LISTS d)
        if(line MATCHES "^\\+([^+].*): [a-z-]+: [^:]*$")
            list(APPEND paths "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES paths)
    list(LENGTH paths n)
    if(n EQUAL 0)
        return()
    endif()
    foreach(p IN LISTS paths)
        file(REMOVE "${path}/${p}")
    endforeach()
    # In batches of 100 paths, to keep the command line short.
    set(batch)
    foreach(p IN LISTS paths)
        list(APPEND batch "${p}")
        list(LENGTH batch bn)
        if(bn EQUAL 100)
            _slot_git(o -C "${path}" checkout -q HEAD -- ${batch})
            set(batch)
        endif()
    endforeach()
    if(batch)
        _slot_git(o -C "${path}" checkout -q HEAD -- ${batch})
    endif()
    _slot_say("agent_slot: .gitattributes changed: ${n} file(s) whose line-ending attributes changed were checked out again")
endfunction()

function(_slot_is_clean out path)
    _slot_git(st -C "${path}" status --porcelain --untracked-files=normal)
    string(STRIP "${st}" st)
    if(st STREQUAL "")
        set(${out} ON PARENT_SCOPE)
    else()
        set(${out} OFF PARENT_SCOPE)
    endif()
endfunction()

# MG-3441: commits made on a detached HEAD belong to no branch; a checkout would leave them behind. Stops with the command
# that keeps them when the slot holds such commits. Uses SLOT and BASE.
function(_slot_refuse_loose_commits path)
    execute_process(COMMAND "${_SLOT_GIT}" -C "${path}" symbolic-ref --quiet HEAD
                    RESULT_VARIABLE on_branch OUTPUT_QUIET ERROR_QUIET)
    if(on_branch EQUAL 0)
        return()
    endif()
    _slot_git(loose -C "${path}" rev-list --count HEAD --not --branches --remotes --tags "${BASE}")
    if(loose GREATER 0)
        _slot_git(tip -C "${path}" rev-parse HEAD)
        set(why "agent_slot: slot-${SLOT} is detached at ${tip} with ${loose} commit(s) that no branch or tag holds;")
        _slot_fail("${why} keep them first: git branch <name> ${tip}")
    endif()
endfunction()

# ---------------------------------------------------------------------------------------------------------------
# Inputs
# ---------------------------------------------------------------------------------------------------------------
if(NOT DEFINED ACTION OR ACTION STREQUAL "")
    set(ACTION prepare)
endif()
if(NOT ACTION MATCHES "^(prepare|release|check|list|builds|host)$")
    _slot_fail("agent_slot: unknown ACTION '${ACTION}' (prepare, release, check, list, builds, host)")
endif()
if(ACTION STREQUAL "host")
    # MG-988: the host rule this script applies (governance.r7_cmake_scripts_portable); no git, nothing changed.
    _slot_say("agent_slot: host windows=${MG_HOST_WINDOWS} preset=${MG_HOST_PRESET_FAMILY} exe=${MG_HOST_EXE}")
    return()
endif()
if(NOT DEFINED BASE OR BASE STREQUAL "")
    set(BASE main)
endif()
if(NOT DEFINED CONFIGURE_PRESET OR CONFIGURE_PRESET STREQUAL "")
    set(CONFIGURE_PRESET "${MG_HOST_PRESET_FAMILY}")
endif()
_slot_is_on(_no_configure "${NO_CONFIGURE}")
_slot_is_on(_core "${CORE}")

_slot_git(_root rev-parse --show-toplevel)
file(TO_CMAKE_PATH "${_root}" _root)
set(_slots_dir "${_root}/.claude/worktrees")

# ---------------------------------------------------------------------------------------------------------------
# list
# ---------------------------------------------------------------------------------------------------------------
if(ACTION STREQUAL "list")
    set(_slots "")
    if(IS_DIRECTORY "${_slots_dir}")
        file(GLOB _entries LIST_DIRECTORIES true RELATIVE "${_slots_dir}" "${_slots_dir}/slot-*")
        foreach(_e IN LISTS _entries)
            if(IS_DIRECTORY "${_slots_dir}/${_e}")
                list(APPEND _slots "${_e}")
            endif()
        endforeach()
        list(SORT _slots CASE INSENSITIVE)
    endif()
    foreach(_s IN LISTS _slots)
        set(_p "${_slots_dir}/${_s}")
        _slot_git(_b -C "${_p}" rev-parse --abbrev-ref HEAD)
        _slot_is_clean(_c "${_p}")
        if(_c)
            set(_clean clean)
        else()
            set(_clean DIRTY)
        endif()
        if(EXISTS "${_p}/build/${MG_HOST_PRESET_FAMILY}/CMakeCache.txt")
            set(_built built)
        else()
            set(_built cold)
        endif()
        _slot_say("${_s}  ${_b}  ${_clean}  ${_built}")
    endforeach()
    return()
endif()

# ---------------------------------------------------------------------------------------------------------------
# builds
# ---------------------------------------------------------------------------------------------------------------
if(ACTION STREQUAL "builds")
    include("${CMAKE_CURRENT_LIST_DIR}/idle_builds.cmake")
    mg_idle_builds()
    return()
endif()

if(_core)
    # B6 (owner, 2026-12-03): agents no longer build or test the Qt-free core presets; gates and CI build the core tree.
    message(WARNING "agent_slot: -Core is deprecated for agent slots (B6: agents do not build the core presets; gates "
                    "and CI do). The CMake slot script never configures the core preset.")
endif()
if(NOT DEFINED SLOT OR NOT SLOT MATCHES "^[0-9]+$" OR SLOT LESS 1 OR SLOT GREATER 8)
    _slot_fail("agent_slot: -Slot must be 1..8")
endif()
set(_path "${_slots_dir}/slot-${SLOT}")

# mg_ledger for the default pre-merge check (MG-869): MG_LEDGER (variable, then environment), the repository's Release
# build, then the PATH. Refuses (exit 1, nothing changed) when none is found.
function(_slot_find_ledger out)
    set(cands "")
    if(DEFINED MG_LEDGER AND NOT MG_LEDGER STREQUAL "")
        list(APPEND cands "${MG_LEDGER}")
    elseif(NOT "$ENV{MG_LEDGER}" STREQUAL "")
        list(APPEND cands "$ENV{MG_LEDGER}")
    else()
        if(MG_HOST_WINDOWS)
            list(APPEND cands "${_root}/build/windows-msvc/Release/mg_ledger.exe" "${_root}/build/windows-msvc/Release/mg_ledger")
        else()
            list(APPEND cands "${_root}/build/${MG_HOST_PRESET_FAMILY}/Release/mg_ledger" "${_root}/build/${MG_HOST_PRESET_FAMILY}/mg_ledger")
        endif()
    endif()
    foreach(c IN LISTS cands)
        if(EXISTS "${c}" AND NOT IS_DIRECTORY "${c}")
            set(${out} "${c}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    if(DEFINED MG_LEDGER OR NOT "$ENV{MG_LEDGER}" STREQUAL "")
        _slot_fail("agent_slot: no mg_ledger for the pre-merge check at '${cands}' (MG_LEDGER)")
    endif()
    find_program(_SLOT_MG_LEDGER NAMES mg_ledger)
    if(NOT _SLOT_MG_LEDGER)
        _slot_fail("agent_slot: no mg_ledger for the pre-merge check (build it with cmake --build --preset ${MG_HOST_PRESET_FAMILY}-release --target mg_ledger, or set MG_LEDGER or PREMERGE_COMMAND)")
    endif()
    set(${out} "${_SLOT_MG_LEDGER}" PARENT_SCOPE)
endfunction()

# Runs the pre-merge check in the slot; output passes through; returns its exit code in <out>.
function(_slot_premerge out path)
    if(DEFINED PREMERGE_COMMAND AND NOT PREMERGE_COMMAND STREQUAL "")
        set(pm_cmd ${PREMERGE_COMMAND})
    else()
        _slot_find_ledger(ledger)
        set(pm_cmd "${ledger}" premerge)
    endif()
    _slot_git(branch -C "${path}" rev-parse --abbrev-ref HEAD)
    list(APPEND pm_cmd check --repo "${path}" --branch HEAD --base "${BASE}")
    if(branch MATCHES "^feat/mg-([0-9][0-9][0-9]+)-")
        list(APPEND pm_cmd --feature "MG-${CMAKE_MATCH_1}")
    endif()
    execute_process(COMMAND ${pm_cmd} RESULT_VARIABLE rc)
    if(NOT rc MATCHES "^[0-9]+$")
        message("agent_slot: pre-merge check could not run: ${rc}")
        set(rc 1)
    endif()
    set(${out} "${rc}" PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------------------------------------------
# check
# ---------------------------------------------------------------------------------------------------------------
if(ACTION STREQUAL "check")
    if(NOT EXISTS "${_path}")
        _slot_fail("agent_slot: slot-${SLOT} does not exist")
    endif()
    _slot_premerge(_rc "${_path}")
    _slot_exit(${_rc})
    return()
endif()

# ---------------------------------------------------------------------------------------------------------------
# release
# ---------------------------------------------------------------------------------------------------------------
if(ACTION STREQUAL "release")
    if(NOT EXISTS "${_path}")
        _slot_say("agent_slot: slot-${SLOT} does not exist")
        return()
    endif()
    _slot_is_clean(_c "${_path}")
    if(NOT _c)
        _slot_fail("agent_slot: slot-${SLOT} has uncommitted changes; refusing to release it")
    endif()
    _slot_refuse_loose_commits("${_path}")
    _slot_premerge(_rc "${_path}")
    if(NOT _rc EQUAL 0)
        _slot_fail("agent_slot: pre-merge check failed for slot-${SLOT} (exit ${_rc}); the slot stays on its branch")
    endif()
    _slot_git(_old_head -C "${_path}" rev-parse HEAD)
    _slot_git(_o -C "${_path}" checkout --detach "${BASE}")
    _slot_refresh_attr_paths("${_path}" "${_old_head}")
    _slot_say("agent_slot: slot-${SLOT} released (detached at ${BASE}); its build trees are kept")
    return()
endif()

# ---------------------------------------------------------------------------------------------------------------
# prepare
# ---------------------------------------------------------------------------------------------------------------
if(NOT DEFINED BRANCH OR BRANCH STREQUAL "")
    _slot_fail("agent_slot: -Branch is required to prepare a slot")
endif()

# MG-3441: an existing branch is never moved when it holds commits that BASE does not contain (an agent's unmerged
# work), unless RESET_BRANCH=ON. A branch BASE already contains is checked out as it is; a new branch starts at BASE.
# Decided before any git change, so a refusal leaves the slot and the branch exactly as they were.
set(_branch_mode new)
execute_process(COMMAND "${_SLOT_GIT}" -C "${_root}" rev-parse --verify --quiet "refs/heads/${BRANCH}"
                RESULT_VARIABLE _have_branch OUTPUT_QUIET ERROR_QUIET)
if(_have_branch EQUAL 0)
    execute_process(COMMAND "${_SLOT_GIT}" -C "${_root}" merge-base --is-ancestor "refs/heads/${BRANCH}" "${BASE}"
                    RESULT_VARIABLE _contained OUTPUT_QUIET ERROR_QUIET)
    if(_contained EQUAL 0)
        set(_branch_mode keep)
    elseif(RESET_BRANCH)
        set(_branch_mode reset)
    else()
        _slot_git(_ahead -C "${_root}" rev-list --count "${BASE}..refs/heads/${BRANCH}")
        set(_why "agent_slot: branch ${BRANCH} has ${_ahead} commit(s) that ${BASE} does not contain;")
        _slot_fail("${_why} refusing to move it (pass -DRESET_BRANCH=ON to reset it to ${BASE})")
    endif()
endif()

if(NOT EXISTS "${_path}")
    _slot_git(_o worktree add --detach "${_path}" "${BASE}")
    file(TO_NATIVE_PATH "${_path}" _native)   # the ps1 prints the platform path (Join-Path)
    _slot_say("agent_slot: created slot-${SLOT} at ${_native} (first build in this slot is cold)")
else()
    _slot_is_clean(_c "${_path}")
    if(NOT _c)
        _slot_fail("agent_slot: slot-${SLOT} has uncommitted changes; finish or commit that work first")
    endif()
    _slot_refuse_loose_commits("${_path}")
endif()
_slot_git(_old_head -C "${_path}" rev-parse HEAD)

# git only rewrites files that differ, so mtimes of unchanged sources (and therefore the incremental build) are kept.
if(_branch_mode STREQUAL "keep")
    _slot_git(_o -C "${_path}" checkout "${BRANCH}")
    _slot_git(_short -C "${_path}" rev-parse --short HEAD)
    _slot_say("agent_slot: slot-${SLOT} on existing branch ${BRANCH} (${_short}, already in ${BASE})")
else()
    # new: created at BASE; reset (RESET_BRANCH=ON): -B moves the existing branch to BASE, after its old commit is named
    if(_branch_mode STREQUAL "reset")
        _slot_git(_old -C "${_root}" rev-parse "refs/heads/${BRANCH}")
        _slot_say("agent_slot: RESET_BRANCH=ON moves ${BRANCH} from ${_old} to ${BASE} (undo: git branch <name> ${_old})")
    endif()
    _slot_git(_o -C "${_path}" checkout -B "${BRANCH}" "${BASE}")
    _slot_git(_short -C "${_path}" rev-parse --short HEAD)
    _slot_say("agent_slot: slot-${SLOT} on branch ${BRANCH} from ${BASE} (${_short})")
endif()
_slot_refresh_attr_paths("${_path}" "${_old_head}")

if(NOT _no_configure)
    # Slots on the Ninja preset share compiled product code with each other through the second compiler cache
    # (cmake/MidiGenesisSharedCache.cmake; the slot names are listed in cmake/shared_cache_settings.cmake). Gates keep it
    # off. Owner 2026-12-20 (speed-ups top priority, via the lead).
    set(_shared_cache_flag "")
    if(CONFIGURE_PRESET STREQUAL "windows-msvc-ninja")
        set(_shared_cache_flag "-DMIDIGENESIS_SCCACHE_SHARED=ON")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" --preset "${CONFIGURE_PRESET}" ${_shared_cache_flag} WORKING_DIRECTORY "${_path}"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _cfg_out)
    if(NOT _rc EQUAL 0)
        _slot_fail("agent_slot: configure failed in slot-${SLOT}")
    endif()
    # Refuse a cache with empty default MSVC flags (configured outside the developer environment): an unoptimised
    # "Release" build that overflows stacks and times out (cmake/msvc_flags_guard.cmake).
    if(_cfg_out MATCHES "Build files have been written to: ([^\r\n]+)")
        string(STRIP "${CMAKE_MATCH_1}" _bdir)
        set(_flags_problem "")
        if(MG_HOST_WINDOWS)  # MSVC default flags exist only on Windows hosts (MG-988)
            mg_msvc_flags_problem("${_bdir}" _flags_problem)
        endif()
        if(_flags_problem)
            _slot_fail("agent_slot: slot-${SLOT}: ${_flags_problem}")
        endif()
    else()
        _slot_fail("agent_slot: configure of slot-${SLOT} printed no build directory; cannot check its MSVC flags")
    endif()
    _slot_say("agent_slot: configured; build with: cmake --build --preset ${MG_HOST_PRESET_FAMILY}-release -j 16")
endif()
