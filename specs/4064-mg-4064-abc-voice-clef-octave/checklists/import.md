# Import Correctness Checklist: ABC octave clefs, header places and large files

**Purpose**: Review the quality of the MG-4064 requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality item met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the octave rule stated for both spellings, with and without `clef=`? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the plain clef and layout words that still import listed by name? [Completeness, Spec §FR-002]
- [ ] CHK003 Are header places required for every header field the plan checks (metre, tempo, key, unit length)? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the note-list place of each header value named (`/meter`, `/tempo`, `/key`, `/ppq`)? [Completeness, Spec §FR-003]
- [ ] CHK005 Is the size limit given as an exact byte count, and is "before its text is read" stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 Is the octave refusal message given word for word? [Clarity, Spec §FR-001]
- [ ] CHK007 Is the size refusal message, code and exit code given exactly? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK008 Is the planted fault `bare-octave-ignored` described precisely enough to know what the check must refuse? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK009 Do the spec, the contract and the quickstart use the same octave message and the same place format? [Consistency]
- [ ] CHK010 Does the octave rule agree with the MG-1600 rule that octave and transpose settings are refused? [Consistency, Spec §Assumptions]
- [ ] CHK011 Does FR-003's list of header fields match the data model's place fields? [Consistency, Spec §FR-003, data-model]

## Acceptance Criteria Quality

- [ ] CHK012 Are SC-001..SC-005 counted outcomes that a test can check without judgement? [Measurability]
- [ ] CHK013 Is "the same plan text as today" tied to named existing inputs? [Measurability, Spec §FR-005, Plan §Goldens]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are `+8` and `-8` octave words on bass and treble both covered by scenarios? [Coverage, Spec §US1]
- [ ] CHK015 Is the case of the clef name (`Treble-8`) settled? [Edge Case, Spec §Edge Cases, Clarifications]
- [ ] CHK016 Is a missing or unreadable file kept apart from the size refusal? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the boundary (exactly 1 MiB) stated? [Edge Case, Spec §US3/2]

## Non-Functional and Dependencies

- [ ] CHK018 Is one test through the real `midigenesis mgl import` command required? [Coverage, Spec §FR-007]
- [ ] CHK019 Are offline running and no spend stated? [Spec §FR-007]
- [ ] CHK020 Is it stated that MG-1600's gated spec folder is not edited? [Dependency, Spec §Assumptions]

## Notes

- Items are reviewed one by one in the next commit.
