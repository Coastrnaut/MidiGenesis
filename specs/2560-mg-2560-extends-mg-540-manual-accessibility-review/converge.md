# Outside converge: MG-2560
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (12)
Skill result: tasks_appended (Phase 6, T015..T018)

The feature is not implemented at fc642405e1. spec.md says "Status: Draft (spec-ahead: specify..tasks and analyze only)"
and no task in tasks.md is ticked. Evidence: tests/gui/test_edit_contrast_walk.cpp does not exist; no file under src/,
tests/, tools/ or cmake/ names `r8_287` or MG-2560; ctest-fc64-names.tsv has no `backlog.r8_287.ac01` or
`backlog.r8_287.ac02`; tools/repo_check/checks/accessibility_review.cpp:35-39 still lists only the MG-540 sections and
scripts (no "## Surfaces"); docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md has no Surfaces section
and no NR6+, HC4+ or AX scripts (headings at :10-:239).
The MG-540 tests that exist and passed (they check the MG-540 scope, not this feature): `test_accessibility_review`
(tier_gate, Passed), `governance.accessibility_review` and `governance.accessibility_review_negative` (tier_fast,tier_gate, Passed).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | none: no walk exists (the product side is the studio Edit screen; the check is a test) | not reached | backlog.r8_287.ac01 not registered | not in the gate | none | none | missing |
| FR-002 | none (no walk; no fixes) | not reached | not registered | not in the gate | none | none | missing |
| FR-003 | none | not reached | not registered | not in the gate | failure line `theme scale object fg bg ratio target` (planned) | none | missing |
| FR-004 | review document has no "## Surfaces" (accessibility-review.md) | not reached | backlog.r8_287.ac02 not registered | not in the gate | owner scripts (planned NR6.., HC4.., AX1..) | none | missing |
| FR-005 | no new Expected announcements rows (accessibility-review.md:152) | not reached | test_accessibility_review covers only the MG-540 rows | Passed (MG-540 scope) | spoken names of new controls | none | missing |
| FR-006 | checker without Surfaces rule (accessibility_review.cpp:35-39) | not reached | governance.accessibility_review_negative lacks PF-3/PF-4 | Passed (MG-540 scope) | none | none | missing |
| FR-007 | existing MG-540 pending status and forbidden-claims section (accessibility-review.md:232, :239) cover old scripts only | partial | governance.accessibility_review (MG-540) | Passed | "pending" status | governance.accessibility_review (old scripts only) | missing for new scripts |
| FR-008 | n/a (process): no download in build/tests; but the AX scripts and the no-URL rule do not exist | n/a | none | - | none | none | - |
| FR-009 | n/a (process): applies to tests that do not exist yet | n/a | none | - | none | none | - |
| SC-001 | as FR-001/FR-002 | not reached | not registered | not in the gate | none | none | missing |
| SC-002 | as FR-004 | not reached | not registered | not in the gate | none | none | missing |
| SC-003 | as FR-005 | not reached | not registered | not in the gate | none | none | missing |
| SC-004 | as FR-007 (new results) | not reached | not registered | not in the gate | none | none | missing |
| SC-005 | planted faults PF-1..PF-4 not written | not reached | not registered | not in the gate | none | none | missing |

## Gaps
1. FR-001: no Edit-screen contrast walk (tests/gui/test_edit_contrast_walk.cpp absent; `backlog.r8_287.ac01` not registered).
2. FR-002: no 4.5:1 / 3:1 per-widget check and no fixes.
3. FR-003: no failing-pair report, no empty-walk failure.
4. FR-004: no Surfaces section in docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md.
5. FR-005: no new Expected announcements rows.
6. FR-006: checker rule absent (tools/repo_check/checks/accessibility_review.cpp:35-39); `backlog.r8_287.ac02` not registered.
7. FR-007: no pending status for new scripts (they do not exist).
8. SC-001: not measured.
9. SC-002: not measured.
10. SC-003: not measured.
11. SC-004: not measured for new scripts.
12. SC-005: planted faults PF-1..PF-4 not written.
None of these is a money, privacy, lost-work or wrong-notes gap.
