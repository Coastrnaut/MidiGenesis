# Tasks: Findings navigation linked to an immutable revision (MG-2526)

**Input**: Design documents from `specs/2526-mg-2526-extends-mg-472-agent-findings-view/`

**Tests**: requested (backlog.mg_2526.ac01_revision_link, _planted).

## Phase 1: Setup

- [ ] T001 Keep RESUME.md in the spec folder while the id is in progress

## Phase 2: Foundational

- [ ] T002 Add `std::string revision` to NavigationTarget, `std::string revision, token` to FindingsView, and declare `resolveFindingAt` and `findingsViewStale` (contracts/revision-link.md) in include/midigenesis/orchestration/agent_findings.h

## Phase 3: User Story 1 - Navigation reproduces the version the view showed (P1)

**Independent test**: `backlog.mg_2526.ac01_revision_link` passes.

- [ ] T003 [US1] In src/orchestration/agent_findings.cpp: buildFindingsView sets view.revision/token from the head snapshot and every target's revision; implement resolveFindingAt (snapshotAt, then resolveTarget with the finding's track, bar, bars, noteIds; revision set) and findingsViewStale (head token of view.branch != view.token); no text() changes
- [ ] T004 [US1] Write tests/core_standalone/findings_revision_link_check.cpp mode `link`: a session with a recorded critic report citing notes (the MG-472 fixture pattern); build the view at H1; record each target and the view text; the person deletes a cited note and shifts a bar; resolveFindingAt(H1) equals the recorded target for every finding (track, bars, ticks, sections, notes, missing notes, in-song, revision); the rebuilt view lists the note as missing and names the new head; findingsViewStale true before rebuild and false after; an unknown revision is refused and the event count is unchanged; the old view text equals its recorded copy; print the OK line

## Phase 4: User Story 2 - The check catches head-based navigation (P2)

**Independent test**: `backlog.mg_2526.ac01_planted` passes.

- [ ] T005 [US2] Mode `planted`: run the same link assertions with a resolver that ignores the revision and uses the branch head; it must fail; print the OK line
- [ ] T006 Register program `findings_revision_link_check` (mg_core) and both tests with their OK lines and TIMEOUT 300 in tests/agent_insight.cmake

## Phase 5: Polish

- [ ] T007 Add both test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)
- [ ] T008 Build mg_core_tests and run `^(backlog\.mg_2526\.|core\.agent_findings$|governance\.(gate_core_step_dropped_list|r6_test_honesty)$)` plus the agent findings GUI test if one reads these structs
- [ ] T009 Delete RESUME.md and commit

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.

## Implementation Strategy

MVP is US1; US2 proves the check.
