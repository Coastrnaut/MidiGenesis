# governance.r6_agent_slot_lost_work (MG-3441, MG-842): the refusals of cmake/agent_slot.cmake that keep a person's commits,
# as a short test for the gate. The whole script is tested by the slower governance.r6_agent_slot_cmake, _refusals, _builds.
#   - an existing branch with a commit main lacks is not moved to main without RESET_BRANCH=ON;
#   - a slot without a branch, at a commit no branch holds, is neither reused nor released;
#   - a slot with a changed file is not released.
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P slot_lost_work_test.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/slot_common.cmake")

set(R "${WORK}/repo")
set(S1 "${R}/.claude/worktrees/slot-1")
set(ECHO_PM "PREMERGE_COMMAND=${CMAKE_COMMAND}|-E|echo|PREMERGE")
file(REMOVE_RECURSE "${WORK}")
new_repo("${R}")

slot("${R}" rc o e SLOT=1 BRANCH=feat/work NO_CONFIGURE=ON)
check("rc EQUAL 0" "a slot is prepared: [${e}]")
file(WRITE "${S1}/work.txt" "work\n")
git_in("${S1}" add work.txt)
git_in("${S1}" commit -q -m "work")
git_out("${S1}" work rev-parse HEAD)
git_in("${R}" branch feat/unmerged "${work}")

# an existing branch with an unmerged commit
slot("${R}" rc o e SLOT=1 BRANCH=feat/unmerged NO_CONFIGURE=ON)
check("NOT rc EQUAL 0 AND e MATCHES \"branch feat/unmerged has 1 commit.s. that main does not contain\""
      "a branch with an unmerged commit is refused: [${e}]")
git_out("${R}" after rev-parse refs/heads/feat/unmerged)
check("after STREQUAL work" "the refused branch keeps its commit (${after})")

# a commit that no branch holds
git_in("${S1}" checkout -q --detach)
file(WRITE "${S1}/loose.txt" "loose\n")
git_in("${S1}" add loose.txt)
git_in("${S1}" commit -q -m "loose")
git_out("${S1}" loose rev-parse HEAD)
slot("${R}" rc o e SLOT=1 BRANCH=feat/next NO_CONFIGURE=ON)
check("NOT rc EQUAL 0 AND e MATCHES \"slot-1 is detached at ${loose} with 1 commit.s. that no branch or tag holds\""
      "a slot with a loose commit is not reused: [${e}]")
slot("${R}" rc o e SLOT=1 ACTION=release "${ECHO_PM}")
check("NOT rc EQUAL 0 AND e MATCHES \"slot-1 is detached at ${loose} with 1 commit.s. that no branch or tag holds\""
      "a slot with a loose commit is not released: [${e}]")
git_out("${S1}" after rev-parse HEAD)
check("after STREQUAL loose" "the slot stays at the loose commit (${after})")

# a changed file
git_in("${S1}" checkout -q feat/work)
file(WRITE "${S1}/work.txt" "changed\n")
slot("${R}" rc o e SLOT=1 ACTION=release "${ECHO_PM}")
check("NOT rc EQUAL 0 AND e MATCHES \"slot-1 has uncommitted changes; refusing to release it\""
      "a slot with a changed file is not released: [${e}]")
file(READ "${S1}/work.txt" text)
check("text STREQUAL \"changed\n\"" "the changed file is still there")

finish(r6_agent_slot_lost_work)
