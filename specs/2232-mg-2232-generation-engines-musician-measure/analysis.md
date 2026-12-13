# Specification Analysis Report: MG-2232

The first version of these documents was written directly on 2026-12-12 and 2026-12-13, without the Spec Kit skills. The skills ran afterwards, on 2026-12-13, when the code was there; this report is from that run.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A1 | Ambiguity | MEDIUM | FR-003 | Changing the engine of a whole part does not always write its notes again | The record follows the notes (2026-12-12) |
| A2 | Underspecification | LOW | Assumptions | Engines that step in are not shown | Named as a limit (2026-12-12) |
| A3 | Coverage | HIGH | FR-003 | Bars regenerated in the window, as a variant or by an edit placed again did not reach the record. Found by the second reader | T007, T008 |
| A4 | Coverage | MEDIUM | FR-001 | The engine was changed but no bar written again: the overview named an engine that wrote nothing | T009 |
| A5 | Underspecification | MEDIUM | Edge Cases | Sections moved without the plan gave wrong bars | No list then: T009 |
| C1 | Convergence | MEDIUM | FR-001 | A part that was renamed without the plan lost its first engines in the list | No list then: T011 |
| C2 | Convergence | LOW | FR-002 | A new part with the name of a removed one took over the bars that the plan gives to that name | Own record: T012 |

**Coverage**

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T002, T009 |
| FR-002 | T002 |
| FR-003 | T003, T007, T008 |
| FR-004 | T004 |
| FR-005 | T004 |
| SC-001 | T001 |
| SC-002 | T001 |

Constitution: no conflict. Tasks without a requirement: those that compile, register, document or run the tests.

Requirements 7, tasks 12, coverage 100 percent, open findings 0, critical 0.

Convergence (`/speckit-converge`, 2026-12-13): the code was compared with every requirement, scenario and edge case; the gaps C1 and C2 were closed. The tests are written and compiled, not run.

## Run of its own (2026-12-13)

`/speckit-checklist`, `/speckit-analyze` and `/speckit-converge` ran once more for this feature alone.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A6 | Coverage | HIGH | FR-003 | A merge of versions kept only the record of the current version | Amendment 001 |
| A7 | Ambiguity | LOW | FR-003 | Bars in which single locked notes stay | Data model |

Coverage as above, checked again: 7 of 7 requirements and A-001 have a task. Constitution: no conflict. Critical: 0.

Convergence of this run: with amendment 001 the code meets every requirement, scenario and edge case; nothing else is open. Tests written and compiled, not run.
