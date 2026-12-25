# Tempo Text Checklist: a song asked for in a compound metre plays at the asked speed

**Purpose**: Judge whether the requirements on the tempo line, on old bytes and on the remark are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: These items are owned by the reviewer. `[x]` means that the reviewer found the requirement well written. It
doesn't mean that the work is done. The author leaves every box open.

## Requirement Completeness

- [x] CHK001 Are all the ways to make a brief named that must carry the new tempo text? [Completeness, Spec §FR-001] (outside reader, gate 4c review 2026-12-25: met: FR-001 lists one brief, seeded and imported pools, the studio window and factory ask)
- [x] CHK002 Are all the places named where a request text is built from a brief? [Completeness, Spec §FR-003] (outside reader, gate 4c review 2026-12-25: met: FR-003 (every sheet and the short create request, printed, planned, asked or shown))
- [x] CHK003 Is it stated how a person with an old pool gets the new text, and that the program says so? [Completeness, Spec §FR-008, Clarifications] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q5 and FR-008 (factory plan's note))
- [x] CHK004 Is it stated what the remark holds, so that a reader of the record can judge it later? [Completeness, Spec §FR-009] (outside reader, gate 4c review 2026-12-25: met: FR-009 (felt number, expected number, metre, request sha256))

## Requirement Clarity

- [x] CHK005 Is "compound metre" defined by a rule that settles 3/8, 6/4 and 9/8 without asking? [Clarity, Spec §FR-001] (outside reader, gate 4c review 2026-12-25: met: FR-001, eighths in a multiple of three from six up: 3/8 and 6/4 are not compound, 9/8 is)
- [x] CHK006 Is the new line given word for word, with the rounding of odd tempos? [Clarity, Spec §FR-002] (outside reader, gate 4c review 2026-12-25: met: FR-002 word for word, halves up; US1 AS2 (151.5 to 152))
- [x] CHK007 Is "the request is known" defined by named places, their order and what counts as unreadable? [Clarity, Spec §FR-011] (outside reader, gate 4c review 2026-12-25: met: FR-011 names the three places, their order, the 1 MiB limit and what is unreadable)
- [x] CHK008 Is it clear which tempo of a song is compared when it has more than one? [Clarity, Spec §Edge Cases] (outside reader, gate 4c review 2026-12-25: met: Edge Cases, only the first TEMPO is compared)

## Requirement Consistency

- [x] CHK009 Do the requirements on old bytes agree for briefs, pools, plans, requests and attempt records? [Consistency, Spec §FR-004, §FR-005, §FR-012] (outside reader, gate 4c review 2026-12-25: met: FR-004, FR-005, FR-006 and FR-012 agree: old bytes kept unless the brief carries version 2)
- [x] CHK010 Is the refusal of 9/8 as a brief's metre consistent with the ledger's AC-1, which names 9/8? [Consistency, Spec §Edge Cases, §Out of Scope] (outside reader, gate 4c review 2026-12-25: met: Edge Cases and Out of Scope state that 9/8 is refused as a brief metre today while the rule and the remark cover it)
- [x] CHK011 Do the sheets that already give the number stay free of contradiction? [Consistency, Spec §Clarifications, §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q4 and Assumptions (the number given twice, the same))

## Acceptance Criteria Quality

- [x] CHK012 Is each of the four ledger criteria traced to a scenario with an outcome that can be measured? [Measurability, Spec §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions, first line)
- [x] CHK013 Can "keeps its bytes" be judged by a hash recorded before the change? [Measurability, Spec §SC-002] (outside reader, gate 4c review 2026-12-25: met: SC-002 and US2 AS1 compare with hashes recorded before the change)
- [x] CHK014 Is a counterexample stated for the remark (right number, other metre, no request)? [Measurability, Spec §US3, §SC-004] (outside reader, gate 4c review 2026-12-25: met: US3 AS3 and AS4 and the triplet edge case)

## Scenario and Edge Case Coverage

- [x] CHK015 Is the behaviour stated for a pool that claims the new text wrongly or claims an unknown one? [Coverage, Spec §FR-007] (outside reader, gate 4c review 2026-12-25: met: FR-007 and Edge Cases (factory.pool_range naming the brief))
- [x] CHK016 Is the behaviour stated for an older program that reads a new pool? [Coverage, Spec §Edge Cases] (outside reader, gate 4c review 2026-12-25: met: Edge Cases, the older program refuses the pool by its hash)
- [x] CHK017 Is the behaviour stated for songs archived before the change when they are proved again? [Coverage, Spec §FR-012] (outside reader, gate 4c review 2026-12-25: met: FR-012)
- [x] CHK018 Is it stated that the remark can't change state, exit code, MIDI or chart? [Coverage, Spec §FR-010] (outside reader, gate 4c review 2026-12-25: met: FR-010)

## Dependencies and Assumptions

- [x] CHK019 Is it stated that no request goes out without its own approval, and that nothing is sent again by itself? [Assumption, Spec §FR-006, §FR-016] (outside reader, gate 4c review 2026-12-25: met: FR-006 (own approval) and FR-016 (nothing sent again by itself))
- [x] CHK020 Is it stated what this change does not prove about the models' behaviour? [Assumption, Spec §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions (measured by research on the next paid set, not here))

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
