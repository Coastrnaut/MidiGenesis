# governance.r6_agent_slot_cmake (MG-842, R6-266): prepare, list, check and release with cmake/agent_slot.cmake.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P slot_cmake_test.cmake
#
# Runs only on a private scratch repository under WORK (spec US1-1..US1-6 and the CORE edge case).
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/slot_common.cmake")

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/main")
new_repo("${R}")
git_out("${R}" MAIN rev-parse HEAD)
git_out("${R}" MAIN_SHORT rev-parse --short HEAD)
set(S1 "${R}/.claude/worktrees/slot-1")
set(S2 "${R}/.claude/worktrees/slot-2")
set(ECHO_PM "PREMERGE_COMMAND=${CMAKE_COMMAND}|-E|echo|PREMERGE")

# --- US1-4: list with no slots ------------------------------------------------------------------------------------
slot("${R}" rc o e ACTION=list)
check("rc EQUAL 0" "list without slots exits 0")
string(STRIP "${o}" o_s)
check("o_s STREQUAL \"\"" "list without slots prints nothing")

# --- US1-1 / US1-3: prepare a new slot with configure ---------------------------------------------------------------
worktree_count("${R}" wt0)
slot("${R}" rc o e SLOT=1 BRANCH=feat/mg-701-x CONFIGURE_PRESET=slotprobe)
check("rc EQUAL 0" "prepare new slot exits 0 (${e})")
file(TO_NATIVE_PATH "${S1}" S1_NATIVE)
string(FIND "${o}" "agent_slot: created slot-1 at ${S1_NATIVE} (first build in this slot is cold)" pos)
check("pos GREATER -1" "prepare reports the created slot with its platform path")
check("o MATCHES \"agent_slot: slot-1 on branch feat/mg-701-x from main \\\\(${MAIN_SHORT}\\\\)\""
      "prepare reports branch, base and short commit")
check("o MATCHES \"agent_slot: configured; build with: cmake --build --preset windows-msvc-release -j 16\""
      "prepare reports the configure step")
state("${R}" 1 st)
check("st STREQUAL \"feat/mg-701-x ${MAIN} clean\"" "new slot is on the branch at main and clean: ${st}")
worktree_count("${R}" wt1)
math(EXPR wt_exp "${wt0} + 1")
check("wt1 EQUAL wt_exp" "one worktree added")
check("EXISTS \"${S1}/build/windows-msvc/CMakeCache.txt\"" "the Release configure preset ran in the slot")

# --- US1-3: NO_CONFIGURE leaves a new slot cold; US1-4 list order and fields -----------------------------------------
slot("${R}" rc o e SLOT=2 BRANCH=feat/other NO_CONFIGURE=ON CONFIGURE_PRESET=slotprobe)
check("rc EQUAL 0" "prepare with NO_CONFIGURE exits 0")
check("NOT o MATCHES \"configured;\"" "NO_CONFIGURE runs no configure")
check("NOT EXISTS \"${S2}/build\"" "NO_CONFIGURE creates no build tree")
file(MAKE_DIRECTORY "${R}/.claude/worktrees/notaslot")
slot("${R}" rc o e ACTION=list)
check("rc EQUAL 0" "list exits 0")
check("o STREQUAL \"slot-1  feat/mg-701-x  clean  built\nslot-2  feat/other  clean  cold\n\""
      "list prints one line per slot in name order on standard output: [${o}]")

# --- US1-2: reuse a clean slot with a new branch; reset an existing branch name --------------------------------------
file(WRITE "${S1}/x.txt" "x\n")
git_in("${S1}" add x.txt)
git_in("${S1}" commit -q -m "work on 701")
git_out("${S1}" moved rev-parse HEAD)
git_in("${R}" branch feat/reset-me "${moved}")
worktree_count("${R}" wt_before)
# MG-3441: feat/reset-me holds a commit main lacks, so it is refused unless RESET_BRANCH=ON
git_out("${R}" rm_before rev-parse refs/heads/feat/reset-me)
state("${R}" 1 st_before)
slot("${R}" rc o e SLOT=1 BRANCH=feat/reset-me NO_CONFIGURE=ON)
check("NOT rc EQUAL 0" "MG-3441: an existing branch with an unmerged commit is refused without RESET_BRANCH")
check("e MATCHES \"branch feat/reset-me has 1 commit.s. that main does not contain\" AND e MATCHES \"RESET_BRANCH=ON\""
      "MG-3441: the refusal names the branch and RESET_BRANCH: [${e}]")
