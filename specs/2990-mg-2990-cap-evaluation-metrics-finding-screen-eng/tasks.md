---
description: "Task list for MG-2990 findings screen anchor and fix status"
---

# Tasks: MG-2990 Findings screen: bar anchor and fix status

**Input**: `specs/2990-mg-2990-cap-evaluation-metrics-finding-screen-eng/` (plan.md, spec.md, data-model.md, contracts/fix-status.md)

**Tests**: requested. **Feature CTest regex**: `^backlog\.mg_2990\.ac01_(anchor_fix_removed|planted)$` | **Regression regex**: `^(core\.agent_findings$|backlog\.mg_2526\.)`

**Planted faults**: `planted` mode builds a status with the head taken as the recorded revision (MG-2526-only behaviour) and requires the check to reject its "fact present" for the deleted note 12.

## Phase 1: Setup

- [ ] T001 Declare `FixKind`, `FixStatus` (kind "present | partly_removed | removed | cannot_tell"; removed note ids "empty unless partly_removed/removed"; removedAt; beyondCap; reason "cannot_tell only"), `anchorText(const AgentFinding&)` and `findingFixStatus(ws::WorkspaceService&, const FindingsView&)` in `include/midigenesis/orchestration/agent_findings.h`
- [ ] T002 Create `tests/core_standalone/findings_fix_status_check.cpp` (modes `fixed`, `planted`) and register it in `tests/agent_insight.cmake` after line 110 with `backlog.mg_2990.ac01_anchor_fix_removed` (PASS_REGULAR_EXPRESSION "findings_fix_status_check: OK fixed") and `backlog.mg_2990.ac01_planted` ("findings_fix_status_check: OK planted"), TIMEOUT 300

## Phase 2: User Story 1 - the anchor stays on its bar (P1)

- [ ] T003 [US1] Implement `anchorText` in `src/orchestration/agent_findings.cpp`: "TRACK, bar N" / "TRACK, bars N-M" + " (recorded at revision R8)" with R8 = the last 8 characters of the view revision's id (the first ones are the time and are the same for weeks); whole-song findings keep "whole song"
- [ ] T004 [US1] `fixed` mode, part 1: finding on Bass bar 6 citing note 12; after an edit to another track and after deleting note 12 the anchor text is unchanged

## Phase 3: User Story 2 - the screen shows that a fix removed the fact (P1)

- [ ] T005 [US2] Implement `findingFixStatus` in `src/orchestration/agent_findings.cpp`: head via `history(view.branch, 1)`; notes at R via `resolveFindingAt(song, view.revision, f)`; at head via `resolveFindingAt(song, head, f)`; no cited notes -> cannot_tell "no cited notes"; R not available -> "recorded revision not available"; R not on the first-parent line -> "recorded revision not on this branch"
- [ ] T006 [US2] Removal walk in `src/orchestration/agent_findings.cpp`: `historyFrom(branch, head, 500)` newest first until R, reversed; `snapshotAt` once per revision for all ids missing at the head; earliest absent revision per note; beyond the cap -> beyondCap "removed by or before" the head
- [ ] T007 [US2] `FixStatus::text()` per contracts/fix-status.md
- [ ] T008 [US2] `fixed` mode, part 2: present -> removed at the deleting revision; partly removed with 1 of 3 left; restored note -> present; no-notes finding -> cannot tell; 64 findings x 50 revisions under 1 s; `buildFindingsView(...).text()` byte-identical before and after the call
- [ ] T009 [US2] `planted` mode per the planted fault above

## Phase 4: Polish

- [ ] T010 Run the regression regex; record results in `specs/2990-mg-2990-cap-evaluation-metrics-finding-screen-eng/evidence/results.md`; targeted tests per cycle-time rule 2 plus `ctest --preset agent-ninja-product`

## Dependencies

T001 -> T002; T003 -> T004; T005 -> T006 -> T007 -> T008/T009; T010 last. US1 and US2 share only the header.

## Parallel examples

T003 (US1) and T005 (US2) touch different functions in one file: do them in sequence, but the test modes T004 and T008 can be written beside them.

## Implementation strategy

US1 then US2 in one branch (about 2 h); the agent findings panel display is a separate studio window split.
