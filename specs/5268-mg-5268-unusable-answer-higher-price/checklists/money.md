# Money Checklist: An answer that can't be used counts at the higher price of two models

**Purpose**: Are the requirements about counted money complete, clear and free of contradictions? (not a test of the code)
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an outside reader. `[x]` means that the requirement's text is good enough, not that the code is done.

## Completeness

- [x] CHK001 (`closeout/converge-5268.md` at c50f725a52) Are all places named in which the studio counts money for an answer without a full usage? [Completeness, Spec §Background, FR-001]
- [x] CHK002 (`closeout/converge-5268.md` at c50f725a52) Is it said for every kind of answering model (dearer, cheaper, unknown, the asked one with a date, none named) what counts? [Completeness, Spec §FR-001, FR-003, FR-006, Edge Cases]
- [x] CHK003 (`closeout/converge-5268.md` at c50f725a52) Is it said what the request's own cost record books? [Completeness, Spec §FR-004]
- [x] CHK004 (`closeout/converge-5268.md` at c50f725a52) Is it said what a person reads when the higher price or no price is known? [Completeness, Spec §FR-003, FR-009]

## Clarity

- [x] CHK005 (`closeout/converge-5268.md` at c50f725a52) Is "dearer" defined so that two models with prices dearer in different parts can be compared? [Clarity, Spec §Background, Clarifications]
- [x] CHK006 (`closeout/converge-5268.md` at c50f725a52) Is "without a full usage" defined, with the good answer included? [Clarity, Spec §Background, Clarifications]
- [x] CHK007 (`closeout/converge-5268.md` at c50f725a52) Is "worst case" the same thing in every requirement? [Clarity, Spec §Background, FR-001]

## Consistency

- [x] CHK008 (`closeout/converge-5268.md` at c50f725a52) Do the rules for an unknown price agree with rulings 452 and 454, and is the difference from the paid test client explained? [Consistency, Spec §FR-003, Clarifications]
- [x] CHK009 (`closeout/converge-5268.md` line 155, outside reader, MET at 1ab51dfc05; FR-002 at b8af58b861 is that text, `closeout/box-verdicts-g14.md`, second batch) Do FR-002 (never less) and FR-006 (free errors stay free) stand beside each other without a contradiction? [Consistency, Spec §FR-002, FR-006]
- [x] CHK010 (`closeout/converge-5268.md` at c50f725a52) Does the text leave MG-5240's recorded rule for one usable count as it is? [Consistency, Spec §Assumptions]

## Measurability

- [x] CHK011 (`closeout/converge-5268.md` at c50f725a52) Can every amount in the success criteria be worked out by hand? [Measurability, Spec §SC-001]
- [x] CHK012 (`closeout/converge-5268.md` at c50f725a52) Is "the next request isn't sent" given as a number? [Measurability, Spec §SC-003]

## Coverage

- [x] CHK013 (`closeout/converge-5268.md` at c50f725a52) Is the request that sends a stored prompt covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 (`closeout/converge-5268.md` at c50f725a52) Is the asked model without a known price covered? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK015 (`closeout/converge-5268.md` at c50f725a52) Is it said that a record of the song project can't raise a reservation, and what happens instead? [Coverage, Spec §FR-005]
- [x] CHK016 (`closeout/converge-5268.md` at c50f725a52) Is it said what is left to other features (key list, paid test client, stopping)? [Scope, Spec §Assumptions, Clarifications]

## Dependencies & Assumptions

- [x] CHK017 (`closeout/converge-5268.md` at c50f725a52) Is the dependency on MG-5239's kept name stated, and what would be missing without it? [Dependency, Spec §Assumptions]
- [x] CHK018 (`closeout/converge-5268.md` at c50f725a52) Is the remaining risk (a dearer model without a known price) stated openly? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
