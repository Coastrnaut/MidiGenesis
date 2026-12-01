# /speckit-analyze MG-394 (2026-12-01)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| G1 | Coverage | MEDIUM | checklist CHK017 | No explicit keyboard/spoken-name requirement for the page controls | Every control gets an accessible name and the page normalizes Tab keys (MG-528 helper); test_simple_mode checks names; recorded for the reviewer |
| I1 | Inconsistency | LOW | spec FR-004 vs flow "Empty" | "Describe your song" is a next action but not a button | Plan: empty state shows the text and focuses the description field; no separate button (not primary) |
| U1 | Underspecification | LOW | SC-004 | "same song" measured by note count only | Harness compares note counts of the window document and a read-only reopen of the workspace head; the core path (MG-327) already proves exact score equality |

Coverage: FR-001 T006,T009-T011; FR-002 T005,T006; FR-003 T002,T005; FR-004 T005; FR-005 T002,T010; FR-006 T003,T006;
FR-007 T006; FR-008 T006; FR-009 T008. SC-001 T008; SC-002 T002,T003; SC-003 T002; SC-004 T008.

Metrics: 9 FR + 4 SC, 14 tasks, coverage 100%, 0 open ambiguities, 0 duplications, 0 critical, 0 high. Constitution
aligned (offline page, Qt-free core, honest progress). Proceed.
