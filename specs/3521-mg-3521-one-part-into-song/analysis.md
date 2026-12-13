# Specification Analysis Report: MG-3521

The first version of these documents was written directly on 2026-12-12 and 2026-12-13, without the Spec Kit skills. The skills ran afterwards, on 2026-12-13, when the code was there; this report is from that run.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A1 | Underspecification | MEDIUM | FR-004 | A song that is locked everywhere | Refused: nothing could be written (2026-12-12) |
| A2 | Ambiguity | LOW | SC-002 | Engines that play passing notes do not stay on chord notes | SC-002 names the usual chord engine |
| A3 | Inconsistency | MEDIUM | Clarifications | "The usual instrument of the role", but a part takes the sound that the role has in the song already | Clarification corrected |
| A4 | Underspecification | HIGH | Edge Cases | Key changes inside the song were neither in the spec nor in the code: the new part used the first key everywhere | Edge case, code and case: T006 |
| C1 | Convergence | MEDIUM | Edge Cases | The refusal of an unknown role or engine did not name the valid ones | Code corrected: T009 |

**Coverage**

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T002 |
| FR-002 | T002 |
| FR-003 | T003 |
| FR-004 | T002 |
| FR-005 | T003 |
| FR-006 | T002 |
| SC-001 | T001 |
| SC-002 | T001 |
| SC-003 | T003 |

Constitution: no conflict. Tasks without a requirement: those that compile, register, document or run the tests.

Requirements 9, tasks 9, coverage 100 percent, open findings 0, critical 0.

Convergence (`/speckit-converge`, 2026-12-13): the code was compared with every requirement, scenario and edge case; the gaps C1 were closed. The tests are written and compiled, not run.

## Run of its own (2026-12-13)

`/speckit-checklist`, `/speckit-analyze` and `/speckit-converge` ran once more for this feature alone.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A5 | Ambiguity | LOW | FR-001 | Two sections can have the same name | Contract: the name means all of them |
| A6 | Underspecification | LOW | Clarifications | Several parts can have the role | Contract: the sound of the first one |

Coverage as above, checked again: 9 of 9 requirements have a task. Constitution: no conflict. Critical: 0.

Convergence of this run: the code meets every requirement, scenario and edge case. One edge case, a song without sections, had no test case; it has one now. Tests written and compiled, not run.
