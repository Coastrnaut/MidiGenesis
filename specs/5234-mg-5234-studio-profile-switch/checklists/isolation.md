# Isolation Checklist: MG-5234 The studio can start with a profile of its own

**Purpose**: Are the requirements about the person's places, keys, refusals, starters, the guard and the proof complete and clear?
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means an independent reader confirmed in a written report that the requirement is well written. It says
nothing about the code. The builder's own view ticks no box here. Ticked: `closeout/judge-5234-spec.md` (outside reader,
2026-12-27, read at 25dc32f67e) and, for CHK001, 003, 004, 006, 009, 010, 017 and 022, the same reader's
`closeout/converge-5234.md` (read at 2307dab05e). The reader also accepted CHK015 there; FR-014 was added after that, so the
box waits for a look at FR-014.

## Requirement Completeness

- [x] CHK001 Are all the person's places that a studio start uses listed by name? [Completeness, Spec "Words used here", research R2]
- [x] CHK002 Is it said for each of these places where an own profile keeps it? [Completeness, data-model]
- [x] CHK003 Are the things that an own profile does not cover named, with the reason? [Completeness, Spec "Not in this feature"]
- [x] CHK004 Are all starters listed, including those outside the test folders? [Completeness, Spec FR-008, contract "Starters"]
- [x] CHK005 Is the behaviour without the switch specified? [Completeness, Spec FR-007]

## Requirement Clarity

- [x] CHK006 Is "a folder that cannot be used" broken down into cases that can each be tried? [Clarity, Spec FR-004]
- [x] CHK007 Is it clear what a refusal shows, where, and with which exit code? [Clarity, Spec FR-005, contract "Output"]
- [x] CHK008 Is it clear how long a key of an own profile lives and where it is never written? [Clarity, Spec FR-003]
- [x] CHK009 Is it clear which written forms of the switch are accepted and which are refused? [Clarity, Spec FR-001, FR-004]
- [x] CHK022 Do all texts about the key name the store in use, but for the consent sentence that waits for the owner's yes? [Clarity, Spec FR-012, User Story 3 scenario 4]

## Requirement Consistency

- [x] CHK010 Do the clarifications, FR-003 and User Story 3 say the same about keys? [Consistency]
- [x] CHK011 Do FR-008 and the contract's table name the same starters? [Consistency]
- [x] CHK012 Is the boundary to MG-4831 described without a contradiction to that feature's own rule? [Consistency, Spec "Assumptions"]

## Acceptance Criteria Quality

- [x] CHK013 Can "unchanged" for the stand-in person's places be measured, reads included? [Measurability, Spec SC-001, research R5]
- [x] CHK014 Is it required that the comparison itself is shown to see a change? [Acceptance Criteria, Spec FR-011]
- [ ] CHK015 Does every functional requirement have a success criterion or an acceptance scenario? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK016 Are the other start options covered in combination with the switch, the monitor window included? [Coverage, Spec "Edge Cases"]
- [x] CHK017 Is a folder that leads into the person's places by a link addressed? [Edge Case, Spec FR-004]
- [x] CHK018 Are a damaged settings file and a folder that vanishes during the run addressed? [Edge Case, Spec "Edge Cases"]
- [x] CHK019 Is it stated what the guard does with a file it has never seen? [Coverage, Spec FR-009]

## Dependencies & Assumptions

- [x] CHK020 Is it stated which starters cannot be tried on the builder's computer? [Assumption, research R7]
- [x] CHK021 Is it ruled out that the proof reads or writes the real person's places? [Dependency, Spec FR-011]
