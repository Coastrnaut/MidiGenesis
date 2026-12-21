# Prompts Checklist: MG-3829 texts about VOICING

**Purpose**: Requirements quality of the corrected texts, the unchanged older texts and the default
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all registered texts that name VOICING as without effect listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is it specified which texts each new plan prompt version puts together? [Completeness, Spec §FR-004]
- [x] CHK003 Is the text that is not registered (the MGL reference) covered by its own requirement? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 Is "says that VOICING changes nothing" defined so that it can be measured? [Clarity, Contract prompt-versions]
- [x] CHK005 Is the extent of an allowed difference between old and new text stated? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 Do the unchanged default and the corrected versions agree without conflict? [Consistency, Spec §FR-004, Clarifications]
- [x] CHK007 Is the living reference inside old versions reconciled with "older versions keep their hash"? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 Are the success criteria countable? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK009 Is the planted failure named? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK010 Is the behaviour for an unknown version number defined? [Edge Case, Contract 1]
- [x] CHK011 Are parts that play no chords addressed, so the text promises no more than is built? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the size limit stated as a number? [Coverage, Spec §FR-006]

## Dependencies & Privacy

- [x] CHK013 Is the absence of provider requests required? [Coverage, Spec §FR-007]
- [x] CHK014 Is the dependency on MG-1518 documented? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the marks and does not change them.
- Reviewed 2026-12-21 against spec, data model and contract: 14 of 14 met.
