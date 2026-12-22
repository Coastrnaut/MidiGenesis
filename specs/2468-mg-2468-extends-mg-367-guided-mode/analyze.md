# Specification Analysis Report: MG-2468

Run: 2026-12-22, after speckit-tasks. Artifacts: spec.md, plan.md, tasks.md, data-model.md, contracts/, constitution 3.1.0.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md Clarifications Q5 and Assumptions vs plan.md Structure Decision, contracts/inbox-edit-analysis.md | Spec says the edit opens the candidate's draft branch in the studio piano roll; plan and contract use a modal edit dialog with the layered roll editor on an in-memory copy, saved through `storeEditedCandidate` | Align the spec to the plan (dialog on a copy; the stored edit is a person version on the candidate's draft branch) |
| U1 | Underspecification | MEDIUM | data-model.md "Several edits"; tasks.md | Repeated edits ("newest undecided edit offered, earlier listed as superseded") have no task or test | Add the case to T005 and the inbox listing to T012 |
| F1 | Inconsistency | LOW | tasks.md Phase 5 | Analysis filling in `buildApprovalInbox` is mg_core code but sits in the 2468b studio split | Note that T012 is core code shipped with 2468b (its only reader is the inbox); acceptable |
| C1 | Coverage | LOW | spec.md FR-014; tasks.md | FR-014 (no provider path) is only covered by zero-call assertions in the Qt slots | Add the zero-dispatch assertion to the core checks (T005) as MG-367's check does |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T006, T019 |
| FR-002 | yes | T005, T006 |
| FR-003 | yes | T005, T007 |
| FR-004 | yes | T004, T005, T007 |
| FR-005 | yes | T005, T006 |
| FR-006 | yes | T011, T012 |
| FR-007 | yes | T011, T012 |
| FR-008 | yes | T009, T010 |
| FR-009 | yes | T015 |
| FR-010 | yes | T014, T016 |
| FR-011 | yes | T003, T004, T005 |
| FR-012 | yes | T018, T019, T021 |
| FR-013 | yes | T005, T011, T018 |
| FR-014 | yes | T005 (after C1), T011, T018 |
| SC-001..006 | yes | T005, T011, T009, T015, T014, planted faults PF-1..6 |

**Constitution alignment**: no conflict (Qt-free core, offline, no migration, honest labels, person-only decisions).

**Unmapped tasks**: none (T001, T002, T022, T023 are setup and governance).

**Metrics**: 14 FR, 6 SC, 23 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

## Resolution (applied in the same step)
- I1: spec Clarifications Q5 and Assumptions reworded to the dialog-on-a-copy design.
- U1: T005 gains the two-edits case; T012 lists earlier edits as superseded.
- F1: note added to tasks.md Split line.
- C1: T005 asserts no dispatch intent or request-journal attempt, as guided_mode_check does.

Re-check after the fixes: 0 findings open.
