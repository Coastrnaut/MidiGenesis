# Integrity and Test Design Checklist: Automatic revision starts from the song

**Purpose**: Unit tests for the requirements of MG-4158: what the draft keeps, what is refused before any write, and how each acceptance criterion is tested
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Are all kinds of stored song data that the draft must keep named (notes with numbers, locks, region locks, settings, intent constraints, plan state)? [Completeness, Spec §FR-001, §FR-009]
- [ ] CHK002 Is the part of the song a draft may change defined separately for each arm? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all refusal cases that are checked before any work listed, each with its named reason? [Completeness, Spec §FR-005, contracts/auto-revise.md]
- [ ] CHK004 Is it stated that nothing is written on each refusal (no branch, main unchanged)? [Completeness, Spec §FR-005, §SC-004]
- [ ] CHK005 Is the fate of a round that would change locked music specified (refused round versus refused run)? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [ ] CHK006 Is "the plan main holds" defined precisely enough to decide a match (canonical comparison)? [Clarity, Spec Clarifications]
- [ ] CHK007 Is "the starting version" defined as one specific version, including when main moves during the run? [Clarity, Spec §FR-008, Key Entities]
- [ ] CHK008 Is "only the located part" quantified with the note fields compared (number, start, length, pitch, loudness)? [Clarity, Spec US1 scenario 1]

## Requirement Consistency

- [ ] CHK009 Do the resample requirements agree between User Story 1 scenario 2, User Story 4 scenario 4, FR-002 and Clarifications? [Consistency]
- [ ] CHK010 Is AC-5 (one behaviour, no option) consistent with FR-006 and the MG-682 test input? [Consistency, Spec §FR-006, research.md]

## Acceptance Criteria Quality

- [ ] CHK011 Does each acceptance criterion AC-1..AC-4 map to a success criterion with a count? [Measurability, Spec §SC-001..004]
- [ ] CHK012 Is a planted fault required for every acceptance test, and is it named (the old seed 1 start)? [Measurability, Spec §SC-005]
- [ ] CHK013 Is the user's way (the real command line) named for every acceptance test, with a reason why the window is not one? [Coverage, Spec Assumptions, US1-US4 Independent Test]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are the exception flows covered: no plan, another plan, missing part, tempo or metre changed? [Coverage, Spec US4]
- [ ] CHK015 Are edge cases for the located part itself covered (part deleted, edit inside the located bars, lock on the located bars)? [Edge Case, Spec Edge Cases, US3 scenario 2]
- [ ] CHK016 Is the case of a constraint already met (no round improves) specified? [Edge Case, Spec US2 scenario 2]

## Dependencies and Assumptions

- [ ] CHK017 Are the extended features (MG-682, MG-2720, MG-1544, MG-4040) and their kept tests named? [Dependency, Spec §SC-006]
- [ ] CHK018 Is the assumption that no recorded hash depends on the old start backed by a named source? [Assumption, research.md]

## Notes

- Judge each item against spec.md, plan.md and contracts/ before analyze.
