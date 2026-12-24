# Tempo Text Checklist: a song asked for in a compound metre plays at the asked speed

**Purpose**: Judge whether the requirements on the tempo line, on old bytes and on the remark are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: These items are owned by the reviewer. `[x]` means that the reviewer found the requirement well written. It
doesn't mean that the work is done. The author leaves every box open.

## Requirement Completeness

- [ ] CHK001 Are all the ways to make a brief named that must carry the new tempo text? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all the places named where a request text is built from a brief? [Completeness, Spec §FR-003]
- [ ] CHK003 Is it stated how a person with an old pool gets the new text, and that the program says so? [Completeness, Spec §FR-008, Clarifications]
- [ ] CHK004 Is it stated what the remark holds, so that a reader of the record can judge it later? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK005 Is "compound metre" defined by a rule that settles 3/8, 6/4 and 9/8 without asking? [Clarity, Spec §FR-001]
- [ ] CHK006 Is the new line given word for word, with the rounding of odd tempos? [Clarity, Spec §FR-002]
- [ ] CHK007 Is "the request is known" defined by named places, their order and what counts as unreadable? [Clarity, Spec §FR-011]
- [ ] CHK008 Is it clear which tempo of a song is compared when it has more than one? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK009 Do the requirements on old bytes agree for briefs, pools, plans, requests and attempt records? [Consistency, Spec §FR-004, §FR-005, §FR-012]
- [ ] CHK010 Is the refusal of 9/8 as a brief's metre consistent with the ledger's AC-1, which names 9/8? [Consistency, Spec §Edge Cases, §Out of Scope]
- [ ] CHK011 Do the sheets that already give the number stay free of contradiction? [Consistency, Spec §Clarifications, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 Is each of the four ledger criteria traced to a scenario with an outcome that can be measured? [Measurability, Spec §Assumptions]
- [ ] CHK013 Can "keeps its bytes" be judged by a hash recorded before the change? [Measurability, Spec §SC-002]
- [ ] CHK014 Is a counterexample stated for the remark (right number, other metre, no request)? [Measurability, Spec §US3, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is the behaviour stated for a pool that claims the new text wrongly or claims an unknown one? [Coverage, Spec §FR-007]
- [ ] CHK016 Is the behaviour stated for an older program that reads a new pool? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Is the behaviour stated for songs archived before the change when they are proved again? [Coverage, Spec §FR-012]
- [ ] CHK018 Is it stated that the remark can't change state, exit code, MIDI or chart? [Coverage, Spec §FR-010]

## Dependencies and Assumptions

- [ ] CHK019 Is it stated that no request goes out without its own approval, and that nothing is sent again by itself? [Assumption, Spec §FR-006, §FR-016]
- [ ] CHK020 Is it stated what this change does not prove about the models' behaviour? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
