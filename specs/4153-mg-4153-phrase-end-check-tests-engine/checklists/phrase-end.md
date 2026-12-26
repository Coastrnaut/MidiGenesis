# Requirements Quality Checklist: phrase-end check reads the engine (MG-4153)

**Purpose**: Unit tests for the requirements: what "closed" means, where the facts come from, the planted fault and
the compiled case.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer found the requirement well written; it says nothing about the code. Boxes stay open for a reader.

## Requirement Clarity

- [x] CHK001 Is "closed" defined so that two readers judge the same end the same way (which note, which target, until when)? [Clarity, Spec §FR-002] (outside reader, gate 4c review 2026-12-25: met: FR-002 and Key Entities (latest note starting in the cadence chord, target pitch class, sounds to the phrase end))
- [x] CHK002 Is "the cadence chord" bounded with a start and an end that a reader can find in the plan? [Clarity, Spec §Key Entities] (outside reader, gate 4c review 2026-12-25: met: Key Entities, from the start of the cadence's last chord to the end of the phrase)
- [x] CHK003 Is "the facts the compiler gives it" named precisely enough to know which inputs are captured and which are not? [Clarity, Spec §FR-001] (outside reader, gate 4c review 2026-12-25: met: Key Entities, Engine facts lists first bar, length, place in the form, register, chords and phrase ends)
- [x] CHK004 Is "the rule switched off" defined as a change to the inputs only, with no change to the engine? [Clarity, Spec §Clarifications] (outside reader, gate 4c review 2026-12-25: met: Clarifications 2026-12-22 Q3, the recorded facts reused with the phrase ends removed)

## Requirement Completeness

- [x] CHK005 Are the 8 phrase engines listed or defined by a rule a reader can apply without the code? [Completeness, Spec §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions lists the eight engines by id)
- [x] CHK006 Is the plan (key, chords, sections, cadence spacing) stated so that "4 declared ends" can be counted? [Completeness, Spec §US1] (outside reader, gate 4c review 2026-12-25: met: Assumptions, C major, two eight-bar sections, I | IV | V | I authentic, an end every four bars)
- [x] CHK007 Is the outcome defined for an engine that fails the direct check (report, not loosen)? [Completeness, Spec §Clarifications] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q1, the check fails and names the engine; it is not loosened)
- [x] CHK008 Is the compiled case's expected result stated, and is it clear that it documents the compiler, not the engine? [Completeness, Spec §FR-005] (outside reader, gate 4c review 2026-12-25: met: US2 AS2 and FR-005, the compiled case shows the compiler closes the phrase)

## Requirement Consistency

- [x] CHK009 Do SC-002 ("at least one end not closed") and US1 scenario 2 agree on whether the count is per engine over all seeds? [Consistency] (outside reader, gate 4c review 2026-12-25: met: both read per engine over 4 ends x 5 seeds (20 ends))
- [x] CHK010 Do FR-006 (no product change) and the lead ruling on library-level tests agree with the user's-way rule of the brief? [Consistency, Spec §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions records the lead ruling that the library-level check is the person's way here, with FR-006)

## Scenario and Edge Coverage

- [x] CHK011 Is an end with no note in the cadence chord covered, and does it count as not closed? [Edge Case, Spec §Edge Cases] (outside reader, gate 4c review 2026-12-25: met: Edge Cases, first line)
- [x] CHK012 Is it stated that ends the plan does not declare are neither told nor checked? [Coverage, Spec §Edge Cases] (outside reader, gate 4c review 2026-12-25: met: Edge Cases, second line)
- [x] CHK013 Is register folding by the registry addressed, so a folded target still counts as a target? [Gap] (outside reader, gate 4c review 2026-12-25: met: Edge Cases, third line (an octave keeps the pitch class))

## Dependencies and Assumptions

- [x] CHK014 Is the dependency on MG-2714's plan and tests stated, including that those tests stay unchanged? [Dependency, Spec §FR-006] (outside reader, gate 4c review 2026-12-25: met: FR-006 and Assumptions, backlog.r8_441.ac02/.ac03 unchanged)
- [x] CHK015 Is the assumption that no command, window or MCP tool hands phrase ends to an engine backed by a source? [Assumption, Spec §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions, search of 2026-12-22)

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
