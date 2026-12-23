# Specification Analysis Report: MG-2522

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec Story 2 / tasks T008 | Whether Up on a note of a locked track reaches editRefused (and with which code) depends on the gesture's refusal path; the clarified trigger may give pianoroll.track_locked or a scope refusal. | Accept either code in the check as long as the next step matches the code's kind; record the observed code in the log. |
| U2 | Underspecification | LOW | spec Story 3 / T011 | The approvals tab of the composer pane needs a song workspace; the check must open one. | Note in T011 (workspace directory option). |
| C1 | Coverage | LOW | FR-009 | "No menu or shortcut change" has no task of its own. | Covered by the diff scope and the keyboard map test in T013. |

**Coverage**: FR-001..003 T002-T004; FR-004/005 T005-T008; FR-006 T009-T011; FR-007 T011; FR-008 T004/T008/T011; FR-009 T012/T013. SC-001..SC-005 mapped likewise. 100 %.

**Constitution**: no issue (wording in Qt-free core; no provider; locks read only; no screen-reader claim).

**Metrics**: 9 requirements, 5 success criteria, 13 tasks, coverage 100 %, ambiguities 0, duplications 0, critical 0.

**Next actions**: proceed to implement (U1 and U2 handled in the test).
