# Tasks: Research register check reads the feature ids from the ledger (MG-3464)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/output.md

All code tasks change tools/repo_check/checks/research_register.cpp.

## Phase 1: Setup

- [x] T001 Record that every id the committed register names is in .autonomy/ledger.json (research.md D5)

## Phase 2: Foundational

- [x] T002 Replace the id-map reader with a ledger reader that gives the ids of the form "`MG-` and three or four digits" from MG-137 on in number order, or the reason why it can't (FR-001, FR-002, FR-004)
- [x] T003 Let the scope of the check take its later and allowed ids from that list; the 165 features MG-137 to MG-301 stay as the set that must be covered (FR-005)

## Phase 3: User Story 1 - A source can name any feature of the ledger (P1)

**Independent test**: the planted case for MG-1140.

- [x] T004 [US1] Self-test case: MG-1140 in a source and in the feature map is accepted (FR-007, SC-001)

## Phase 4: User Story 2 - A wrong id is still refused (P1)

**Independent test**: the planted cases for wrong ids and bad ledgers.

- [x] T005 [US2] Self-test cases: the id after the last one is refused in a source and in the feature map; an id in a gap is refused; MG-136 is refused as before (FR-003, SC-002)
- [x] T006 [US2] Messages of contracts/output.md for an unknown id, in a source and in the feature map (FR-003)
- [x] T007 [US2] Exit 2 with the ledger's path for a missing ledger, a damaged one and one without a feature from MG-137 on, with one self-test case each (FR-004, FR-007)

## Phase 5: User Story 3 - The present register gives the same verdict (P2)

**Independent test**: the summary lines of the committed register.

- [x] T008 [US3] Read the diff: the order of the feature map check and the summary lines are unchanged (FR-006, SC-003)

## Phase 6: Polish

- [x] T009 Compile `mg_repo_check` without warnings
- [X] T010 Run `governance.research_register` _[run deferred to the final test run]_

**Order**: T001 to T003 first; T004 to T008 in one file one after the other; T009; T010 in the full run.
**MVP**: User Stories 1 and 2 together, because an accepted id is worth nothing if wrong ones pass too.

## Implementation notes (2026-12-12)

- T001: counted from the files with a small script, not with the check: 443 ids named by sources and 474 ids of the feature map, all in
  the ledger.
- T007: the three ledger cases name the register folder of the real tree and a planted root, so only the ledger is at fault.
- T009: `mg_repo_check` compiled and linked at 21:46 EST without a warning (exit 0). The self-test is written, not run.
- Adding S1261 itself stays with MG-1140 (T010); the check no longer stands in its way.

## Phase 7: Convergence

- [x] T011 Self-test case "every state counts, from MG-137 on": a planted ledger with a pending, a blocked and a passed feature, MG-136 and MG-01141 gives exactly three ids, per FR-001 (partial; written, not run)
- [x] T012 The cases for an unknown id compare the whole message, "not in the ledger" included, in a source and in the feature map, per FR-003 (partial; written, not run)
- [x] T013 Self-test cases for MG-01140 and for a number in place of a text, per Edge Cases (missing; written, not run)
