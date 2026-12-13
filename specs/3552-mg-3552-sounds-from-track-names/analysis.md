# Specification Analysis Report: MG-3552

The first version of these documents was written directly on 2026-12-12 and 2026-12-13, without the Spec Kit skills. The skills ran afterwards, on 2026-12-13, when the code was there; this report is from that run.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A1 | Underspecification | HIGH | FR-003 | Unknown names play as piano; the export would still write that program | Such tracks are marked too (2026-12-12) |
| A2 | Inconsistency | HIGH | Clarifications, FR-004 | The piano took the choice away, and the sound that was heard already never counted as chosen; both against FR-004. Found by the second reader | Choice no longer recognised by the number; "none" is a choice of its own: T007, T008, T010 |
| A3 | Ambiguity | MEDIUM | FR-001 | "By the words of its name" did not say when a name counts as known | Rules of a name in FR-001; T011 |
| A4 | Inconsistency | LOW | data-model.md | A removed track was said to keep its mark; the code takes it away | Corrected |
| A5 | Underspecification | MEDIUM | Edge Cases | Copies: a song made from this one, a new part, the export of single lanes | The mark goes with the track: T009 |

**Coverage**

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T003, T011 |
| FR-002 | T003 |
| FR-003 | T004, T002 |
| FR-004 | T007, T008 |
| FR-005 | T003 |
| FR-006 | T002 |
| FR-007 | T004 |
| SC-001 | T001 |
| SC-002 | T001 |
| SC-003 | T001 |

Constitution: no conflict. Tasks without a requirement: those that compile, register, document or run the tests.

Requirements 10, tasks 11, coverage 100 percent, open findings 0, critical 0.

Convergence (`/speckit-converge`, 2026-12-13): the code was compared with every requirement, scenario and edge case; no gap was found. The tests are written and compiled, not run.

## Run of its own (2026-12-13)

`/speckit-checklist`, `/speckit-analyze` and `/speckit-converge` ran once more for this feature alone.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A6 | Underspecification | HIGH | FR-003, FR-004 | A merge of versions keeps only the marks of the current version, so a preview sound can get into MIDI files and a choice can get lost | Amendment 001: A-001, tasks A002, A003 |

Coverage: 10 of 10 requirements and A-001 have a task. Constitution: no conflict. Critical: 0.

Convergence of this run: A-001 is built, and every place that sets, copies or removes a track was read again (opening, lane export, song from source, new part, removal, the searches, merge). No further gap,
no new task. Tests written and compiled, not run.
