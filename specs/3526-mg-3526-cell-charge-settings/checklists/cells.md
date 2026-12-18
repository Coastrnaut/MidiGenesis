# Requirements Checklist: bench cells (MG-3526)

**Purpose**: Review spec, plan and contract before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

## Completeness

- [x] CHK001 Are all bench fields listed with types and the null rule? [Spec FR-001, data-model.md]
- [x] CHK002 Is every state defined with its source state? [Spec FR-003]
- [x] CHK003 Is the charge rule given per route, including the source text? [Spec FR-004, research R3]
- [x] CHK004 Are both CLI forms specified with exit codes and error codes? [contracts/factory-cells.md]

## Clarity

- [x] CHK005 Is "cut last line" defined testably (no final newline, unparseable, empty file)? [Spec FR-006, contract]
- [x] CHK006 Is "old" defined (no bench part) and what an old line shows? [Spec FR-005, Clarifications]
- [x] CHK007 Is it clear which attempt a cell's line uses (the last)? [Spec Edge Cases]

## Consistency

- [x] CHK008 Do the clarifications (no new attempt schema, status unchanged) agree with FR-002 and FR-008? [Consistency]
- [x] CHK009 Is the estimate defined per call, never cumulative, consistently in spec and data model? [Spec US1, data-model]

## Safety, privacy and the guard rail

- [x] CHK010 Is it stated that no existing record field, cap, consent, plan, order or send behaviour changes? [Spec FR-002, SC-004]
- [x] CHK011 Is it stated that no request, reply or system text is printed? [Spec FR-007]
- [x] CHK012 Is it stated that the billed charge is never invented (null with a source)? [Spec FR-004, research R3]
- [x] CHK013 Is it stated that a dead runner leaves a cell readable as stopped? [Spec Edge Cases, research R4]

## Acceptance

- [x] CHK014 Does each user story have Given/When/Then scenarios? [Spec US1, US2]
- [x] CHK015 Are the success criteria checkable by the named test? [Spec SC-001..004, quickstart]
