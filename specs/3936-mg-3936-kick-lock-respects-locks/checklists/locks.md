# Locks Checklist: kick-lock refuses to change locked notes, tracks, sections and regions

**Purpose**: Requirements quality of the refusal and of the list of functions that write a song
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Are all kinds of lock named for which the command refuses? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it specified what a refused run leaves behind, also for an output file that already exists? [Completeness, Spec §FR-002]
- [ ] CHK003 Are exit code, stream and wording of the refusal specified? [Completeness, Spec §FR-001, contract]
- [ ] CHK004 Is it specified what counts as a function that writes a song? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 Is it clear whether free notes still move when a locked one would? [Clarity, Spec §Clarifications]
- [ ] CHK006 Are the allowed reasons for "needs no check" a closed list? [Clarity, Spec §FR-005]
- [ ] CHK007 Is "as before" defined so that it can be compared? [Measurability, Spec §FR-004, §SC-003]

## Requirement Consistency

- [ ] CHK008 Does the refusal text agree with the contract of MG-3558? [Consistency, Spec §FR-001]
- [ ] CHK009 Does the refusal with `--json` agree with the other refusals of the command? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK010 Is a free note that would move into locked bars addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 Are a locked drum track and a run without a move addressed? [Coverage, Spec §US1]
- [ ] CHK012 Are outputs that keep no locks (MIDI file, chart) addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Are stored locks that cannot be read addressed, with and without a move? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Does the spec say when the list itself is wrong: a missing line, a line too many, a check after the write? [Coverage, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK015 Does each acceptance point of the ledger have a success criterion or a requirement? [Traceability, Spec §SC-001 to §SC-004]

## Assumptions

- [ ] CHK016 Is it stated why the studio and the MCP tools are not in the list? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
