# Design Checklist: The louder of two meeting drum hits stays

**Purpose**: Check that the requirements for the header line, the meeting rule, the note, the rules versions and the unchanged
charts are complete, clear and consistent
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who did not write the spec judged the requirement's wording as met. It says nothing about the
code. The author leaves every box open.

## Requirement Completeness

- [ ] CHK001 - Is it stated where in the chart the line is read, in which dialects and in which chart versions? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated what happens with another word, no word, a second line and a line after the first pattern? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Are the lanes to which the rule applies named for both dialects? [Completeness, data-model.md]
- [ ] CHK004 - Is it stated what must not change when the line is written? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are all parts of the note named: lane, drum, section, bar, step, lines and loudness? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Is "place" defined so that two readers find the same tick, with rounding and the song's start? [Clarity, Spec §Key Entities]
- [ ] CHK007 - Is "loudest" defined as the written loudness, with the order of `vel=`, `fade=` and the spread? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the choice at equal loudness one fixed rule that doesn't depend on SEED? [Clarity, Spec §FR-002]
- [ ] CHK009 - Is it clear that a TAKE note stays also when it is the softer one, and what the note says then? [Clarity, Spec §FR-003, FR-006]
- [ ] CHK010 - Is it clear for which SEED the note counts? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK011 - Do the spec, the data model and the contract give the same meeting rule? [Consistency, Spec §FR-002, data-model.md, contracts/chart-hits.md]
- [ ] CHK012 - Does every point of research's ruling (a, b, c and the five tests) have a requirement that says the same? [Consistency, Spec §Clarifications]
- [ ] CHK013 - Is the reading of the ledger's "same written step" as "same place" stated, and is it consistent with the wanted flam? [Consistency, Spec §Assumptions]
- [ ] CHK014 - Are the severity of the note and the unchanged counts, exit codes and strict result consistent? [Consistency, Spec §FR-007]
- [ ] CHK015 - Is the rule that no text asks for the line consistent with the format reference that describes it? [Consistency, Spec §FR-009, contracts/chart-hits.md]

## Acceptance Criteria Quality

- [ ] CHK016 - Can each success criterion be measured with a number or a byte comparison? [Measurability, Spec §SC-001 to SC-007]
- [ ] CHK017 - Is the planted fault for the louder-hit test named? [Acceptance Criteria, Spec §SC-001]
- [ ] CHK018 - Is it stated which program's MIDI the unchanged charts are compared with? [Measurability, plan.md, research.md]

## Scenario and Edge Case Coverage

- [ ] CHK019 - Are more than two meeting hits, repeated patterns and hits over a section line covered? [Coverage, Spec §Edge Cases]
- [ ] CHK020 - Is it stated what happens to hits that are close but not at one place, and that this stays an open point? [Coverage, Spec §Edge Cases]
- [ ] CHK021 - Is it stated how records of each older rules version, and of an unknown one, are proved again? [Coverage, Spec §FR-008]
- [ ] CHK022 - Is it stated what an older program does with the line? [Coverage, Spec §Edge Cases]
- [ ] CHK023 - Is the joining of a reply whose header holds the line covered? [Coverage, Spec §FR-010]

## Dependencies & Assumptions

- [ ] CHK024 - Is the base branch with its rules versions named, and the fact that this feature lands after it? [Dependency, Spec §Assumptions]
- [ ] CHK025 - Is it stated that the archive comparison runs outside the repository and that only counts are kept? [Assumption, Spec §Assumptions]
- [ ] CHK026 - Is the effect on the locked CHART reading stated? [Assumption, Spec §Assumptions]
- [ ] CHK027 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap]