git_out("${R}" rm_after rev-parse refs/heads/feat/reset-me)
check("rm_after STREQUAL rm_before" "MG-3441: the refused branch keeps its commit (${rm_after})")
state("${R}" 1 st_after)
check("st_after STREQUAL st_before" "MG-3441: the slot is left as it was: ${st_after}")
slot("${R}" rc o e SLOT=1 BRANCH=feat/reset-me NO_CONFIGURE=ON RESET_BRANCH=ON)
check("rc EQUAL 0" "prepare reuses a clean slot")
check("NOT o MATCHES \"created slot-1\"" "reuse creates no worktree message")
check("o MATCHES \"RESET_BRANCH=ON moves feat/reset-me from ${rm_before} to main\""
      "MG-3441: the reset names the branch's old commit: [${o}]")
worktree_count("${R}" wt_after)
check("wt_after EQUAL wt_before" "reuse adds no worktree")
state("${R}" 1 st)
check("st STREQUAL \"feat/reset-me ${MAIN} clean\"" "existing branch reset to main and checked out: ${st}")
check("EXISTS \"${S1}/build/windows-msvc/CMakeCache.txt\"" "reuse keeps the build tree")

# --- MG-3441: a branch main already contains is checked out as it is (not moved to main) ---------------------------
git_out("${R}" c1 rev-parse main)
git_in("${R}" branch feat/old-merged "${c1}")
git_in("${R}" checkout -q main)
file(WRITE "${R}/main2.txt" "main moves on\n")
git_in("${R}" add main2.txt)
git_in("${R}" commit -q -m "main moves on")
git_out("${R}" MAIN rev-parse main)
slot("${R}" rc o e SLOT=1 BRANCH=feat/old-merged NO_CONFIGURE=ON)
check("rc EQUAL 0" "MG-3441: a branch contained in main is accepted")
state("${R}" 1 st)
check("st STREQUAL \"feat/old-merged ${c1} clean\"" "MG-3441: a contained branch is checked out as it is: ${st}")
check("o MATCHES \"on existing branch feat/old-merged\"" "MG-3441: the message says the branch was kept: [${o}]")
slot("${R}" rc o e SLOT=1 BRANCH=feat/new-from-main NO_CONFIGURE=ON)
state("${R}" 1 st)
check("rc EQUAL 0 AND st STREQUAL \"feat/new-from-main ${MAIN} clean\"" "MG-3441: a new branch still starts at main: ${st}")

# --- MG-3441: a detached slot with a commit no branch holds is refused; once a branch holds it, the slot is reused ----
git_in("${S1}" checkout -q --detach)
file(WRITE "${S1}/loose.txt" "loose work\n")
git_in("${S1}" add loose.txt)
git_in("${S1}" commit -q -m "loose work")
git_out("${S1}" loose rev-parse HEAD)
slot("${R}" rc o e SLOT=1 BRANCH=feat/new-from-main NO_CONFIGURE=ON)
check("NOT rc EQUAL 0 AND e MATCHES \"slot-1 is detached at ${loose} with 1 commit.s. that no branch or tag holds\""
      "MG-3441: a detached slot with a commit of its own is refused: [${e}]")
git_out("${S1}" loose_after rev-parse HEAD)
check("loose_after STREQUAL loose" "MG-3441: the refused slot stays at its commit (${loose_after})")
slot("${R}" rc o e SLOT=1 ACTION=release "${ECHO_PM}")
check("NOT rc EQUAL 0 AND e MATCHES \"slot-1 is detached at ${loose} with 1 commit.s. that no branch or tag holds\""
      "MG-3441: release refuses the same slot: [${e}]")
