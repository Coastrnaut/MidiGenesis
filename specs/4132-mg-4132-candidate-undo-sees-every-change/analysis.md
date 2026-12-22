# Specification Analysis Report: MG-4132 (before implement, 2026-12-22)

Read-only report of /speckit-analyze over spec.md, plan.md, tasks.md and the constitution, kept as the feature's record.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-006; plan R4 | No command applies or undoes a kept candidate, so AC-5's command-line part is met only through the shared rule on `studio chart patch` | Keep as decided; report to the lead as an open point |
| U1 | Underspecification | MEDIUM | candidate_flow.cpp:272 (reload, FR-014 of MG-3590) | The stop between commit and confirmation marks a candidate applied when the head's note hash equals the result's; with MG-4133 a controller-only candidate has equal note hashes for base and result | Use the whole-song rule there too (T012); keep the "[candidate id]" reason check |
| I1 | Inconsistency | LOW | tasks T013 | Whether the new GUI test needs a dropped-tests row is unknown until configure | Decide at T013 from the governance check |

No duplication, no vague terms, no constitution conflict (mg_core stays Qt-free; Apply untouched).

## FR / SC / AC table (where each is changed today, and its test)

| Item | Ledger AC | Code today (file:line) | Test (task) |
|------|-----------|------------------------|-------------|
| FR-001 | AC-1 | src/generators/candidate_record.cpp:164-172 (undo, note hash) | candidate_record_check.cpp (T004), test_candidate_every_change_gui.cpp (T005) |
| FR-002 | AC-1 | src/generators/candidate_record.cpp:169 (one fixed message) | T004, T005 |
| FR-003 | AC-2 | src/orchestration/candidates/candidate_flow.cpp:478-520 (undo commit, unchanged) | T005 |
| FR-004 | AC-3 | src/generators/candidate_record.cpp:115-134 (check, note hash at :131) | T007, T008 |
| FR-005 | AC-4 | candidate_record.cpp:49-60 (recordText), :187-200 (restore); candidate_flow.cpp:93-126, 128-180 (JSON) | T010, T011 |
| FR-006 | AC-5 | src/gui/candidate_flow_panel.cpp:180-193 (undoSelected, report) | T005, T008; chart patch cli (MG-4133 T005) |
| SC-001 | AC-1 | as FR-001 | T005 (5 of 5) |
| SC-002 | AC-2 | as FR-003 | T005 |
| SC-003 | AC-1 | planted P1 | T016 |
| SC-004 | AC-4 | as FR-005 | T010, T011, planted P4 |

Coverage: 6/6 FR and 4/4 SC have tasks; 17 tasks; 0 critical issues.

## Next actions

No critical issue: proceed to implement; fold U1 into T012.
