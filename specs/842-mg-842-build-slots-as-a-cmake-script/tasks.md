---
description: "Task list for MG-842 (R6-266) Build slots as a CMake script"
---

# Tasks: Build slots as a CMake script

**Input**: Design documents from `specs/842-mg-842-build-slots-as-a-cmake-script/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/agent-slot-cli.md, quickstart.md

**Tests**: required (preamble S5, test-first): `governance.r6_agent_slot_cmake`, `governance.r6_agent_slot_refusals`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Run `cmake --preset windows-msvc` in the slot and record the baseline test names with `ctest --preset windows-msvc-release -N` into .autonomy/evidence/MG-842/ctest-names-before.txt

## Phase 2: Foundational

- [X] T002 Register both tests in tests/governance/CMakeLists.txt next to the MG-841 tests (`-DROOT`, `-DWORK=<binary dir>/<name>`, `MG_PYTHON` from `Python3_EXECUTABLE` in ENVIRONMENT when defined, TIMEOUT 300, SKIP_RETURN_CODE 77 on the refusals test (no Python: reported as skipped, never passed), PASS_REGULAR_EXPRESSION `<name>: OK`, FAIL_REGULAR_EXPRESSION `FAIL `)
- [X] T003 Create the shared scratch-repository helpers (repo with copy of cmake/agent_slot.cmake, tiny `project(slotprobe NONE)` CMakeLists.txt, CMakePresets.json with configure preset `slotprobe` writing `build/windows-msvc`, .gitignore `.claude/` and `build/`; `run`, `check`, `slot_state` helpers) in tests/r6/agent_slot/slot_common.cmake

## Phase 3: User Story 1 - Prepare, list and release (Priority: P1) MVP

**Goal**: the four actions work on a scratch repository with the ps1's messages and git state.
**Independent Test**: governance.r6_agent_slot_cmake.

- [X] T004 [US1] Write tests/r6/agent_slot/slot_cmake_test.cmake (US1-1 prepare new slot: worktree registered, branch at main sha, clean, created/on-branch messages; US1-2 reuse with new branch and reset of an existing branch name, no new worktree; US1-3 configure creates build/windows-msvc/CMakeCache.txt and NO_CONFIGURE leaves a new slot cold; US1-4 list empty and list lines `slot-N  <branch|HEAD>  clean|DIRTY  built|cold` in name order on standard output; US1-5 check passes with an echo pre-merge showing `check --repo <slot> --branch HEAD --base main --feature MG-701`, release detaches at main and keeps the build tree; US1-6 release of a missing slot exits 0 with the message; CORE=ON warns and configures no core tree) and confirm it fails before cmake/agent_slot.cmake exists (red-phase log)
- [X] T005 [US1] Implement cmake/agent_slot.cmake per contracts/agent-slot-cli.md: inputs, root and slots dir, clean test, list, slot-number check, CORE warning, pre-merge command assembly from `PREMERGE_COMMAND` or `<python>;-I;<slot>/scripts/premerge_check.py` (`MG_PYTHON` first), check, release, prepare with `CONFIGURE_PRESET` (default `windows-msvc`), `cmake_language(EXIT)` for the check's code
- [X] T006 [US1] Run governance.r6_agent_slot_cmake until it passes; commit WIP

## Phase 4: User Story 2 - Refusals (Priority: P1)

**Goal**: no dirty slot released, no release after a failed pre-merge check, no state change on refusal.
**Independent Test**: governance.r6_agent_slot_refusals.

- [X] T007 [US2] Write tests/r6/agent_slot/slot_refusals_test.cmake (US2-1 modified and untracked change: release refused with "uncommitted changes", state unchanged; US2-2 prepare on a dirty slot refused with "finish or commit that work first", state unchanged; US2-3 failing override `cmake;-E;false` and the default pre-merge on a branch `feat/mg-701-x` with an unticked checklist item (real scripts/premerge_check.py copied, `{"features": []}` ledger on main): check exits non-zero with `UNTICKED`, release refused, slot stays on its branch; US2-4 unknown action, slot 0 and 9, prepare without branch, check on a missing slot refused, exit non-zero, nothing created; US2-5 mid-merge slot refused for prepare and release) and confirm it fails before the implementation (red-phase log)
- [X] T008 [US2] Complete the refusal paths in cmake/agent_slot.cmake until governance.r6_agent_slot_refusals passes; commit WIP

## Phase 5: User Story 3 - Parity and switch (Priority: P2)

**Goal**: same results as agent_slot.ps1, switch prepared.
**Independent Test**: parity harness run, empty diff apart from the CORE line.

- [X] T009 [US3] Write the throwaway parity harness .autonomy/evidence/MG-842/parity-harness.sh (two identical scratch repositories under the scratchpad, scenario list of spec US3-1, normalised output and state per step, both scripts) and run it; write .autonomy/evidence/MG-842/parity.md (scenario table, diff result, the CORE difference) with parity-ps1.txt and parity-cmake.txt
- [X] T010 [US3] Write .autonomy/evidence/MG-842/switch.md (wrapper text for scripts/agent_slot.ps1, CLAUDE.md / process-rules.md / brief edits, test_premerge_freshness.SlotRelease update, pre-switch check, rollback); scripts/agent_slot.ps1 stays byte-identical (`git diff main -- scripts/agent_slot.ps1` empty)

## Phase 6: Polish and evidence

- [X] T011 Portability grep of cmake/agent_slot.cmake and tests/r6/agent_slot/ for `powershell`, `cmd`, `windows.h`, `start /belownormal` (none) into .autonomy/evidence/MG-842/portability-grep.log
- [X] T012 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_agent_slot_cmake|governance\.r6_agent_slot_refusals)"` gives Total Tests: 2 (count-check.log); `ctest -N` names diff against T001 into .autonomy/evidence/MG-842/ctest-names.diff (only the 2 new names added)
- [X] T013 Merge main (commit at once), Release build (`-j 8`), run the named tests (named-tests.log) and the full Release ctest `-j 8` (release-full.log), rerun load-related failures alone; core-release build and tests: skipped (B6, gate covers)
- [X] T014 Write .autonomy/evidence/MG-842/README.md (command, exit code, sha256 per log, revision; home paths redacted); confirm `grep -c "\- \[ \]" specs/842-mg-842-build-slots-as-a-cmake-script/checklists/*.md` prints 0 for each file
- [ ] T015 Final report (P9) to the lead

## Dependencies

- T001 -> T002 -> T003 -> US1 (T004 -> T005 -> T006) -> US2 (T007 -> T008) -> US3 (T009, T010) -> T011..T015.
- US2 builds on the script of US1; US3 needs both.

## Parallel examples

- T009 and T010 touch different evidence files [could run in parallel]; T011 and T012 likewise.

## Implementation strategy

MVP = US1 (prepare/list/release/check with expected state). Then refusals (US2), then parity evidence and the
switch document (US3). Commit WIP after each phase.
