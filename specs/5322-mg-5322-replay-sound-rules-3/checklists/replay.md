# Replay Requirements Checklist: A song made with sound rules 3 replays under rules 3

**Purpose**: Unit tests for the requirements: the rules per mark, a real change still named, rules 1 and 2, nothing stored
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means an independent reader found the requirement's quality criterion met, not that code
is done. The builder ticks nothing here.

## Requirement Completeness

- [x] CHK001 Is the rule number stated for every state of the mark: none, "2", "3" and any other text? [Completeness, Spec §FR-001]
- [x] CHK002 Are both commands of the acceptance, `studio song replay` and `check-archive`, covered by a requirement and a scenario? [Completeness, Spec §FR-002, §US1]
- [x] CHK003 Is it stated what must happen when a version made with rules 3 really changed? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "the right version" for `first_difference` defined (the earliest version that differs)? [Clarity, Spec §FR-003]
- [x] CHK005 Is it explained why a song made with rules 3 may carry the mark "2" or none? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 Do the requirement for `studio reproduce` and the out-of-scope line on its texts agree? [Consistency, Spec §FR-005, §Assumptions]
- [x] CHK007 Do the spec, the data model and the contract give the same rule number for each mark? [Consistency, Spec §FR-001, data-model.md]

## Acceptance Criteria Quality

- [x] CHK008 Can each success criterion be counted from a report, without a judgement of sound? [Measurability, Spec §SC-001..SC-003]
- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it required that the checks fail on the code before the repair? [Measurability, Spec §SC-004]
- [x] CHK010 Is it required that rules 1 and 2 are shown with a plan where the two differ? [Acceptance Criteria, Spec §US3]

## Edge Case Coverage

- [x] CHK011 Is one history with versions of all three rules addressed? [Coverage, Spec §Edge Cases, §SC-001]
- [x] CHK012 Is the behaviour for a mark of a later build decided, with its reason? [Edge Case, Spec §Clarifications, research.md D2]

## Non-Functional Requirements

- [x] CHK013 Is it stated that no stored song, hash, golden song or report field changes, and that the replay writes nothing? [Spec §FR-006]
- [x] CHK014 Are offline use, privacy, spend and made-up test songs stated? [Spec §Assumptions]
- [x] CHK015 Is the evidence that will prove the feature named? [Traceability, Spec §Assumptions]

## Notes

- The builder's own reading, 2026-12-29, item by item: CHK001-CHK015 and all sixteen items of requirements.md read as met; nothing
  is known to be unmet. This is not a tick: an independent reader judges each item (tick rule of 2026-12-26).