check("NOT o MATCHES \"PREMERGE\"" "MG-3441: the refused release runs no pre-merge check")
git_out("${S1}" loose_after rev-parse HEAD)
check("loose_after STREQUAL loose" "MG-3441: the slot stays at its commit after the refused release (${loose_after})")
git_in("${R}" branch feat/loose-kept "${loose}")
slot("${R}" rc o e SLOT=1 BRANCH=feat/new-from-main NO_CONFIGURE=ON)
state("${R}" 1 st)
check("rc EQUAL 0 AND st STREQUAL \"feat/new-from-main ${MAIN} clean\"" "MG-3441: reused once a branch holds it: ${st}")

# --- US1-5: check passes; argument list of the pre-merge command ----------------------------------------------------
slot("${R}" rc o e SLOT=1 BRANCH=feat/mg-701-x NO_CONFIGURE=ON RESET_BRANCH=ON)
slot("${R}" rc o e SLOT=1 ACTION=check "${ECHO_PM}")
check("rc EQUAL 0" "check exits with the pre-merge code 0")
check("o MATCHES \"PREMERGE check --repo [^\\n]*/\\\\.claude/worktrees/slot-1 --branch HEAD --base main --feature MG-701\""
      "pre-merge gets check --repo <slot> --branch HEAD --base main --feature MG-701: [${o}]")
slot("${R}" rc o e SLOT=2 ACTION=check "${ECHO_PM}" BASE=main)
check("rc EQUAL 0 AND NOT o MATCHES \"--feature\"" "no --feature for a branch without an MG id")
slot("${R}" rc o e SLOT=1 ACTION=check "PREMERGE_COMMAND=${CMAKE_COMMAND}|-E|true")
check("rc EQUAL 0" "check passes with a passing override")

# --- US1-5: release detaches at main and keeps the build tree -------------------------------------------------------
slot("${R}" rc o e SLOT=1 ACTION=release "${ECHO_PM}")
check("rc EQUAL 0" "release exits 0")
check("o MATCHES \"PREMERGE check \"" "release runs the pre-merge check")
check("o MATCHES \"agent_slot: slot-1 released \\\\(detached at main\\\\); its build trees are kept\"" "release message")
state("${R}" 1 st)
check("st STREQUAL \"HEAD ${MAIN} clean\"" "released slot is detached at main: ${st}")
check("EXISTS \"${S1}/build/windows-msvc/CMakeCache.txt\"" "release keeps the build tree")
git_out("${R}" br branch --list feat/mg-701-x)
check("NOT br STREQUAL \"\"" "release leaves the branch for the lead to delete")

# --- US1-6: release of a missing slot -----------------------------------------------------------------------------
slot("${R}" rc o e SLOT=5 ACTION=release "${ECHO_PM}")
check("rc EQUAL 0" "release of a missing slot exits 0")
check("o MATCHES \"agent_slot: slot-5 does not exist\"" "release of a missing slot says so")
check("NOT o MATCHES \"PREMERGE\"" "no pre-merge check for a missing slot")
state("${R}" 5 st)
check("st STREQUAL \"absent\"" "release creates no slot")

# --- CORE edge case: warning only, no core tree --------------------------------------------------------------------
slot("${R}" rc o e SLOT=3 BRANCH=feat/core CORE=ON CONFIGURE_PRESET=slotprobe)
check("rc EQUAL 0" "prepare with CORE=ON exits 0")
check("e MATCHES \"-Core is deprecated for agent slots \\\\(B6\"" "CORE=ON prints the B6 warning")
file(GLOB core_trees "${R}/.claude/worktrees/slot-3/build/*core*")
check("core_trees STREQUAL \"\"" "CORE=ON configures no core tree")

# --- list after release -------------------------------------------------------------------------------------------
slot("${R}" rc o e ACTION=list)
check("o MATCHES \"(^|\\n)slot-1  HEAD  clean  built\\n\"" "list shows the released slot detached: [${o}]")

git_in("${R}" worktree prune)
finish(r6_agent_slot_cmake)
