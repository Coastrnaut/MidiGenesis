# Integrity and Test Design Checklist: Automatic revision starts from the song

**Purpose**: Unit tests for the requirements of MG-4158: what the draft keeps, what is refused before any write, and how each acceptance criterion is tested
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are all kinds of stored song data that the draft must keep named (notes with numbers, locks, region locks, settings, intent constraints, plan state)? [Completeness, Spec §FR-001, §FR-009] (met: FR-001 (notes, numbers, locks, settings, intent constraints; constraints added in this review) and FR-009 (plan state))
- [x] CHK002 Is the part of the song a draft may change defined separately for each arm? [Completeness, Spec §FR-002] (met: FR-002: located repair the located bars, resample the whole part)
- [x] CHK003 Are all refusal cases that are checked before any work listed, each with its named reason? [Completeness, Spec §FR-005, contracts/auto-revise.md] (met: FR-005 lists four cases; contracts/auto-revise.md gives each code and exit 5)
- [x] CHK004 Is it stated that nothing is written on each refusal (no branch, main unchanged)? [Completeness, Spec §FR-005, §SC-004] (met: FR-005 'Nothing is written'; SC-004 no new branch, main unchanged)
- [x] CHK005 Is the fate of a round that would change locked music specified (refused round versus refused run)? [Completeness, Spec §FR-004, Clarifications] (met: FR-004 and Clarifications Q5: the round is refused 'locked', the run goes on)

## Requirement Clarity

- [x] CHK006 Is "the plan main holds" defined precisely enough to decide a match (canonical comparison)? [Clarity, Spec Clarifications] (met: Clarifications Q3: canonical form)
- [x] CHK007 Is "the starting version" defined as one specific version, including when main moves during the run? [Clarity, Spec §FR-008, Key Entities] (met: FR-008 and Clarifications Q4: the version read, by revision)
- [x] CHK008 Is "only the located part" quantified with the note fields compared (number, start, length, pitch, loudness)? [Clarity, Spec US1 scenario 1] (met: US1 scenario 1 names number, start, length, pitch, loudness)

## Requirement Consistency

- [x] CHK009 Do the resample requirements agree between User Story 1 scenario 2, User Story 4 scenario 4, FR-002 and Clarifications? [Consistency] (met: US1 s2, US4 s4, FR-002 and Clarifications Q1 all say: whole located part, rest kept)
- [x] CHK010 Is AC-5 (one behaviour, no option) consistent with FR-006 and the MG-682 test input? [Consistency, Spec §FR-006, research.md] (met: FR-006 and research.md: the seed 1 song is the test's input, no product option)

## Acceptance Criteria Quality

- [x] CHK011 Does each acceptance criterion AC-1..AC-4 map to a success criterion with a count? [Measurability, Spec §SC-001..004] (met: AC-1..4 -> SC-001..004, each with counts)
- [x] CHK012 Is a planted fault required for every acceptance test, and is it named (the old seed 1 start)? [Measurability, Spec §SC-005] (met: SC-005: each test fails on the old seed 1 start)
- [x] CHK013 Is the user's way (the real command line) named for every acceptance test, with a reason why the window is not one? [Coverage, Spec Assumptions, US1-US4 Independent Test] (met: Assumptions: command line; the window has no auto revise action; MCP reaches the same code)

## Scenario and Edge Case Coverage

- [x] CHK014 Are the exception flows covered: no plan, another plan, missing part, tempo or metre changed? [Coverage, Spec US4] (met: US4 scenarios 1-3)
- [x] CHK015 Are edge cases for the located part itself covered (part deleted, edit inside the located bars, lock on the located bars)? [Edge Case, Spec Edge Cases, US3 scenario 2] (met: Edge Cases (part deleted, edit inside bars) and US3 scenario 2 (lock on the located bars))
- [x] CHK016 Is the case of a constraint already met (no round improves) specified? [Edge Case, Spec US2 scenario 2] (met: US2 scenario 2)

## Dependencies and Assumptions

- [x] CHK017 Are the extended features (MG-682, MG-2720, MG-1544, MG-4040) and their kept tests named? [Dependency, Spec §SC-006] (met: SC-006 (core.r6_revision_arms, backlog.r8_447.ac01/02); US3 s3 names MG-1544 and MG-4040)
- [x] CHK018 Is the assumption that no recorded hash depends on the old start backed by a named source? [Assumption, research.md] (met: research.md: revision_arms_check.cpp has no recorded hash; E29 has its own loop)

## Notes

- Judge each item against spec.md, plan.md and contracts/ before analyze.
