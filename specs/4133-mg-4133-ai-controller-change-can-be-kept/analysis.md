# Specification Analysis Report: MG-4133 (before implement, 2026-12-22)

Read-only report of /speckit-analyze over spec.md, plan.md, tasks.md and the constitution, kept as the feature's record.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec US2; tasks T009 | In the panel a reply that changes nothing is refused earlier by the reply check (`ai.verb.no_op`, src/ai/verbs.cpp), so the store's `candidate.unchanged` is reached only by the core test and by `studio chart patch` | Spec US2: name both codes (panel ai.verb.no_op, store candidate.unchanged) |
| U1 | Underspecification | LOW | tasks T010 | A second identical reply may not be a duplicate if the call record id differs per call | At implement, if the ids differ, use another store refusal that the panel can reach and record which |
| D1 | Dependency | LOW | plan | Relies on MG-4132 T002/T003 and MG-4132 U1 (reload rule) | Implement MG-4132's foundation first |

No constitution conflict: mock transport only, no resend, mg_core Qt-free.

## FR / SC / AC table (where each is changed today, and its test)

| Item | Ledger AC | Code today (file:line) | Test (task) |
|------|-----------|------------------------|-------------|
| FR-001 | AC-1, AC-2 | src/generators/candidate_record.cpp:69 (unchanged by note hash) | candidate_record_check.cpp (T003, T008), chart_patch_check.cpp (T005) |
| FR-002 | AC-1 | src/generators/candidate_record.cpp:49-60 (recordText) | T003 |
| FR-003 | AC-1 | src/orchestration/candidates/candidate_flow.cpp:93-180 (JSON), :272 (reload) | T003, T004 |
| FR-004 | AC-1 | src/gui/ai_verb_panel.cpp:558 (kept line) | test_ai_verbs_gui.cpp (T004) |
| FR-005 | AC-3 | src/gui/ai_verb_panel.cpp:559-564 (clears the reply); src/gui/ai_verb_preview.cpp:124-151 | T010 |
| SC-001 | AC-1 | as FR-001 | T003, T004 (2 of 2) |
| SC-002 | AC-2 | as FR-001 | T008, T009 |
| SC-003 | AC-1 | planted P3 | T015 |
| SC-004 | (stored ids) | as FR-002 | MG-4132 T010 |
| SC-005 | AC-3 | as FR-005 | T010, planted P5 |

Coverage: 5/5 FR and 5/5 SC have tasks; 16 tasks; 0 critical issues.

## Next actions

Fix I1 in the spec wording (no FR/SC id change), then implement.
