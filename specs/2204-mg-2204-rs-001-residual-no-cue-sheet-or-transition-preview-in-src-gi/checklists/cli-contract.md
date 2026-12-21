# Requirements Quality Checklist: cue sheet and transition preview (MG-2204)

**Purpose**: Unit tests for the requirements of the two album commands: contract, determinism, offline, unchanged outputs, refusals
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all output files of both commands named, including the manifest? [Completeness, Spec §FR-005, §FR-007, Contract]
- [ ] CHK002 Is every field of a cue sheet row listed (position, id, title, start, length, gap)? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the defaults of tail, head and gap stated with their units? [Completeness, Spec §FR-003, §FR-007]
- [ ] CHK004 Is the content of the transition report specified field by field? [Completeness, Spec §FR-011, Data model]

## Requirement Clarity

- [ ] CHK005 Is "song length" defined precisely enough that two readers compute the same value? [Clarity, Spec §Terms, §FR-002]
- [ ] CHK006 Is the rounding of times (milliseconds) and the time text format defined? [Clarity, Spec §FR-004]
- [ ] CHK007 Is the treatment of a note crossing a window edge specified? [Clarity, Spec §FR-007]
- [ ] CHK008 Are the channel and program rules for songs sharing a channel stated without ambiguity? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK009 Do the refusal codes and exit codes in the spec match the contract? [Consistency, Spec §FR-006, §FR-012, Contract]
- [ ] CHK010 Is the song version used by both commands the same one the album export uses? [Consistency, Clarifications]
- [ ] CHK011 Are the value ranges for tail, head and gap the same in the edge cases, the requirements and the contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Can SC-001 and SC-002 be checked from the written files alone? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK013 Does the named ledger test have a planted failure case (no preview, no cue sheet)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are empty album, one-song album and song without notes covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Are a missing song version and an out-of-range `--from` covered for both commands? [Coverage, Spec §FR-006, §FR-012]
- [ ] CHK016 Is the behaviour for existing output files and an output folder inside the project specified? [Coverage, Spec §FR-013]

## Non-Functional Requirements

- [ ] CHK017 Is the offline rule (no provider, network or process) stated for both commands? [Non-functional, Spec §FR-014]
- [ ] CHK018 Is byte-identical output for repeated runs required and measurable? [Determinism, Spec §FR-016, §SC-005]
- [ ] CHK019 Is it required that the album, the songs and the existing goldens stay unchanged? [Non-functional, Spec §US3, §SC-003]

## Dependencies and Assumptions

- [ ] CHK020 Is the decision to ship command-line only (no window) recorded as an assumption? [Assumption, Spec §Assumptions]
- [ ] CHK021 Is the dependence on the built-in sounds for the WAV stated as a preview, not a master? [Assumption, Spec §FR-010]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
