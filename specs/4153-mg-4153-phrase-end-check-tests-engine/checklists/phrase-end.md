# Requirements Quality Checklist: phrase-end check reads the engine (MG-4153)

**Purpose**: Unit tests for the requirements: what "closed" means, where the facts come from, the planted fault and
the compiled case.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer found the requirement well written; it says nothing about the code. Boxes stay open for a reader.

## Requirement Clarity

- [ ] CHK001 Is "closed" defined so that two readers judge the same end the same way (which note, which target, until when)? [Clarity, Spec §FR-002]
- [ ] CHK002 Is "the cadence chord" bounded with a start and an end that a reader can find in the plan? [Clarity, Spec §Key Entities]
- [ ] CHK003 Is "the facts the compiler gives it" named precisely enough to know which inputs are captured and which are not? [Clarity, Spec §FR-001]
- [ ] CHK004 Is "the rule switched off" defined as a change to the inputs only, with no change to the engine? [Clarity, Spec §Clarifications]

## Requirement Completeness

- [ ] CHK005 Are the 8 phrase engines listed or defined by a rule a reader can apply without the code? [Completeness, Spec §Assumptions]
- [ ] CHK006 Is the plan (key, chords, sections, cadence spacing) stated so that "4 declared ends" can be counted? [Completeness, Spec §US1]
- [ ] CHK007 Is the outcome defined for an engine that fails the direct check (report, not loosen)? [Completeness, Spec §Clarifications]
- [ ] CHK008 Is the compiled case's expected result stated, and is it clear that it documents the compiler, not the engine? [Completeness, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 Do SC-002 ("at least one end not closed") and US1 scenario 2 agree on whether the count is per engine over all seeds? [Consistency]
- [ ] CHK010 Do FR-006 (no product change) and the lead ruling on library-level tests agree with the user's-way rule of the brief? [Consistency, Spec §Assumptions]

## Scenario and Edge Coverage

- [ ] CHK011 Is an end with no note in the cadence chord covered, and does it count as not closed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is it stated that ends the plan does not declare are neither told nor checked? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is register folding by the registry addressed, so a folded target still counts as a target? [Gap]

## Dependencies and Assumptions

- [ ] CHK014 Is the dependency on MG-2714's plan and tests stated, including that those tests stay unchanged? [Dependency, Spec §FR-006]
- [ ] CHK015 Is the assumption that no command, window or MCP tool hands phrase ends to an engine backed by a source? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
