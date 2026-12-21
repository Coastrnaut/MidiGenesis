# Limits and Provenance Checklist: Engine limits in two contexts

**Purpose**: quality of the requirements for the two measurements and the filled section
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the musical input of each measurement situation given in full (key, tempo, meter, chords, first bar, register, seed)? [Completeness, Spec §Assumptions, contract]
- [x] CHK002 Are all fields of the provenance listed? [Completeness, Spec §FR-002]
- [x] CHK003 Are the engines whose sections must be proven filled named, or is the rule that selects them? [Completeness, Spec §Assumptions, research]

## Requirement Clarity

- [x] CHK004 Is "both contexts" of the ledger defined, with the reason for the reading? [Ambiguity, Spec §Clarifications]
- [x] CHK005 Is it stated what the reader sees when a limit does not exist? [Clarity, Spec §Edge Cases, contract]
- [x] CHK006 Is "filled" defined as notes inside the section and in the register? [Clarity, Spec §FR-005, US2]

## Requirement Consistency

- [x] CHK007 Do the lines of today, the new lines and the page agree on which measurement each shows? [Consistency, Spec §FR-003, §FR-004]
- [x] CHK008 Does the silent section without a replacement engine not conflict with "the section is filled"? [Consistency, Spec §Edge Cases, §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 Can each success criterion be counted, and is a planted fault named for both stories? [Measurability, Spec §SC-001..SC-003]

## Scenario Coverage

- [x] CHK010 Are both ways to go below a limit covered, short section and narrow register? [Coverage, Spec §US2]
- [x] CHK011 Is it stated which texts and outputs stay unchanged? [Coverage, Spec §FR-004, §FR-006]

## Notes

Reviewed 2026-12-21 against spec, plan, research and contract. CHK006 and CHK008 led to a change of FR-005: the register, and the condition that a replacement engine can play.
