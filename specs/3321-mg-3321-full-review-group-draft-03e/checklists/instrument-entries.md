# Instrument entries Checklist: MG-3321 Instrument request realised or fallback named

**Purpose**: Requirements quality for the instrument name lists, part binding, report statuses, CLI line and byte-identity
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are both name lists (catalogued and known-uncatalogued) written out in full? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the own part of every name, including each uncatalogued one, defined? [Gap, Spec §FR-002]
- [x] CHK003 - Is every fallback reason listed with its exact wording? [Completeness, Spec §FR-004, data-model.md]

## Requirement Clarity

- [x] CHK004 - Is "realised" defined by the program the part's track plays, not by the plan label? [Clarity, Spec §FR-004]
- [x] CHK005 - Is the program numbering (1-based, General MIDI name) of the printed line stated? [Clarity, Assumptions, contracts]
- [x] CHK006 - Is the binding rule for the next word (space or hyphen, part-word list) unambiguous? [Clarity, Clarifications]

## Scenario and Edge Coverage

- [x] CHK007 - Are the draft's failing fixtures (piano with no entry; silent substitution) named as rejected cases? [Coverage, Spec US1-3, US2-2]
- [x] CHK008 - Are repeated names, two names for one part, the limit of 8 and whole-word matching covered? [Edge Case]
- [x] CHK009 - Is the case of a part with no track in the song covered? [Edge Case, Spec US2-3]

## Consistency and Constraints

- [x] CHK010 - Is byte-identity stated for prompts without names, stored plans and Round1, with how it is shown? [Consistency, Spec §FR-006, SC-003]
- [x] CHK011 - Is the MG-2207 notice change consistent with the CLI line (named once, not twice)? [Consistency, Spec §FR-004a]
- [x] CHK012 - Are the no-send rule and the shared-file seam with the other prompt readers stated? [Constraint, Spec §FR-007, plan.md]

## Notes

- `/speckit-implement` reads this state; it does not change markers.
