# Tasks: Build output of finished or idle work folders goes with one command (MG-4425)

**Input**: specs/4425-mg-4425-idle-build-trees-go/ (spec.md, plan.md, research.md, data-model.md,
contracts/builds-command.md, quickstart.md)

**Tests**: requested: one planted case per "never" rule that is deleted wrongly when the rule is taken out (SC-002). The
planted folders are made by the test in its own work folder; a protected name is put together at run time, so no such
path is ever committed. A box is ticked only with the test run named beside it.

## Phase 1: Setup

- [X] T001 Planted repository in tests/r6/agent_slot/slot_builds_test.cmake: main plus work folders of each kind, build trees made by hand (cache, a few files), a token folder of its own; helpers for one run of the command, for reading one tree's line and for a fingerprint of all files — slot_builds_test.cmake run directly on 2026-12-23: 104 PASS, OK

## Phase 2: Foundational

- [X] T002 [P] New cases in tests/governance/build_token_test.cmake: while the wrapped command runs, `<token>.owner` holds "line 1: the folder the command was started in, line 2: the command"; afterwards the file is gone, also after a failing command — build_token_test.cmake run directly: OK (51 cases)
- [X] T003 cmake/build_token.cmake: write the record after the token is taken, remove it before the wrapper ends; describe it in the header — the same run

## Phase 3: User Story 1 - See what could go (Priority: P1)

**Goal**: one line for each build tree with "would go" or "kept", GB and reason; nothing changes.

**Independent Test**: slot_builds_test.cmake, dry run part.

- [X] T004 [US1] Cases: merged and unused gives "would go" with GB and reason; not merged and idle gives "would go"; recently used is kept; a branch without a commit of its own is not merged; a folder on no branch is idle only; the fingerprint is the same before and after — the run of T001
- [X] T005 [US1] cmake/idle_builds.cmake: folders from Git, trees below `build/`, the checks in the order of plan.md, the walk with sizes, the lines and the sum of contracts/builds-command.md — the run of T001
- [X] T006 [US1] cmake/agent_slot.cmake: ACTION=builds, header text, list of actions in the refusal — the run of T001

## Phase 4: User Story 3 - Work and protected things are never lost (Priority: P1)

**Goal**: each "never" rule holds, also with the delete option.

**Independent Test**: slot_builds_test.cmake, one case per rule.

- [X] T007 [US3] Cases: changed file; unknown file; unfinished merge; running program from the tree; token held by this folder; token held without a record; main checkout; own folder; locked folder; protected folder name; folder below a protected name; extra name from PROTECT; folder beside the trees; cache of another folder; semicolon in a name; Git failing for one folder while the others are handled — the run of T001
- [X] T008 [US3] Cases: an entry with a protected name (folder with a file, and a single file, in mixed case) is there unchanged after the removal, the rest is gone, the line gives the number and says that the folder stays; a link to a folder outside leaves that folder unchanged — the run of T001
- [X] T009 [US3] cmake/idle_builds.cmake: the checks for these cases — the run of T001

## Phase 5: User Story 2 - Remove exactly the listed ones (Priority: P1)

**Goal**: the delete option removes exactly the trees of the list.

**Independent Test**: slot_builds_test.cmake, delete part.

- [X] T010 [US2] Cases: the set removed equals the set listed; everything else has the same fingerprint; read-only files go too; a removal broken off halfway is finished by the next run; refusal while gate.lock is held; refusal while QUIET exists; nothing to do gives one line — the run of T001
- [X] T011 [US2] cmake/idle_builds.cmake: removal with marker, entry by entry around protected names, refusals, exit codes — the run of T001
- [X] T012 Plants: each rule taken out of a copy of cmake/idle_builds.cmake in turn; for each one the test must fail in exactly the case of that rule; list of rule and case in converge.md — 28 plants, 2026-12-23

## Phase 6: Polish

- [X] T013 (windows-ci run 52648030020 on a14ae37733, job logs: governance.r6_agent_slot_builds no. 3346, governance.build_token no. 3349, r6_agent_slot_cmake no. 3344 and r6_agent_slot_refusals no. 3345 Passed; the test and cmake/agent_slot.cmake are the same on b40115a3d4) Register governance.r6_agent_slot_builds in tests/governance/CMakeLists.txt, add it to tests/gate_scope.cmake beside r6_agent_slot_refusals and to tests/governance/dispositions.json; tests/test-audit.tsv is regenerated from a configured tree (integration builder); run it with governance.build_token and the two older slot tests
- [X] T014 [P] docs/guides/build.md: the command, both times, the delete option, what is never removed (FR-015) — docs/guides/build.md, section 6

## Dependencies

T001 before T004, T007, T008, T010. T002 before T003. T005 and T006 before T009, T011. T012 after T011. T014 can go beside.

## Implementation strategy

Story 1 and story 3 together are the first useful step: a list that can be trusted. Deletion comes last.

## Phase 7: Convergence

- [X] T015 Case in tests/r6/agent_slot/slot_builds_test.cmake: a file that cannot be removed; the rest goes, the line names
  the number left, the command ends with an error, and the next run takes the rest, per Edge Cases (partial) — 107 checks passed 2026-12-23

## Phase 8: Convergence

- [X] T016 (the same CI run: governance.r6_agent_slot_builds no. 3346 in job test (2), governance.build_token no. 3349 in job test (5), both Passed) Show governance.r6_agent_slot_builds and governance.build_token green on a recorded run of the commit (CI log, or the gate with GATE_STEPS including the full governance scope), or record why the full-scope CI run is the proof; today both are excluded from the product gate by tests/gate_scope.cmake:55-59, per FR-001..FR-014, SC-001..SC-004 (partial)
