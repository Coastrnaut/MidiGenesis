# Reference Requirements Checklist: Normative MGChart format reference (MG-3682)

**Purpose**: Unit tests for the requirements of the format reference: completeness, precedence, refusals, test design,
no product change and readability
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Does the spec require one entry per catalogue id, and say what marks an entry? [Completeness, Spec §FR-002]
- [x] CHK002 Are the fields of an entry listed in a fixed order? [Completeness, Spec §FR-003]
- [x] CHK003 Is every piece of shared syntax that the directives depend on named for one definition (comments, fences, END OF SONG, repeats, separators, notes, shapes, marks, numbers, places, options)? [Completeness, Spec §FR-004]
- [x] CHK004 Is the time base fully required (PPQ, ticks per step, bar sizes, unit, swing and its exceptions, late, looseness, timing rule versions)? [Completeness, Spec §FR-005]
- [x] CHK005 Are all the stopping conditions that produce no MIDI named with their codes, the check's `chart.fatal` included? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is "accepted" defined in terms of an observable report? [Clarity, Spec §Clarifications]
- [x] CHK007 Is it clear which diagnostic code an entry gives when the reader's code and the check's code differ? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK008 Are TAKE units (ticks, PPQ, origin) stated without ambiguity? [Clarity, Spec §Input, FR-005]
- [x] CHK009 Is "normative" defined, including what happens when the reference and the product later disagree? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 Do the exempt ids of the leading-word check agree between the spec and the data model? [Consistency, Spec §FR-010, data-model.md]
- [x] CHK011 Do the example names agree between FR-011, the data model and the layout contract? [Consistency, Spec §FR-011]
- [x] CHK012 Is "exactly one entry per id" consistent with catalogue ids that appear in two rows? [Consistency, research.md R2]

## Acceptance Criteria Quality

- [x] CHK013 Are the test's failure messages specified so a failure names the id? [Measurability, Spec §FR-009, contracts]
- [x] CHK014 Is each success criterion either measured by the feature's test or explicitly marked as research's judgement? [Measurability, Spec §SC-001..SC-005]
- [x] CHK015 Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK016 Are the precedence pairs research asked for all required (swing chain, TAKE vs KIT, over, mutes vs derived, repeated TEMPO, repeated header lines, CLEAR/DROP/BARS order)? [Coverage, Spec §FR-006]
- [x] CHK017 Are the three placement contexts of an unknown word distinguished? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are boundary values listed for every bounded value the catalogue tests? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is the behaviour after a refused line (skip and go on, what a refused PAT leaves behind) required? [Coverage, Spec §Edge Cases, FR-007]

## Non-Functional, Dependencies and Assumptions

- [x] CHK020 Is "no product behaviour change" stated as a requirement with a measurable check (MIDI bytes, codes, guides, sheet hashes)? [Non-Functional, Spec §FR-008, SC-005]
- [x] CHK021 Is the readability rule (plain words, no regular expressions) a stated requirement? [Non-Functional, Spec §FR-012]
- [x] CHK022 Are the dependency on the MG-3674 catalogue and the docs-file decision recorded as assumptions? [Assumption, Spec §Assumptions]
- [x] CHK023 Is it stated that the prompt guides are out of scope and why? [Assumption, Spec §FR-008, Assumptions]
- [x] CHK024 Are the test's evidence logs named? [Traceability, quickstart.md]

## Notes

- Reviewed against spec.md, plan.md, data-model.md, contracts/reference-layout.md, research.md and quickstart.md.
